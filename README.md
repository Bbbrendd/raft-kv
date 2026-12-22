
# Raft-KV

Distributed fault-tolerant Key-Value storage based on the Raft consensus algorithm.

## Overview

Raft-KV is a distributed key-value database designed to maintain consistent
data across multiple nodes.

The system uses the Raft consensus algorithm to provide:

- Leader election.
- Log replication.
- Majority-based commit.
- Persistent storage.
- Recovery after node failure.
- Fault tolerance.

## Architecture

A cluster consists of 3–5 nodes.

Each node can have one of three roles:

- Follower
- Candidate
- Leader

Only the leader accepts write operations.

Followers replicate the leader's log and apply committed entries.

## Technology Stack

| Component | Technology |
|---|---|
| Language | C++20 |
| Build system | CMake |
| Build generator | Ninja |
| RPC | gRPC |
| Serialization | Protocol Buffers |
| Containers | Docker |
| Orchestration | Docker Compose |

## Project Structure

```text
raft-kv/
│
├── CMakeLists.txt
├── Dockerfile
├── docker-compose.yml
├── .gitignore
├── README.md
│
├── proto/
│   └── raft.proto
│
├── include/
│
├── src/
│
├── tests/
│
└── data/
```

## Requirements

- CMake 3.20 or newer.
- C++20 compatible compiler.
- Protocol Buffers compiler.
- gRPC C++.
- Docker.
- Docker Compose.

## Build

Configure the project:

```bash
cmake -S . -B build -G Ninja \
    -DCMAKE_BUILD_TYPE=Debug
```

Generate the Protocol Buffers C++ files and build:

```bash
cmake --build build
```

Generated files are placed in:

```text
build/generated/
```

The generated files include:

```text
raft.pb.h
raft.pb.cc
raft.grpc.pb.h
raft.grpc.pb.cc
```

## Docker

Build the image:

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

Stop the cluster and remove its containers:

```bash
docker compose down --remove-orphans
```

Persistent node data is stored in separate Docker volumes.

## Raft RPC Protocol

The communication protocol is defined in:

```text
proto/raft.proto
```

It provides the following RPC methods:

- RequestVote
- AppendEntries

### RequestVote

Used during leader elections.

A candidate requests votes from other nodes.

### AppendEntries

Used by the leader to:

- Send heartbeats.
- Replicate log entries.
- Inform followers about committed entries.

## Node Configuration

Each node is configured through environment variables:

| Variable | Description |
|---|---|
| RAFT_NODE_ID | Unique node identifier |
| RAFT_LISTEN_ADDR | gRPC listening address |
| RAFT_PEERS | Other cluster nodes |
| RAFT_DATA_DIR | Persistent data directory |

## Development Status

Current stage:

- [x] Project build configuration.
- [x] Docker build configuration.
- [x] Docker Compose cluster configuration.
- [x] Raft gRPC protocol.
- [ ] Raft node implementation.
- [ ] Leader election.
- [ ] Heartbeat mechanism.
- [ ] Log replication.
- [ ] Commit mechanism.
- [ ] Persistent storage.
- [ ] KV API.
- [ ] Chaos API.
- [ ] Automated tests.

## License

Educational project.
