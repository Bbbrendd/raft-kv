
#include "common/config.hpp"

#include <cstdlib>
#include <fstream>
#include <stdexcept>

#include <nlohmann/json.hpp>

namespace raft::common {

using json = nlohmann::json;

Config Config::load(const std::filesystem::path& path) {

    Config config;

    // Проверяем существование файла
    if (std::filesystem::exists(path)) {

        std::ifstream file(path);

        if (!file.is_open()) {
            throw std::runtime_error(
                "Cannot open configuration file: " + path.string()
            );
        }

        json data;

        try {
            file >> data;
        }
        catch (const json::exception& e) {
            throw std::runtime_error(
                std::string("Invalid configuration JSON: ") + e.what()
            );
        }

        // Основные настройки узла
        if (data.contains("node")) {

            const auto& node = data["node"];

            config.node.id = node.at("id").get<std::string>();

            config.node.address =
                node.at("address").get<std::string>();
        }

        // Список узлов кластера
        if (data.contains("peers")) {

            for (const auto& peer : data["peers"]) {

                cluster::NodeConfig node;

                node.id = peer.at("id").get<std::string>();

                node.address =
                    peer.at("address").get<std::string>();

                config.peers.push_back(node);
            }
        }

        // Настройки Raft
        if (data.contains("raft")) {

            const auto& raft = data["raft"];

            if (raft.contains("election_timeout_min_ms")) {
                config.election_timeout_min =
                    std::chrono::milliseconds(
                        raft["election_timeout_min_ms"].get<int>()
                    );
            }

            if (raft.contains("election_timeout_max_ms")) {
                config.election_timeout_max =
                    std::chrono::milliseconds(
                        raft["election_timeout_max_ms"].get<int>()
                    );
            }

            if (raft.contains("heartbeat_interval_ms")) {
                config.heartbeat_interval =
                    std::chrono::milliseconds(
                        raft["heartbeat_interval_ms"].get<int>()
                    );
            }
        }

        // Настройки gRPC
        if (data.contains("grpc")) {

            config.grpc_address =
                data["grpc"].value(
                    "address",
                    config.grpc_address
                );
        }

        // Настройки HTTP
        if (data.contains("http")) {

            const auto& http = data["http"];

            config.http_address = http.value(
                "address",
                config.http_address
            );

            config.http_port = http.value(
                "port",
                config.http_port
            );
        }

        // Директория хранения
        if (data.contains("data_dir")) {

            config.data_dir =
                data["data_dir"].get<std::string>();
        }

        // Уровень логирования
        if (data.contains("log_level")) {

            config.log_level =
                data["log_level"].get<std::string>();
        }
    }

    // Переменная окружения имеет приоритет
    if (const char* env = std::getenv("RAFT_DATA_DIR")) {

        config.data_dir = env;
    }

    config.validate();

    // Создаём директорию хранения
    std::filesystem::create_directories(config.data_dir);

    return config;
}


void Config::validate() const {

    if (node.id.empty()) {
        throw std::runtime_error(
            "Node ID cannot be empty"
        );
    }

    if (node.address.empty()) {
        throw std::runtime_error(
            "Node address cannot be empty"
        );
    }

    if (election_timeout_min.count() <= 0 ||
        election_timeout_max < election_timeout_min) {

        throw std::runtime_error(
            "Invalid election timeout configuration"
        );
    }

    if (heartbeat_interval.count() <= 0) {

        throw std::runtime_error(
            "Heartbeat interval must be positive"
        );
    }

    if (heartbeat_interval >= election_timeout_min) {

        throw std::runtime_error(
            "Heartbeat interval must be smaller "
            "than minimum election timeout"
        );
    }

    if (peers.size() > 0) {

        for (const auto& peer : peers) {

            if (peer.id.empty() || peer.address.empty()) {

                throw std::runtime_error(
                    "Invalid peer configuration"
                );
            }

            if (peer.id == node.id) {

                throw std::runtime_error(
                    "Node cannot be its own peer"
                );
            }
        }
    }

    if (grpc_address.empty()) {

        throw std::runtime_error(
            "gRPC address cannot be empty"
        );
    }

    if (http_port == 0) {

        throw std::runtime_error(
            "HTTP port cannot be zero"
        );
    }

    if (data_dir.empty()) {

        throw std::runtime_error(
            "Data directory cannot be empty"
        );
    }
}

} // namespace raft::common
