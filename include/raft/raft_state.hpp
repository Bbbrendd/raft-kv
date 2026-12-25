
#pragma once

#include "common/types.hpp"

#include <mutex>
#include <optional>

namespace raft {

class RaftState {
public:
    RaftState() = default;

    // Current term.
    common::Term currentTerm() const;

    // Update current term.
    void updateTerm(common::Term term);

    // Candidate that received our vote.
    std::optional<common::NodeId> votedFor() const;

    // Try to vote for a candidate.
    bool voteFor(const common::NodeId& candidateId);

    // Clear the current vote.
    void clearVote();

    // Index of the highest committed log entry.
    common::LogIndex commitIndex() const;

    // Advance commit index.
    void setCommitIndex(common::LogIndex index);

    // Index of the highest applied log entry.
    common::LogIndex lastApplied() const;

    // Advance last applied index.
    void setLastApplied(common::LogIndex index);

private:
    mutable std::mutex mutex_;

    common::Term current_term_{0};

    std::optional<common::NodeId> voted_for_;

    common::LogIndex commit_index_{0};

    common::LogIndex last_applied_{0};
};

} // namespace raft
