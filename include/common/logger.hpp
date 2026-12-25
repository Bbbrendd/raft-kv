
#pragma once

#include <mutex>
#include <string>
#include <string_view>

namespace raft::common {

enum class LogLevel {
    DEBUG = 0,
    INFO,
    WARNING,
    ERROR
};

class Logger {

public:

    explicit Logger(
        LogLevel level = LogLevel::INFO
    );

    void set_level(LogLevel level);

    void debug(std::string_view message);

    void info(std::string_view message);

    void warning(std::string_view message);

    void error(std::string_view message);

    void log(
        LogLevel level,
        std::string_view message
    );

private:

    LogLevel current_level_;

    std::mutex mutex_;

    static std::string level_to_string(LogLevel level);

    static std::string current_timestamp();

};

} // namespace raft::common
