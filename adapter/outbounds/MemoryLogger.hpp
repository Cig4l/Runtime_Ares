#pragma once

#include "ports/outbounds/Logger.hpp"

#include <string>
#include <vector>

struct LogEntry {
    LogLevel level;
    std::string message;
};

class MemoryLogger : public Logger {
public:
    void log(LogLevel level, const std::string& message) override;

    const std::vector<LogEntry>& entries() const;

private:
    std::vector<LogEntry> recordedEntries;
};
