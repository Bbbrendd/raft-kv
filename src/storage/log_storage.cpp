#include "storage/log_storage.hpp"

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <string>

namespace raft::storage {

namespace {

constexpr std::uint32_t FORMAT_VERSION = 1;

constexpr std::uint64_t MAX_ENTRIES = 10'000'000;

constexpr std::uint64_t MAX_STRING_SIZE =
    64ULL * 1024 * 1024;

using Buffer = std::vector<std::uint8_t>;

constexpr char MAGIC[] = {'R', 'L', 'O', 'G'};

void writeByte(Buffer& buffer, std::uint8_t value) {
    buffer.push_back(value);
}

void writeUint32(Buffer& buffer, std::uint32_t value) {
    for (int i = 0; i < 4; ++i) {
        writeByte(
            buffer,
            static_cast<std::uint8_t>(value >> (i * 8))
        );
    }
}

void writeUint64(Buffer& buffer, std::uint64_t value) {
    for (int i = 0; i < 8; ++i) {
        writeByte(
            buffer,
            static_cast<std::uint8_t>(value >> (i * 8))
        );
    }
}

void writeString(Buffer& buffer, const std::string& value) {
    if (value.size() > MAX_STRING_SIZE) {
        throw std::runtime_error(
            "LogStorage: string exceeds maximum size"
        );
    }

    writeUint64(
        buffer,
        static_cast<std::uint64_t>(value.size())
    );

    buffer.insert(
        buffer.end(),
        value.begin(),
        value.end()
    );
}

std::uint64_t calculateChecksum(
    const Buffer& buffer,
    std::size_t size
) {
    std::uint64_t hash = 14695981039346656037ULL;

    for (std::size_t i = 0; i < size; ++i) {
        hash ^= buffer[i];
        hash *= 1099511628211ULL;
    }

    return hash;
}

class Reader {
public:
    explicit Reader(const Buffer& buffer)
        : buffer_(buffer) {}

    std::uint8_t readByte() {
        ensureAvailable(1);

        return buffer_[position_++];
    }

    std::uint32_t readUint32() {
        std::uint32_t result = 0;

        for (int i = 0; i < 4; ++i) {
            result |=
                static_cast<std::uint32_t>(readByte())
                << (i * 8);
        }

        return result;
    }

    std::uint64_t readUint64() {
        std::uint64_t result = 0;

        for (int i = 0; i < 8; ++i) {
            result |=
                static_cast<std::uint64_t>(readByte())
                << (i * 8);
        }

        return result;
    }

    std::string readString() {
        const auto size = readUint64();

        if (size > MAX_STRING_SIZE ||
            size > buffer_.size() - position_) {

            throw std::runtime_error(
                "LogStorage: invalid string size"
            );
        }

        const auto begin = buffer_.begin() + position_;

        position_ += static_cast<std::size_t>(size);

        return std::string(
            begin,
            begin + static_cast<std::ptrdiff_t>(size)
        );
    }

    void readMagic() {
        for (char expected : MAGIC) {
            if (readByte() !=
                static_cast<std::uint8_t>(expected)) {

                throw std::runtime_error(
                    "LogStorage: invalid file signature"
                );
            }
        }
    }

    std::size_t position() const {
        return position_;
    }

    bool finished() const {
        return position_ == buffer_.size();
    }

private:
    const Buffer& buffer_;
    std::size_t position_ = 0;

    void ensureAvailable(std::size_t count) const {
        if (position_ > buffer_.size() ||
            count > buffer_.size() - position_) {

            throw std::runtime_error(
                "LogStorage: unexpected end of file"
            );
        }
    }
};

} // namespace

LogStorage::LogStorage(
    const std::filesystem::path& directory
)
    : PersistentStorage(directory) {}

void LogStorage::save(
    const std::vector<common::LogEntry>& entries
) {

    std::lock_guard<std::mutex> lock(mutex_);

    if (entries.size() > MAX_ENTRIES) {
        throw std::runtime_error(
            "LogStorage: too many entries"
        );
    }

    Buffer buffer;

    for (char c : MAGIC) {
        writeByte(
            buffer,
            static_cast<std::uint8_t>(c)
        );
    }

    writeUint32(buffer, FORMAT_VERSION);

    writeUint64(
        buffer,
        static_cast<std::uint64_t>(entries.size())
    );

    common::LogIndex expected_index = 1;

    for (const auto& entry : entries) {

        if (entry.index != expected_index) {
            throw std::runtime_error(
                "LogStorage: log indexes must be sequential"
            );
        }

        if (entry.operation != common::KVOperation::GET &&
            entry.operation != common::KVOperation::PUT &&
            entry.operation != common::KVOperation::DELETE) {

            throw std::runtime_error(
                "LogStorage: invalid operation type"
            );
        }

        writeUint64(buffer, entry.index);
        writeUint64(buffer, entry.term);

        writeByte(
            buffer,
            static_cast<std::uint8_t>(entry.operation)
        );

        writeString(buffer, entry.key);
        writeString(buffer, entry.value);

        if (expected_index ==
            std::numeric_limits<common::LogIndex>::max()) {

            if (&entry != &entries.back()) {
                throw std::runtime_error(
                    "LogStorage: log index overflow"
                );
            }
        }
        else {
            ++expected_index;
        }
    }

    const auto checksum = calculateChecksum(
        buffer,
        buffer.size()
    );

    writeUint64(buffer, checksum);

    writeAtomically(FILE_NAME, buffer);
}

std::vector<common::LogEntry> LogStorage::load() {

    std::lock_guard<std::mutex> lock(mutex_);

    const auto data = readFile(FILE_NAME);

    if (!data.has_value()) {
        return {};
    }

    const Buffer& buffer = data.value();

    if (buffer.size() < 24) {
        throw std::runtime_error(
            "LogStorage: file is too small"
        );
    }

    Reader reader(buffer);

    reader.readMagic();

    const auto version = reader.readUint32();

    if (version != FORMAT_VERSION) {
        throw std::runtime_error(
            "LogStorage: unsupported file version"
        );
    }

    const auto count = reader.readUint64();

    if (count > MAX_ENTRIES) {
        throw std::runtime_error(
            "LogStorage: invalid entry count"
        );
    }

    std::vector<common::LogEntry> entries;

    entries.reserve(static_cast<std::size_t>(count));

    for (std::uint64_t i = 0; i < count; ++i) {

        common::LogEntry entry;

        entry.index = reader.readUint64();
        entry.term = reader.readUint64();

        const auto operation = reader.readByte();

        if (operation >
            static_cast<std::uint8_t>(
                common::KVOperation::DELETE
            )) {

            throw std::runtime_error(
                "LogStorage: invalid operation type"
            );
        }

        entry.operation =
            static_cast<common::KVOperation>(operation);

        entry.key = reader.readString();
        entry.value = reader.readString();

        if (entry.index != i + 1) {
            throw std::runtime_error(
                "LogStorage: invalid log index sequence"
            );
        }

        entries.push_back(std::move(entry));
    }

    const std::size_t checksum_position = reader.position();

    const auto stored_checksum = reader.readUint64();

    if (!reader.finished()) {
        throw std::runtime_error(
            "LogStorage: unexpected trailing data"
        );
    }

    const auto actual_checksum = calculateChecksum(
        buffer,
        checksum_position
    );

    if (stored_checksum != actual_checksum) {
        throw std::runtime_error(
            "LogStorage: checksum mismatch"
        );
    }

    return entries;
}

void LogStorage::clear() {

    std::lock_guard<std::mutex> lock(mutex_);

    std::error_code error;

    std::filesystem::remove(
        filePath(FILE_NAME),
        error
    );

    if (error) {
        throw std::runtime_error(
            "LogStorage: cannot remove log file: " +
            error.message()
        );
    }
}

} // namespace raft::storage