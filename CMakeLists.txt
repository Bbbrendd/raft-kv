
cmake_minimum_required(VERSION 3.20)

project(raft_kv
    VERSION 1.0.0
    DESCRIPTION "Distributed Raft-based Key-Value Store"
    LANGUAGES CXX
)

# ==================
# C++ CONFIGURATION
# ==================

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# =======
# OPTIONS
# =======

option(RAFT_KV_BUILD_TESTS "Build unit tests" OFF)

# =============
# DEPENDENCIES
# =============

find_package(Threads REQUIRED)
find_package(Protobuf CONFIG REQUIRED)
find_package(gRPC CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

# ============
# DIRECTORIES
# ============

set(PROTO_DIR "${CMAKE_CURRENT_SOURCE_DIR}/proto")
set(GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")

set(PROJECT_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")
set(RAFT_KV_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src")

file(MAKE_DIRECTORY "${GENERATED_DIR}")

# ===============
# PROTOBUF FILES
# ===============

set(PROTO_FILE "${PROTO_DIR}/raft.proto")

set(PROTO_SRCS
    "${GENERATED_DIR}/raft.pb.cc"
    "${GENERATED_DIR}/raft.grpc.pb.cc"
)

set(PROTO_HDRS
    "${GENERATED_DIR}/raft.pb.h"
    "${GENERATED_DIR}/raft.grpc.pb.h"
)

# ====================
# PROTOBUF GENERATION
# ====================

add_custom_command(
    OUTPUT
        ${PROTO_HDRS}
        ${PROTO_SRCS}

    COMMAND
        $<TARGET_FILE:protobuf::protoc>
        --proto_path=${PROTO_DIR}
        --cpp_out=${GENERATED_DIR}
        --grpc_out=${GENERATED_DIR}
        --plugin=protoc-gen-grpc=$<TARGET_FILE:gRPC::grpc_cpp_plugin>
        ${PROTO_FILE}

    DEPENDS
        ${PROTO_FILE}
        protobuf::protoc
        gRPC::grpc_cpp_plugin

    COMMENT "Generating C++ files from raft.proto"

    VERBATIM
)

add_custom_target(raft_kv_proto
    DEPENDS
        ${PROTO_SRCS}
        ${PROTO_HDRS}
)

# ===========================
# GENERATED PROTOCOL LIBRARY
# ===========================

add_library(raft_kv_proto_lib STATIC
    ${PROTO_SRCS}
    ${PROTO_HDRS}
)

add_dependencies(raft_kv_proto_lib raft_kv_proto)

target_include_directories(raft_kv_proto_lib PUBLIC
    "${GENERATED_DIR}"
)

target_link_libraries(raft_kv_proto_lib PUBLIC
    protobuf::libprotobuf
    gRPC::grpc++
)

# ===========================
# NETWORK LIBRARY
# ===========================

set(NETWORK_SOURCES
    "${RAFT_KV_SOURCE_DIR}/network/peer_connection.cpp"
    "${RAFT_KV_SOURCE_DIR}/network/grpc_client.cpp"
    "${RAFT_KV_SOURCE_DIR}/network/grpc_server.cpp"
)

set(NETWORK_HEADERS
    "${PROJECT_INCLUDE_DIR}/network/peer_connection.hpp"
    "${PROJECT_INCLUDE_DIR}/network/grpc_client.hpp"
    "${PROJECT_INCLUDE_DIR}/network/grpc_server.hpp"
)

set(NETWORK_FILES_EXIST TRUE)

foreach(FILE IN LISTS NETWORK_SOURCES NETWORK_HEADERS)
    if(NOT EXISTS "${FILE}")
        message(WARNING "Network file not found: ${FILE}")
        set(NETWORK_FILES_EXIST FALSE)
    endif()
endforeach()

if(NETWORK_FILES_EXIST)

    add_library(raft_kv_network STATIC
        ${NETWORK_SOURCES}
        ${NETWORK_HEADERS}
    )

    target_include_directories(raft_kv_network PUBLIC
        "${PROJECT_INCLUDE_DIR}"
        "${GENERATED_DIR}"
    )

    target_link_libraries(raft_kv_network PUBLIC
        raft_kv_proto_lib
        Threads::Threads
    )

    target_compile_options(raft_kv_network PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )

    message(STATUS "Raft-KV network library enabled.")

else()

    message(STATUS "Network library is not available yet.")

endif()

# ===========================
# PROJECT SOURCES
# ===========================

set(PROJECT_SOURCES

    # Main
    "${RAFT_KV_SOURCE_DIR}/main.cpp"
    "${RAFT_KV_SOURCE_DIR}/raft_node.cpp"

    # Storage
    "${RAFT_KV_SOURCE_DIR}/storage/persistent_storage.cpp"
    "${RAFT_KV_SOURCE_DIR}/storage/log_storage.cpp"
    "${RAFT_KV_SOURCE_DIR}/storage/state_storage.cpp"

    # Common
    "${RAFT_KV_SOURCE_DIR}/common/config.cpp"
    "${RAFT_KV_SOURCE_DIR}/common/logger.cpp"

    # Raft core
    "${RAFT_KV_SOURCE_DIR}/raft/raft_log.cpp"
    "${RAFT_KV_SOURCE_DIR}/raft/raft_state.cpp"
)

# ===============
# MAIN EXECUTABLE
# ===============

if(EXISTS "${RAFT_KV_SOURCE_DIR}/main.cpp"
   AND EXISTS "${RAFT_KV_SOURCE_DIR}/raft_node.cpp"
   AND TARGET raft_kv_network)

    add_executable(raft_kv_node
        ${PROJECT_SOURCES}
    )

    target_include_directories(raft_kv_node PRIVATE
        "${PROJECT_INCLUDE_DIR}"
        "${RAFT_KV_SOURCE_DIR}"
        "${GENERATED_DIR}"
    )

    target_link_libraries(raft_kv_node PRIVATE
        raft_kv_network
        raft_kv_proto_lib
        Threads::Threads
        nlohmann_json::nlohmann_json
    )

    target_compile_options(raft_kv_node PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )

    install(TARGETS raft_kv_node
        RUNTIME DESTINATION bin
    )

else()

    message(STATUS
        "Main Raft node is not available yet. "
        "Available modules will be built independently."
    )

endif()

# =====
# TESTS
# =====

if(RAFT_KV_BUILD_TESTS)

    enable_testing()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/CMakeLists.txt")
        add_subdirectory(tests)
    else()
        message(STATUS "Tests directory is not configured yet.")
    endif()

endif()

# =======
# SUMMARY
# =======

message(STATUS "========================================")
message(STATUS "Raft-KV configuration")
message(STATUS "========================================")
message(STATUS "Version:       ${PROJECT_VERSION}")
message(STATUS "C++ Standard:  ${CMAKE_CXX_STANDARD}")
message(STATUS "Proto file:    ${PROTO_FILE}")
message(STATUS "Generated:     ${GENERATED_DIR}")
message(STATUS "Build tests:   ${RAFT_KV_BUILD_TESTS}")
message(STATUS "Network:       ${NETWORK_FILES_EXIST}")
message(STATUS "Build tests:   ${RAFT_KV_BUILD_TESTS}")
message(STATUS "========================================")
