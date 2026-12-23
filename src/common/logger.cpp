
#include "common/logger.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace raft::common {

Logger::Logger(LogLevel level)
    : current_level_(level) {}


void Logger::set_level(LogLevel level) {

    std::lock_guard<std::mutex> lock(mutex_);

    current_level_ = level;
}


void Logger::debug(std::string_view message) {

    log(LogLevel::DEBUG, message);
}


void Logger::info(std::string_view message) {

    log(LogLevel::INFO, message);
}


void Logger::warning(std::string_view message) {

    log(LogLevel::WARNING, message);
}


void Logger::error(std::string_view message) {

    log(LogLevel::ERROR, message);
}


void Logger::log(
    LogLevel level,
    std::string_view message
) {

    std::lock_guard<std::mutex> lock(mutex_);

    if (level < current_level_) {
        return;
    }

    std::ostream& output =
        (level == LogLevel::ERROR ||
         level == LogLevel::WARNING)
            ? std::cerr
            : std::cout;

    output
        << "["
        << current_timestamp()
        << "] "
        << "["
        << level_to_string(level)
        << "] "
        << message
        << '\n';

    output.flush();
}


std::string Logger::level_to_string(LogLevel level) {

    switch (level) {

        case LogLevel::DEBUG:
            return "DEBUG";

        case LogLevel::INFO:
            return "INFO";

        case LogLevel::WARNING:
            return "WARNING";

        case LogLevel::ERROR:
            return "ERROR";

        default:
            return "UNKNOWN";
    }
}


std::string Logger::current_timestamp() {

    const auto now =
        std::chrono::system_clock::now();

    const auto time =
        std::chrono::system_clock::to_time_t(now);

    std::tm tm{};

#ifdef _WIN32
    localtime_s(&tm, &time);
#else
    localtime_r(&time, &tm);
#endif

    std::ostringstream stream;

    stream << std::put_time(
        &tm,
        "%Y-%m-%d %H:%M:%S"
    );

    return stream.str();
}

} // namespace raft::common
