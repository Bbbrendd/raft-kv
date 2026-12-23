
#pragma once

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "cluster/node_config.hpp"

namespace raft::common {

struct Config {

    // Основные настройки
    cluster::NodeConfig node;

    // Настройки кластера
    std::vector<cluster::NodeConfig> peers;

    // Настройки Raft
    std::chrono::milliseconds election_timeout_min{1500};

    std::chrono::milliseconds election_timeout_max{3000};

    std::chrono::milliseconds heartbeat_interval{500};

    // Настройки gRPC
    std::string grpc_address = "0.0.0.0:50051";

    // Настройки HTTP API
    std::string http_address = "0.0.0.0";

    std::uint16_t http_port = 8080;

    // Хранение данных
    std::filesystem::path data_dir = "./data";

    // Настройки логирования
    std::string log_level = "INFO";

    // Проверка корректности конфигурации
    void validate() const;

    // Загрузка конфигурации из JSON
    static Config load(const std::filesystem::path& path);

};

} // namespace raft::common
