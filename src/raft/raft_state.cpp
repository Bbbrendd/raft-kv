
#include "raft/raft_state.hpp"

#include <stdexcept>

namespace raft {

common::Term RaftState::currentTerm() const {
    std::lock_guard<std::mutex> lock(mutex_);

    return current_term_;
}

void RaftState::updateTerm(common::Term term) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (term < current_term_) {
        throw std::invalid_argument(
            "RaftState: term cannot decrease"
        );
    }

    if (term > current_term_) {
        current_term_ = term;
        voted_for_.reset();
    }
}

std::optional<common::NodeId> RaftState::votedFor() const {
    std::lock_guard<std::mutex> lock(mutex_);

    return voted_for_;
}

bool RaftState::voteFor(
    const common::NodeId& candidateId
) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (candidateId.empty()) {
        throw std::invalid_argument(
            "RaftState: candidate ID cannot be empty"
        );
    }

    if (voted_for_.has_value()) {
        return voted_for_.value() == candidateId;
    }

    voted_for_ = candidateId;

    return true;
}

void RaftState::clearVote() {
    std::lock_guard<std::mutex> lock(mutex_);

    voted_for_.reset();
}

common::LogIndex RaftState::commitIndex() const {
    std::lock_guard<std::mutex> lock(mutex_);

    return commit_index_;
}

void RaftState::setCommitIndex(common::LogIndex index) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (index < commit_index_) {
        throw std::invalid_argument(
            "RaftState: commit index cannot decrease"
        );
    }

    if (index < last_applied_) {
        throw std::invalid_argument(
            "RaftState: commit index cannot be less than last applied"
        );
    }

    commit_index_ = index;
}

common::LogIndex RaftState::lastApplied() const {
    std::lock_guard<std::mutex> lock(mutex_);

    return last_applied_;
}

void RaftState::setLastApplied(common::LogIndex index) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (index < last_applied_) {
        throw std::invalid_argument(
            "RaftState: last applied index cannot decrease"
        );
    }

    if (index > commit_index_) {
        throw std::invalid_argument(
            "RaftState: cannot apply uncommitted entries"
        );
    }

    last_applied_ = index;
}

} // namespace raft
