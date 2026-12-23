# Raft-KV

Distributed fault-tolerant Key-Value storage based on the Raft consensus algorithm.

## Overview

Raft-KV is a distributed key-value storage system designed to maintain consistent data across multiple nodes.

The project is built with C++20 and uses gRPC and Protocol Buffers for communication between cluster nodes.

The system is designed to provide:

- Leader election.
- Log replication.
- Majority-based commit.
- Persistent storage.
- Recovery after node failure.
- Fault tolerance.

The target cluster consists of 3–5 nodes.

## Architecture

Each node can have one of three Raft roles:

- **Follower** — receives log entries and responds to requests.
- **Candidate** — participates in leader elections.
- **Leader** — coordinates the cluster and handles write requests.

Only the leader should accept write operations. Followers replicate the leader's log and apply committed entries.

The Raft implementation is being developed incrementally.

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
├── .gitignore
├── README.md
│
├── proto/
│   └── raft.proto
│
├── include/
│   ├── common/
│   │   ├── types.hpp
│   │   ├── config.hpp
│   │   └── logger.hpp
│   │
│   └── cluster/
│       └── node_config.hpp
│
├── src/
│   ├── common/
│   │   ├── config.cpp
│   │   └── logger.cpp
│   │
│   ├── main.cpp
│   └── raft_node.cpp
│
├── tests/
│
├── data/
│
└── build/                 # Generated build files
    └── generated/         # Generated Protocol Buffers files
```

## Requirements

### Development environment

- C++20 compatible compiler.
- CMake 3.20 or newer.
- Ninja.
- Protocol Buffers compiler.
- gRPC C++ libraries.
- nlohmann/json.
- cpp-httplib.
- Docker.
- Docker Compose.

### Installing dependencies on Arch Linux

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

Build:

```bash
cmake --build build
```

Generated Protocol Buffers files are placed in:

```text
build/generated/
```

Generated files include:

```text
raft.pb.h
raft.pb.cc
raft.grpc.pb.h
raft.grpc.pb.cc
```

To clean and rebuild:

```bash
cmake --build build --clean-first
```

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

The protocol includes the following RPC methods:

- `RequestVote`
- `AppendEntries`

### RequestVote

Used during leader elections.

A candidate requests votes from other nodes to become the leader.

### AppendEntries

Used by the leader to:

- Send heartbeats.
- Replicate log entries.
- Inform followers about committed entries.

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
- Node and cluster state structures.

Configuration declarations are located in:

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

The `RAFT_DATA_DIR` environment variable can be used to override the data directory.

## Logging

The logger interface is located in:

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

The logger provides timestamped and thread-safe logging.

## Development Status

### Completed

- [x] Initial project structure.
- [x] C++20 and CMake configuration.
- [x] Docker build configuration.
- [x] Docker Compose cluster configuration.
- [x] gRPC and Protocol Buffers integration.
- [x] Raft RPC protocol definition.
- [x] Common project types.
- [x] Node configuration structure.
- [x] General configuration component.
- [x] JSON configuration loading.
- [x] Configuration validation.
- [x] Logging component.
- [x] CMake integration of common components.
- [x] Successful project compilation.

### In progress / Planned

- [ ] Complete Raft node implementation.
- [ ] Persistent Raft state.
- [ ] Leader election.
- [ ] Randomized election timeouts.
- [ ] Heartbeat mechanism.
- [ ] Vote handling.
- [ ] Log replication.
- [ ] Majority-based commit.
- [ ] Key-Value API (GET, PUT, DELETE).
- [ ] Follower-to-leader request forwarding.
- [ ] Recovery after node restart.
- [ ] Chaos API.
- [ ] Cluster event stream.
- [ ] Automated tests.
- [ ] Fault-tolerance and invariant tests.

## Development Approach

The project is developed incrementally.

Each stage introduces a separate part of the system:

1. Project infrastructure and build configuration.
2. Common types, configuration and logging.
3. Raft node foundation.
4. Leader election and heartbeat mechanism.
5. Log replication and commit.
6. Persistent storage and recovery.
7. Key-Value API.
8. Chaos API, testing and documentation.

## License

Educational project.
