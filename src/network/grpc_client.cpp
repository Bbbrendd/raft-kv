#include "network/grpc_client.hpp"

#include <stdexcept>

namespace raft::network {

GrpcClient::GrpcClient(
    std::shared_ptr<PeerConnection> connection,
    std::chrono::milliseconds timeout
)
    : connection_(std::move(connection)),
      timeout_(timeout)
{
    if (!connection_) {
        throw std::invalid_argument(
            "GrpcClient: connection cannot be null"
        );
    }

    if (timeout_.count() <= 0) {
        throw std::invalid_argument(
            "GrpcClient: timeout must be positive"
        );
    }
}

grpc::Status GrpcClient::requestVote(
    const ::raft::RequestVoteRequest& request,
    ::raft::RequestVoteResponse& response
) {

    grpc::ClientContext context;

    context.set_deadline(
        std::chrono::system_clock::now() + timeout_
    );

    return connection_->stub().RequestVote(
        &context,
        request,
        &response
    );
}

grpc::Status GrpcClient::appendEntries(
    const ::raft::AppendEntriesRequest& request,
    ::raft::AppendEntriesResponse& response
) {

    grpc::ClientContext context;

    context.set_deadline(
        std::chrono::system_clock::now() + timeout_
    );

    return connection_->stub().AppendEntries(
        &context,
        request,
        &response
    );
}

const std::string& GrpcClient::peerId() const noexcept {
    return connection_->nodeId();
}

} // namespace raft::network