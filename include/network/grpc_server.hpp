#pragma once

#include <memory>
#include <string>
#include <functional>
#include <mutex>

#include <grpcpp/grpcpp.h>

#include "raft.grpc.pb.h"

namespace raft::network {

class GrpcServer {
public:

    using RequestVoteHandler =
        std::function<grpc::Status(
            const ::raft::RequestVoteRequest&,
            ::raft::RequestVoteResponse*
        )>;

    using AppendEntriesHandler =
        std::function<grpc::Status(
            const ::raft::AppendEntriesRequest&,
            ::raft::AppendEntriesResponse*
        )>;

    GrpcServer(
        const std::string& address,
        RequestVoteHandler request_vote_handler,
        AppendEntriesHandler append_entries_handler
    );

    ~GrpcServer();

    GrpcServer(const GrpcServer&) = delete;
    GrpcServer& operator=(const GrpcServer&) = delete;

    // Start the gRPC server.
    void start();

    // Stop the gRPC server.
    void stop();

    // Wait for server termination.
    void wait();

    // Check whether the server is running.
    bool isRunning() const;

    // Get listening address.
    const std::string& address() const noexcept;

private:

    class RaftServiceImpl final
        : public ::raft::RaftService::Service {

    public:

        RaftServiceImpl(
            RequestVoteHandler request_vote_handler,
            AppendEntriesHandler append_entries_handler
        );

        grpc::Status RequestVote(
            grpc::ServerContext* context,
            const ::raft::RequestVoteRequest* request,
            ::raft::RequestVoteResponse* response
        ) override;

        grpc::Status AppendEntries(
            grpc::ServerContext* context,
            const ::raft::AppendEntriesRequest* request,
            ::raft::AppendEntriesResponse* response
        ) override;

    private:

        RequestVoteHandler request_vote_handler_;

        AppendEntriesHandler append_entries_handler_;
    };

    std::string address_;

    std::unique_ptr<RaftServiceImpl> service_;

    std::unique_ptr<grpc::Server> server_;

    mutable std::mutex mutex_;

    bool running_ = false;
};

} // namespace raft::network