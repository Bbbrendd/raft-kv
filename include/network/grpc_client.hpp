#pragma once

#include <memory>
#include <chrono>

#include <grpcpp/grpcpp.h>

#include "network/peer_connection.hpp"
#include "raft.grpc.pb.h"

namespace raft::network {

class GrpcClient {
public:
    explicit GrpcClient(
        std::shared_ptr<PeerConnection> connection,
        std::chrono::milliseconds timeout =
            std::chrono::milliseconds(1000)
    );

    // Request a vote from another node.
    grpc::Status requestVote(
        const ::raft::RequestVoteRequest& request,
        ::raft::RequestVoteResponse& response
    );

    // Send log entries or heartbeat.
    grpc::Status appendEntries(
        const ::raft::AppendEntriesRequest& request,
        ::raft::AppendEntriesResponse& response
    );

    // Get remote node identifier.
    const std::string& peerId() const noexcept;

private:
    std::shared_ptr<PeerConnection> connection_;

    std::chrono::milliseconds timeout_;
};

} // namespace raft::network