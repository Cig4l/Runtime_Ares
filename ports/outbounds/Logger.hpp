#pragma once

#include <string>

enum class LogLevel {
    Info,
    Warning,
    Error
};

std::string logLevelName(LogLevel level);

class Logger {
public:
    virtual ~Logger() = default;

    virtual void log(LogLevel level, const std::string& message) = 0;

    void info(const std::string& message);
    void warning(const std::string& message);
    void error(const std::string& message);
};
