# Raft-KV

Distributed fault-tolerant Key-Value storage based on the Raft consensus algorithm.

## Overview

Raft-KV is a distributed key-value storage system designed to maintain consistent data across multiple nodes using the Raft consensus algorithm.

The project is written in C++20 and uses gRPC and Protocol Buffers for communication between cluster nodes.

The system is designed to provide:

- Leader election.
- Replicated log.
- Majority-based commit.
- Persistent storage.
- Recovery after node failure.
- Fault tolerance.
- Distributed key-value operations.

The target cluster consists of 3–5 nodes.

## Architecture

Each Raft node can have one of three roles:

- **Follower** — receives log entries and responds to requests.
- **Candidate** — participates in leader elections.
- **Leader** — coordinates the cluster and handles write requests.

Only the leader should accept write operations. Followers replicate the leader's log and apply committed entries.

The Raft implementation is developed incrementally, with individual components implemented and tested before integration.

### Raft Core

The core Raft components are located in `include/raft/` and `src/raft/`.

Currently implemented components:

**RaftState**

Manages the persistent and replicated state required by the Raft protocol:

- Current term.
- Voted-for candidate.
- Commit index.
- Last applied index.
- Thread-safe state access.
- Validation of state transitions.

**RaftLog**

Manages the node's Raft log:

- Appending new entries.
- Retrieving entries by index.
- Retrieving entries from a specified index.
- Truncating entries.
- Getting the last log index and term.
- Clearing the log.

The in-memory `RaftLog` uses a `std::vector` and sequential log indexes starting at 1. Persistence is provided separately by the storage layer; integration between the Raft core and persistent storage is a subsequent task. Snapshot support is not implemented yet.

### Network Communication

The network module is located in `include/network/` and `src/network/`.

It provides the gRPC communication infrastructure required for communication between Raft cluster nodes.

**PeerConnection**

Represents a connection to another Raft node:

- Stores the peer node ID and address.
- Creates a gRPC channel.
- Creates a generated Raft service stub.
- Checks channel connectivity.
- Supports waiting for a connection.

**GrpcClient**

Provides a client interface for Raft RPC calls:

- Sends `RequestVote` requests.
- Sends `AppendEntries` requests.
- Applies deadlines to RPC calls.
- Returns gRPC status information to the caller.

**GrpcServer**

Provides the server-side gRPC interface:

- Implements the generated `RaftService`.
- Handles `RequestVote` RPC calls.
- Handles `AppendEntries` RPC calls.
- Delegates RPC processing to registered handlers.
- Supports starting, stopping and waiting for the server.

The network module is built as a separate static library named `raft_kv_network`. It depends on `raft_kv_proto_lib`, which contains the generated Protocol Buffers and gRPC code.

The network infrastructure is implemented, but integration with the Raft node, election logic and replication logic is still pending.

## Technology Stack

| Component | Technology |
|---|---|
| Language | C++20 |
| Build system | CMake |
| Build generator | Ninja |
| RPC framework | gRPC |
| Serialization | Protocol Buffers |
| JSON configuration | nlohmann/json |
| HTTP support | cpp-httplib |
| Containers | Docker |
| Orchestration | Docker Compose |

## Project Structure

```text
raft-kv/
│
├── CMakeLists.txt
├── Dockerfile
├── docker-compose.yml
├── README.md
├── .gitignore
│
├── proto/
│   └── raft.proto
│
├── include/
│   ├── raft/
│   │   ├── raft_node.hpp
│   │   ├── raft_state.hpp
│   │   ├── raft_log.hpp
│   │   ├── election.hpp
│   │   ├── replication.hpp
│   │   └── heartbeat.hpp
│   │
│   ├── kv/
│   │   ├── kv_store.hpp
│   │   ├── kv_service.hpp
│   │   └── kv_types.hpp
│   │
│   ├── storage/
│   │   ├── persistent_storage.hpp
│   │   ├── log_storage.hpp
│   │   └── state_storage.hpp
│   │
│   ├── network/
│   │   ├── peer_connection.hpp
│   │   ├── grpc_client.hpp
│   │   └── grpc_server.hpp
│   │
│   ├── cluster/
│   │   └── node_config.hpp
│   │
│   └── common/
│       ├── config.hpp
│       ├── logger.hpp
│       └── types.hpp
│
├── src/
│   ├── raft/
│   │   ├── raft_state.cpp
│   │   └── raft_log.cpp
│   │
│   ├── kv/
│   │   ├── kv_store.cpp
│   │   └── kv_service.cpp
│   │
│   ├── storage/
│   │   ├── persistent_storage.cpp
│   │   ├── log_storage.cpp
│   │   └── state_storage.cpp
│   │
│   ├── network/
│   │   ├── peer_connection.cpp
│   │   ├── grpc_client.cpp
│   │   └── grpc_server.cpp
│   │
│   └── common/
│       ├── config.cpp
│       └── logger.cpp
│
├── tests/
│   ├── unit/
│   ├── integration/
│   └── chaos/
│
├── config/
├── scripts/
├── data/
│
└── docs/
    ├── architecture.md
    ├── raft_algorithm.md
    ├── grpc_protocol.md
    ├── storage.md
    └── api.md
```

The structure above represents the planned project architecture. Some directories and files are not implemented yet. In particular, the main executable entry point and complete Raft node implementation are still pending.

## Requirements

### Development Environment

- C++20 compatible compiler.
- CMake 3.20 or newer.
- Ninja.
- Protocol Buffers compiler.
- gRPC C++ libraries.
- nlohmann/json.
- cpp-httplib.
- Docker.
- Docker Compose.

### Installing Dependencies on Arch Linux

```bash
sudo pacman -S --needed \
    base-devel \
    cmake \
    ninja \
    pkgconf \
    grpc \
    protobuf \
    nlohmann-json \
    cpp-httplib
```

## Build

Configure the project:

```bash
cmake -S . -B build -G Ninja \
    -DCMAKE_BUILD_TYPE=Debug
```

Generate Protocol Buffers files:

```bash
cmake --build build --target raft_kv_proto
```

Build the network module:

```bash
cmake --build build --target raft_kv_network
```

Build all currently configured targets:

```bash
cmake --build build
```

Clean and rebuild:

```bash
cmake --build build --clean-first
```

Generated Protocol Buffers files are placed in:

```text
build/generated/
```

Generated files:

```text
raft.pb.h
raft.pb.cc
raft.grpc.pb.h
raft.grpc.pb.cc
```

The generated files are not committed to the repository.

### Build Targets

| Target | Description |
|---|---|
| `raft_kv_proto` | Generates Protocol Buffers and gRPC sources |
| `raft_kv_proto_lib` | Static library containing generated protocol code |
| `raft_kv_network` | Static library containing network communication components |
| `raft_kv_node` | Planned main executable; requires the Raft node entry-point sources |

The main executable is not available yet because `main.cpp` and `raft_node.cpp` have not been implemented.

## Docker

Build the Docker image:

```bash
docker build -t raft-kv:latest .
```

Start the cluster:

```bash
docker compose up --build
```

Stop the cluster:

```bash
docker compose down
```

Stop the cluster and remove orphan containers:

```bash
docker compose down --remove-orphans
```

Persistent node data is intended to be stored in separate Docker volumes.

## Raft RPC Protocol

The communication protocol is defined in:

```text
proto/raft.proto
```

The protocol currently defines two RPC methods:

- `RequestVote`
- `AppendEntries`

### RequestVote

Used during leader elections.

A candidate requests votes from other nodes to become the leader.

The request contains:

- Candidate's current term.
- Candidate node ID.
- Last log index.
- Last log term.

### AppendEntries

Used by the leader to:

- Send heartbeats.
- Replicate log entries.
- Inform followers about committed entries.

The request contains:

- Leader's current term.
- Leader node ID.
- Previous log index and term.
- Entries to replicate.
- Leader commit index.

## Common Types and Configuration

Common project types are defined in:

```text
include/common/types.hpp
```

They include:

- Node identifiers.
- Raft terms.
- Log indexes.
- Node roles and statuses.
- KV operation types.
- Log entries.
- KV operation results.
- Node and cluster state structures.

### Configuration

Configuration declarations:

```text
include/common/config.hpp
```

Implementation:

```text
src/common/config.cpp
```

The configuration component provides:

- Node configuration.
- Cluster peer configuration.
- Election timeout settings.
- Heartbeat interval.
- gRPC and HTTP settings.
- Data directory settings.
- Configuration validation.
- JSON configuration loading.

Configuration is currently loaded using `nlohmann/json`.

The `RAFT_DATA_DIR` environment variable can override the configured data directory.

Although the planned configuration directory uses `.yaml` filenames, YAML parsing has not been implemented.

## Logging

Logger interface:

```text
include/common/logger.hpp
```

Implementation:

```text
src/common/logger.cpp
```

Supported log levels:

- DEBUG
- INFO
- WARNING
- ERROR

The logger provides timestamped, thread-safe logging.

## Persistent Storage

The storage components are located in:

```text
include/storage/
├── persistent_storage.hpp
├── log_storage.hpp
└── state_storage.hpp

src/storage/
├── persistent_storage.cpp
├── log_storage.cpp
└── state_storage.cpp
```

The storage layer currently provides:

- `PersistentStorage` — common filesystem operations and atomic file replacement through a temporary file.
- `LogStorage` — binary serialization and deserialization of Raft log entries.
- `StateStorage` — binary persistence of the current Raft term and the node's `voted_for` value.
- Format validation, including file signatures, format versions, data-length checks and checksums.
- Detection of corrupted or truncated storage files.

The log and state files are stored in the configured data directory as `raft_log.bin` and `raft_state.bin`.

The storage classes are implemented as separate components. Their integration with `RaftState`/`RaftLog`, startup recovery, and crash-durability guarantees still need to be completed and tested. In particular, flushing a C++ stream and renaming a file does not by itself guarantee that data has reached stable storage after a power loss.

## Network Communication

The network module is implemented using gRPC and Protocol Buffers.

Source files:

```text
include/network/
├── peer_connection.hpp
├── grpc_client.hpp
└── grpc_server.hpp

src/network/
├── peer_connection.cpp
├── grpc_client.cpp
└── grpc_server.cpp
```

### PeerConnection

Manages a connection to an individual cluster peer.

It provides:

- Peer ID and address management.
- gRPC channel creation.
- Raft service stub creation.
- Connection readiness checks.
- Connection waiting with a timeout.

### GrpcClient

Provides client-side access to the Raft RPC service.

Supported operations:

- `RequestVote`
- `AppendEntries`

Each RPC call uses a `grpc::ClientContext` with a configured deadline.

### GrpcServer

Provides the server-side implementation of the Raft RPC service.

It:

- Registers the generated `RaftService`.
- Accepts incoming `RequestVote` calls.
- Accepts incoming `AppendEntries` calls.
- Delegates request handling to application-provided callbacks.
- Supports server startup, shutdown and waiting.

The server's handlers are expected to be supplied by the Raft node implementation.

The network library is currently independent of the Raft node. Full integration, including request processing, elections and replication, remains planned.

## Development Status

### Completed

- [x] Initial project infrastructure.
- [x] C++20 configuration.
- [x] CMake build configuration.
- [x] Docker and Docker Compose infrastructure.
- [x] gRPC and Protocol Buffers integration.
- [x] Raft RPC protocol definition.
- [x] Common project types.
- [x] Node configuration structure.
- [x] General configuration component.
- [x] JSON configuration loading.
- [x] Configuration validation.
- [x] Logging component.
- [x] RaftState implementation.
- [x] RaftLog implementation.
- [x] Persistent storage base class.
- [x] Binary Raft log storage.
- [x] Persistent Raft term and vote storage.
- [x] Storage-file format validation and checksums.
- [x] PeerConnection implementation.
- [x] gRPC client implementation.
- [x] gRPC server implementation.
- [x] Separate CMake network library target.

### In Progress / Planned

- [ ] Complete Raft node implementation.
- [ ] Integrate persistent state storage with `RaftState`.
- [ ] Integrate persistent log storage with `RaftLog`.
- [ ] Startup recovery from persisted state and log.
- [ ] Verify crash consistency and durable writes.
- [ ] Leader election.
- [ ] Randomized election timeouts.
- [ ] Heartbeat mechanism.
- [ ] Vote handling.
- [ ] Log replication.
- [ ] Majority-based commit.
- [ ] State machine application.
- [ ] Key-Value API (GET, PUT, DELETE).
- [ ] Follower-to-leader request forwarding.
- [ ] Recovery after node restart.
- [ ] Snapshot support.
- [ ] Chaos API.
- [ ] Cluster event stream.
- [ ] Automated unit tests.
- [ ] Integration tests.
- [ ] Fault-tolerance and invariant tests.

## Development Roadmap

The project is developed incrementally.

1. Project infrastructure and build configuration.
2. Common types, configuration and logging.
3. Raft core structures (`RaftState`, `RaftLog`).
4. Persistent storage components for the Raft log and node state.
5. Network communication infrastructure (gRPC client, server and peer connections).
6. Raft node implementation and storage integration.
7. Leader election and heartbeat mechanism.
8. Log replication and majority-based commit.
9. Startup recovery and state-machine application.
10. Key-Value storage and API.
11. Cluster management, testing and documentation.

## License

Educational project.