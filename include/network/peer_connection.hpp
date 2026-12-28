#pragma once

#include <memory>
#include <string>
#include <chrono>

#include <grpcpp/grpcpp.h>

#include "raft.grpc.pb.h"

namespace raft::network {

class PeerConnection {
public:
    explicit PeerConnection(
        const std::string& node_id,
        const std::string& address
    );

    ~PeerConnection() = default;

    PeerConnection(const PeerConnection&) = delete;
    PeerConnection& operator=(const PeerConnection&) = delete;

    // Node identifier.
    const std::string& nodeId() const noexcept;

    // Remote node address.
    const std::string& address() const noexcept;

    // Check whether the connection is ready.
    bool isConnected() const;

    // Wait until the connection becomes ready.
    bool waitForConnection(
        std::chrono::milliseconds timeout
    ) const;

    // Access the gRPC stub.
    ::raft::RaftService::Stub& stub();

    // Access the gRPC channel.
    std::shared_ptr<grpc::Channel> channel() const;

private:
    std::string node_id_;

    std::string address_;

    std::shared_ptr<grpc::Channel> channel_;

    std::unique_ptr<::raft::RaftService::Stub> stub_;
};

} // namespace raft::network