<<<<<<< HEAD

# ============================================================
# BUILD STAGE
# ============================================================

FROM ubuntu:24.04 AS build

ENV DEBIAN_FRONTEND=noninteractive

# ------------------------------------------------------------
# BUILD DEPENDENCIES
# ------------------------------------------------------------

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    ninja-build \
    pkg-config \
    libgrpc++-dev \
    libprotobuf-dev \
    protobuf-compiler \
    protobuf-compiler-grpc \
    nlohmann-json3-dev \
    libcpp-httplib-dev \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

# ------------------------------------------------------------
# WORKING DIRECTORY
# ------------------------------------------------------------

WORKDIR /src

# ------------------------------------------------------------
# COPY PROJECT FILES
# ------------------------------------------------------------

COPY CMakeLists.txt ./
COPY proto ./proto

COPY src ./src
COPY include ./include
COPY tests ./tests

# ------------------------------------------------------------
# CONFIGURE
# ------------------------------------------------------------

RUN cmake \
    -S . \
    -B build \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DRAFT_KV_BUILD_TESTS=OFF

# ------------------------------------------------------------
# BUILD
# ------------------------------------------------------------

RUN cmake --build build --target raft_kv_node

# ============================================================
# RUNTIME STAGE
# ============================================================

FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

# ------------------------------------------------------------
# RUNTIME DEPENDENCIES
# ------------------------------------------------------------

RUN apt-get update && apt-get install -y --no-install-recommends \
    libgrpc++1.51t64 \
    libprotobuf32t64 \
    libcpp-httplib0.14t64 \
    curl \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

# ------------------------------------------------------------
# CREATE NON-ROOT USER
# ------------------------------------------------------------

RUN useradd \
    --system \
    --home /var/lib/raft-kv \
    --create-home \
    raft

# ------------------------------------------------------------
# COPY EXECUTABLE
# ------------------------------------------------------------

COPY --from=build \
    /src/build/raft_kv_node \
    /usr/local/bin/raft_kv_node

# ------------------------------------------------------------
# DATA DIRECTORY
# ------------------------------------------------------------

RUN mkdir -p /var/lib/raft-kv/data \
    && chown -R raft:raft /var/lib/raft-kv

ENV RAFT_DATA_DIR=/var/lib/raft-kv/data

VOLUME ["/var/lib/raft-kv/data"]

# ------------------------------------------------------------
# NETWORK
# ------------------------------------------------------------

EXPOSE 50051
EXPOSE 8080

# ------------------------------------------------------------
# SECURITY
# ------------------------------------------------------------

USER raft

# ------------------------------------------------------------
# HEALTH CHECK
# ------------------------------------------------------------

HEALTHCHECK \
    --interval=5s \
    --timeout=2s \
    --start-period=10s \
    --retries=5 \
    CMD curl -fsS http://127.0.0.1:8080/health || exit 1

# ------------------------------------------------------------
# ENTRYPOINT
# ------------------------------------------------------------

ENTRYPOINT ["raft_kv_node"]
=======
FROM ubuntu:24.04 AS build
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential cmake ninja-build pkg-config \
        libgrpc++-dev libprotobuf-dev protobuf-compiler protobuf-compiler-grpc \
        nlohmann-json3-dev libcpp-httplib-dev \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY CMakeLists.txt ./
COPY proto ./proto
COPY src ./src
COPY tests ./tests
RUN cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DRAFT_KV_BUILD_TESTS=OFF \
    && cmake --build build --target raft_kv_node

FROM ubuntu:24.04
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
        libgrpc++1.51t64 libprotobuf32t64 libcpp-httplib0.14t64 curl ca-certificates \
    && rm -rf /var/lib/apt/lists/* \
    && useradd --system --home /var/lib/raft-kv --create-home raft
COPY --from=build /src/build/raft_kv_node /usr/local/bin/raft_kv_node
USER raft
ENV RAFT_DATA_DIR=/var/lib/raft-kv/data
VOLUME /var/lib/raft-kv/data
EXPOSE 50051 8080
HEALTHCHECK --interval=5s --timeout=2s --retries=5 CMD curl -fsS http://127.0.0.1:8080/health || exit 1
ENTRYPOINT ["raft_kv_node"]
>>>>>>> 3dabc23f612d1f8f0034748ffc4bd4ee280a3446
