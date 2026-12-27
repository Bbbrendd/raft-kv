#pragma once

#include "storage/persistent_storage.hpp"
#include "common/types.hpp"

#include <mutex>
#include <vector>

namespace raft::storage {

class LogStorage : public PersistentStorage {
public:
    explicit LogStorage(
        const std::filesystem::path& directory
    );

    // Save the complete Raft log.
    void save(
        const std::vector<common::LogEntry>& entries
    );

    // Load the complete Raft log.
    std::vector<common::LogEntry> load();

    // Remove the stored log.
    void clear();

private:
    static constexpr const char* FILE_NAME = "raft_log.bin";

    mutable std::mutex mutex_;
};

} // namespace raft::storage