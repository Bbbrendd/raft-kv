#pragma once

#include "storage/persistent_storage.hpp"
#include "common/types.hpp"

#include <mutex>
#include <optional>

namespace raft::storage {

struct PersistentRaftState {
    common::Term current_term = 0;

    std::optional<common::NodeId> voted_for;
};

class StateStorage : public PersistentStorage {
public:
    explicit StateStorage(
        const std::filesystem::path& directory
    );

    // Save persistent Raft state.
    void save(const PersistentRaftState& state);

    // Load persistent Raft state.
    // Returns default state if no file exists.
    PersistentRaftState load();

    // Remove saved state.
    void clear();

private:
    static constexpr const char* FILE_NAME = "raft_state.bin";

    mutable std::mutex mutex_;
};

} // namespace raft::storage