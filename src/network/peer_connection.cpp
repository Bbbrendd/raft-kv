#include "network/peer_connection.hpp"

#include <stdexcept>

namespace raft::network {

PeerConnection::PeerConnection(
    const std::string& node_id,
    const std::string& address
)
    : node_id_(node_id),
      address_(address)
{
    if (node_id_.empty()) {
        throw std::invalid_argument(
            "PeerConnection: node ID cannot be empty"
        );
    }

    if (address_.empty()) {
        throw std::invalid_argument(
            "PeerConnection: address cannot be empty"
        );
    }

    channel_ = grpc::CreateChannel(
        address_,
        grpc::InsecureChannelCredentials()
    );

    if (!channel_) {
        throw std::runtime_error(
            "PeerConnection: failed to create gRPC channel"
        );
    }

    stub_ = ::raft::RaftService::NewStub(channel_);

    if (!stub_) {
        throw std::runtime_error(
            "PeerConnection: failed to create gRPC stub"
        );
    }
}

const std::string& PeerConnection::nodeId() const noexcept {
    return node_id_;
}

const std::string& PeerConnection::address() const noexcept {
    return address_;
}

bool PeerConnection::isConnected() const {
    return channel_->GetState(false) ==
           GRPC_CHANNEL_READY;
}

bool PeerConnection::waitForConnection(
    std::chrono::milliseconds timeout
) const {

    const auto deadline =
        std::chrono::system_clock::now() + timeout;

    return channel_->WaitForConnected(deadline);
}

::raft::RaftService::Stub& PeerConnection::stub() {
    return *stub_;
}

std::shared_ptr<grpc::Channel>
PeerConnection::channel() const {
    return channel_;
}

} // namespace raft::network