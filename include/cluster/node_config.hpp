
#pragma once

#include <string>

#include "common/types.hpp"

namespace raft::cluster {

struct NodeConfig {

    // Уникальный идентификатор узла
    common::NodeId id;

    // Адрес узла для gRPC
    std::string address;

};

} // namespace raft::cluster
