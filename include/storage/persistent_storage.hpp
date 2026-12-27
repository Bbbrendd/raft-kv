#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>
#include <cstdint>

namespace raft::storage {

class PersistentStorage {
public:
    explicit PersistentStorage(
        const std::filesystem::path& directory
    );

    virtual ~PersistentStorage() = default;

    PersistentStorage(const PersistentStorage&) = delete;
    PersistentStorage& operator=(const PersistentStorage&) = delete;

protected:
    using ByteBuffer = std::vector<std::uint8_t>;

    // Directory used for persistent data.
    std::filesystem::path directory_;

    // Atomically write data to a file.
    void writeAtomically(
        const std::string& filename,
        const ByteBuffer& data
    ) const;

    // Read file contents.
    std::optional<ByteBuffer> readFile(
        const std::string& filename
    ) const;

    // Check whether a file exists.
    bool fileExists(
        const std::string& filename
    ) const;

    // Return the full path to a storage file.
    std::filesystem::path filePath(
        const std::string& filename
    ) const;
};

} // namespace raft::storage