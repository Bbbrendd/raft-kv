#include "storage/persistent_storage.hpp"

#include <atomic>
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <system_error>

namespace raft::storage {

namespace {

std::atomic<std::uint64_t> temp_counter{0};

} // namespace

PersistentStorage::PersistentStorage(
    const std::filesystem::path& directory
)
    : directory_(directory) {

    if (directory_.empty()) {
        throw std::invalid_argument(
            "PersistentStorage: directory cannot be empty"
        );
    }

    std::error_code error;

    std::filesystem::create_directories(
        directory_,
        error
    );

    if (error) {
        throw std::runtime_error(
            "PersistentStorage: cannot create directory: " +
            error.message()
        );
    }
}

void PersistentStorage::writeAtomically(
    const std::string& filename,
    const ByteBuffer& data
) const {

    if (filename.empty()) {
        throw std::invalid_argument(
            "PersistentStorage: filename cannot be empty"
        );
    }

    const auto destination = filePath(filename);

    const auto temporary =
        destination.string() +
        ".tmp." +
        std::to_string(
            temp_counter.fetch_add(1)
        );

    try {

        {
            std::ofstream file(
                temporary,
                std::ios::binary | std::ios::trunc
            );

            if (!file.is_open()) {
                throw std::runtime_error(
                    "Cannot open temporary storage file"
                );
            }

            if (!data.empty()) {
                file.write(
                    reinterpret_cast<const char*>(data.data()),
                    static_cast<std::streamsize>(data.size())
                );
            }

            file.flush();

            if (!file.good()) {
                throw std::runtime_error(
                    "Failed to write storage file"
                );
            }

            file.close();

            if (file.fail()) {
                throw std::runtime_error(
                    "Failed to close storage file"
                );
            }
        }

        std::error_code error;

        std::filesystem::rename(
            temporary,
            destination,
            error
        );

        if (error) {
            throw std::runtime_error(
                "Cannot replace storage file: " +
                error.message()
            );
        }

    }
    catch (...) {

        std::error_code ignored;

        std::filesystem::remove(
            temporary,
            ignored
        );

        throw;
    }
}

std::optional<PersistentStorage::ByteBuffer>
PersistentStorage::readFile(
    const std::string& filename
) const {

    const auto path = filePath(filename);

    if (!std::filesystem::exists(path)) {
        return std::nullopt;
    }

    std::ifstream file(
        path,
        std::ios::binary | std::ios::ate
    );

    if (!file.is_open()) {
        throw std::runtime_error(
            "PersistentStorage: cannot open file: " +
            path.string()
        );
    }

    const auto file_size = file.tellg();

    if (file_size < 0) {
        throw std::runtime_error(
            "PersistentStorage: cannot determine file size"
        );
    }

    ByteBuffer data(
        static_cast<std::size_t>(file_size)
    );

    file.seekg(0, std::ios::beg);

    if (!data.empty()) {
        file.read(
            reinterpret_cast<char*>(data.data()),
            static_cast<std::streamsize>(data.size())
        );
    }

    if (!file.good() && !file.eof()) {
        throw std::runtime_error(
            "PersistentStorage: failed to read file"
        );
    }

    if (file.gcount() !=
        static_cast<std::streamsize>(data.size())) {

        throw std::runtime_error(
            "PersistentStorage: incomplete file read"
        );
    }

    return data;
}

bool PersistentStorage::fileExists(
    const std::string& filename
) const {

    return std::filesystem::exists(
        filePath(filename)
    );
}

std::filesystem::path PersistentStorage::filePath(
    const std::string& filename
) const {

    if (filename.empty()) {
        throw std::invalid_argument(
            "PersistentStorage: filename cannot be empty"
        );
    }

    const std::filesystem::path name(filename);

    if (name.has_parent_path() || name.is_absolute()) {
        throw std::invalid_argument(
            "PersistentStorage: invalid filename"
        );
    }

    return directory_ / name;
}

} // namespace raft::storage