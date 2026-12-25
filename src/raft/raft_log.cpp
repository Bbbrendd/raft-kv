
#include "raft/raft_log.hpp"

#include <algorithm>
#include <stdexcept>

namespace raft {

common::LogIndex RaftLog::append(
    common::Term term,
    common::KVOperation operation,
    const std::string& key,
    const std::string& value
) {
    std::lock_guard<std::mutex> lock(mutex_);

    common::LogEntry entry;

    entry.index = entries_.size() + 1;
    entry.term = term;
    entry.operation = operation;
    entry.key = key;
    entry.value = value;

    entries_.push_back(entry);

    return entry.index;
}

std::optional<common::LogEntry> RaftLog::get(
    common::LogIndex index
) const {
    std::lock_guard<std::mutex> lock(mutex_);

    if (index == 0 || index > entries_.size()) {
        return std::nullopt;
    }

    return entries_[index - 1];
}

std::vector<common::LogEntry> RaftLog::getEntriesFrom(
    common::LogIndex index
) const {
    std::lock_guard<std::mutex> lock(mutex_);

    if (index == 0 || index > entries_.size() + 1) {
        throw std::out_of_range(
            "RaftLog: invalid starting index"
        );
    }

    return std::vector<common::LogEntry>(
        entries_.begin() + (index - 1),
        entries_.end()
    );
}

void RaftLog::truncateFrom(common::LogIndex index) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (index == 0 || index > entries_.size() + 1) {
        throw std::out_of_range(
            "RaftLog: invalid truncation index"
        );
    }

    entries_.erase(
        entries_.begin() + (index - 1),
        entries_.end()
    );
}

common::LogIndex RaftLog::lastLogIndex() const {
    std::lock_guard<std::mutex> lock(mutex_);

    return entries_.size();
}

common::Term RaftLog::lastLogTerm() const {
    std::lock_guard<std::mutex> lock(mutex_);

    if (entries_.empty()) {
        return 0;
    }

    return entries_.back().term;
}

std::size_t RaftLog::size() const {
    std::lock_guard<std::mutex> lock(mutex_);

    return entries_.size();
}

bool RaftLog::empty() const {
    std::lock_guard<std::mutex> lock(mutex_);

    return entries_.empty();
}

void RaftLog::clear() {
    std::lock_guard<std::mutex> lock(mutex_);

    entries_.clear();
}

} // namespace raft
