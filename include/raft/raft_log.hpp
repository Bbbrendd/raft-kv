
#pragma once

#include "common/types.hpp"

#include <mutex>
#include <optional>
#include <vector>

namespace raft {

class RaftLog {
public:
    RaftLog() = default;

    // Append a new entry to the log.
    common::LogIndex append(
        common::Term term,
        common::KVOperation operation,
        const std::string& key,
        const std::string& value = ""
    );

    // Get an entry by its index.
    std::optional<common::LogEntry> get(
        common::LogIndex index
    ) const;

    // Get all entries starting from the given index.
    std::vector<common::LogEntry> getEntriesFrom(
        common::LogIndex index
    ) const;

    // Remove entries starting from the given index.
    void truncateFrom(common::LogIndex index);

    // Get the index of the last entry.
    common::LogIndex lastLogIndex() const;

    // Get the term of the last entry.
    common::Term lastLogTerm() const;

    // Get the number of entries.
    std::size_t size() const;

    // Check whether the log is empty.
    bool empty() const;

    // Remove all entries.
    void clear();

private:
    mutable std::mutex mutex_;

    std::vector<common::LogEntry> entries_;
};

} // namespace raft
