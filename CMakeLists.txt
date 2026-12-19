cmake_minimum_required(VERSION 3.20)


project(raft_kv VERSION 1.0.0 LANGUAGES CXX)


set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


find_package(Threads REQUIRED)         
find_package(Protobuf REQUIRED)        
find_package(gRPC REQUIRED)            

set(PROTO_FILE "${CMAKE_CURRENT_SOURCE_DIR}/proto/raft.proto")
set(PROTO_SRC_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(MAKE_DIRECTORY ${PROTO_SRC_DIR})


set(PROTO_HDRS "${PROTO_SRC_DIR}/raft.pb.h" "${PROTO_SRC_DIR}/raft.grpc.pb.h")
set(PROTO_SRCS "${PROTO_SRC_DIR}/raft.pb.cc" "${PROTO_SRC_DIR}/raft.grpc.pb.cc")

add_custom_command(
    OUTPUT ${PROTO_HDRS} ${PROTO_SRCS}
    COMMAND protobuf::protoc
        --grpc_out=${PROTO_SRC_DIR}
        --cpp_out=${PROTO_SRC_DIR}
        -I ${CMAKE_CURRENT_SOURCE_DIR}/proto
        --plugin=protoc-gen-grpc=$<TARGET_FILE:gRPC::grpc_cpp_plugin>
        ${PROTO_FILE}
    DEPENDS ${PROTO_FILE}
    COMMENT "Генерация C++ файлов из ${PROTO_FILE}"
)


include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${PROTO_SRC_DIR}
)


set(SOURCES
    src/main.cpp
    src/raft_node.cpp
    ${PROTO_SRCS}
)


add_executable(raft_kv_node ${SOURCES})

# 10. Линкуем библиотеки
target_link_libraries(raft_kv_node PRIVATE
    Threads::Threads
    gRPC::grpc++
    protobuf::libprotobuf
)