#include "network/grpc_server.hpp"

#include <stdexcept>
#include <utility>

namespace raft::network {

// ============================================================
// RAFT SERVICE IMPLEMENTATION
// ============================================================

GrpcServer::RaftServiceImpl::RaftServiceImpl(
    RequestVoteHandler request_vote_handler,
    AppendEntriesHandler append_entries_handler
)
    : request_vote_handler_(
        std::move(request_vote_handler)
      ),
      append_entries_handler_(
        std::move(append_entries_handler)
      )
{
}

// ============================================================
// REQUEST VOTE
// ============================================================

grpc::Status GrpcServer::RaftServiceImpl::RequestVote(
    grpc::ServerContext* context,
    const ::raft::RequestVoteRequest* request,
    ::raft::RequestVoteResponse* response
) {

    (void)context;

    if (request == nullptr || response == nullptr) {
        return grpc::Status(
            grpc::StatusCode::INVALID_ARGUMENT,
            "Invalid RequestVote arguments"
        );
    }

    if (!request_vote_handler_) {
        return grpc::Status(
            grpc::StatusCode::UNIMPLEMENTED,
            "RequestVote handler is not configured"
        );
    }

    return request_vote_handler_(
        *request,
        response
    );
}

// ============================================================
// APPEND ENTRIES
// ============================================================

grpc::Status GrpcServer::RaftServiceImpl::AppendEntries(
    grpc::ServerContext* context,
    const ::raft::AppendEntriesRequest* request,
    ::raft::AppendEntriesResponse* response
) {

    (void)context;

    if (request == nullptr || response == nullptr) {
        return grpc::Status(
            grpc::StatusCode::INVALID_ARGUMENT,
            "Invalid AppendEntries arguments"
        );
    }

    if (!append_entries_handler_) {
        return grpc::Status(
            grpc::StatusCode::UNIMPLEMENTED,
            "AppendEntries handler is not configured"
        );
    }

    return append_entries_handler_(
        *request,
        response
    );
}

// ============================================================
// SERVER CONSTRUCTOR
// ============================================================

GrpcServer::GrpcServer(
    const std::string& address,
    RequestVoteHandler request_vote_handler,
    AppendEntriesHandler append_entries_handler
)
    : address_(address)
{
    if (address_.empty()) {
        throw std::invalid_argument(
            "GrpcServer: address cannot be empty"
        );
    }

    service_ = std::make_unique<RaftServiceImpl>(
        std::move(request_vote_handler),
        std::move(append_entries_handler)
    );
}

// ============================================================
// DESTRUCTOR
// ============================================================

GrpcServer::~GrpcServer() {
    stop();
}

// ============================================================
// START
// ============================================================

void GrpcServer::start() {

    std::lock_guard<std::mutex> lock(mutex_);

    if (running_) {
        return;
    }

    grpc::ServerBuilder builder;

    builder.AddListeningPort(
        address_,
        grpc::InsecureServerCredentials()
    );

    builder.RegisterService(
        service_.get()
    );

    server_ = builder.BuildAndStart();

    if (!server_) {
        throw std::runtime_error(
            "GrpcServer: failed to start server at " +
            address_
        );
    }

    running_ = true;
}

// ============================================================
// STOP
// ============================================================

void GrpcServer::stop() {

    std::unique_ptr<grpc::Server> server;

    {
        std::lock_guard<std::mutex> lock(mutex_);

        if (!server_) {
            running_ = false;
            return;
        }

        running_ = false;

        server = std::move(server_);
    }

    server->Shutdown();
}

// ============================================================
// WAIT
// ============================================================

void GrpcServer::wait() {

    grpc::Server* server = nullptr;

    {
        std::lock_guard<std::mutex> lock(mutex_);

        if (!server_) {
            return;
        }

        server = server_.get();
    }

    server->Wait();
}

// ============================================================
// STATUS
// ============================================================

bool GrpcServer::isRunning() const {

    std::lock_guard<std::mutex> lock(mutex_);

    return running_;
}

// ============================================================
// ADDRESS
// ============================================================

const std::string& GrpcServer::address() const noexcept {
    return address_;
}

} // namespace raft::network