#include "adapter/outbounds/MemoryLogger.hpp"

void MemoryLogger::log(LogLevel level, const std::string& message) {
    LogEntry entry;
    entry.level = level;
    entry.message = message;
    recordedEntries.push_back(entry);
}

const std::vector<LogEntry>& MemoryLogger::entries() const {
    return recordedEntries;
}
