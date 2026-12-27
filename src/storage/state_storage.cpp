#include "storage/state_storage.hpp"

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace raft::storage {

namespace {

constexpr std::uint32_t FORMAT_VERSION = 1;

constexpr std::uint64_t MAX_NODE_ID_SIZE = 4096;

constexpr char MAGIC[] = {'R', 'S', 'T', 'A'};

using Buffer = std::vector<std::uint8_t>;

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

    if (value.size() > MAX_NODE_ID_SIZE) {
        throw std::runtime_error(
            "StateStorage: node ID is too long"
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

        if (size > MAX_NODE_ID_SIZE ||
            size > buffer_.size() - position_) {

            throw std::runtime_error(
                "StateStorage: invalid node ID size"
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
                    "StateStorage: invalid file signature"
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
                "StateStorage: unexpected end of file"
            );
        }
    }
};

} // namespace

StateStorage::StateStorage(
    const std::filesystem::path& directory
)
    : PersistentStorage(directory) {}

void StateStorage::save(
    const PersistentRaftState& state
) {

    std::lock_guard<std::mutex> lock(mutex_);

    if (state.voted_for.has_value() &&
        state.voted_for->empty()) {

        throw std::invalid_argument(
            "StateStorage: voted_for cannot be empty"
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

    writeUint64(buffer, state.current_term);

    writeByte(
        buffer,
        state.voted_for.has_value() ? 1 : 0
    );

    writeString(
        buffer,
        state.voted_for.value_or("")
    );

    const auto checksum = calculateChecksum(
        buffer,
        buffer.size()
    );

    writeUint64(buffer, checksum);

    writeAtomically(FILE_NAME, buffer);
}

PersistentRaftState StateStorage::load() {

    std::lock_guard<std::mutex> lock(mutex_);

    const auto data = readFile(FILE_NAME);

    if (!data.has_value()) {
        return PersistentRaftState{};
    }

    const Buffer& buffer = data.value();

    if (buffer.size() < 33) {
        throw std::runtime_error(
            "StateStorage: file is too small"
        );
    }

    Reader reader(buffer);

    reader.readMagic();

    const auto version = reader.readUint32();

    if (version != FORMAT_VERSION) {
        throw std::runtime_error(
            "StateStorage: unsupported file version"
        );
    }

    PersistentRaftState state;

    state.current_term = reader.readUint64();

    const auto has_vote = reader.readByte();

    if (has_vote > 1) {
        throw std::runtime_error(
            "StateStorage: invalid vote flag"
        );
    }

    const auto voted_for = reader.readString();

    if (has_vote == 1) {

        if (voted_for.empty()) {
            throw std::runtime_error(
                "StateStorage: empty voted_for value"
            );
        }

        state.voted_for = voted_for;
    }
    else if (!voted_for.empty()) {

        throw std::runtime_error(
            "StateStorage: unexpected voted_for value"
        );
    }

    const std::size_t checksum_position = reader.position();

    const auto stored_checksum = reader.readUint64();

    if (!reader.finished()) {
        throw std::runtime_error(
            "StateStorage: unexpected trailing data"
        );
    }

    const auto actual_checksum = calculateChecksum(
        buffer,
        checksum_position
    );

    if (stored_checksum != actual_checksum) {
        throw std::runtime_error(
            "StateStorage: checksum mismatch"
        );
    }

    return state;
}

void StateStorage::clear() {

    std::lock_guard<std::mutex> lock(mutex_);

    std::error_code error;

    std::filesystem::remove(
        filePath(FILE_NAME),
        error
    );

    if (error) {
        throw std::runtime_error(
            "StateStorage: cannot remove state file: " +
            error.message()
        );
    }
}

} // namespace raft::storage