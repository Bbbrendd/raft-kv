
#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <optional>

namespace raft::common {

// Идентификаторы
using NodeId = std::string;
using Term = std::uint64_t;
using LogIndex = std::uint64_t;
using Timestamp = std::uint64_t;

// Роли узла Raft
enum class NodeRole {
    FOLLOWER,
    CANDIDATE,
    LEADER
};

// Типы операций KV-хранилища
enum class KVOperation {
    GET,
    PUT,
    DELETE
};

// Состояние узла
enum class NodeStatus {
    ACTIVE,
    STOPPED,
    UNAVAILABLE
};

// Запись журнала Raft
struct LogEntry {
    LogIndex index = 0;
    Term term = 0;

    KVOperation operation = KVOperation::PUT;

    std::string key;
    std::string value;
};

// Результат операции KV
struct KVResult {
    bool success = false;

    std::optional<std::string> value;

    std::string error;
};

// Информация о состоянии узла
struct NodeState {
    NodeId id;

    NodeRole role = NodeRole::FOLLOWER;

    Term current_term = 0;

    std::optional<NodeId> voted_for;

    LogIndex commit_index = 0;

    LogIndex last_applied = 0;

    NodeStatus status = NodeStatus::ACTIVE;
};

// Информация о состоянии кластера
struct ClusterState {
    std::vector<NodeState> nodes;

    std::optional<NodeId> leader_id;

    Term current_term = 0;
};

} // namespace raft::common
