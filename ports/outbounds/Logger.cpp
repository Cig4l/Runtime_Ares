#include "ports/outbounds/Logger.hpp"

std::string logLevelName(LogLevel level) {
    if (level == LogLevel::Warning) {
        return "WARNING";
    }
    if (level == LogLevel::Error) {
        return "ERROR";
    }
    return "INFO";
}

void Logger::info(const std::string& message) {
    log(LogLevel::Info, message);
}

void Logger::warning(const std::string& message) {
    log(LogLevel::Warning, message);
}

void Logger::error(const std::string& message) {
    log(LogLevel::Error, message);
}
