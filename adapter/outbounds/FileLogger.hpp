#pragma once

#include "ports/outbounds/Logger.hpp"

#include <chrono>
#include <fstream>
#include <string>

std::string formatTimestamp(std::chrono::system_clock::time_point time);

class FileLogger : public Logger {
public:
    FileLogger(const std::string& filePath, bool printToConsole);

    void log(LogLevel level, const std::string& message) override;

private:
    std::string replaceNewLines(const std::string& text) const;

    std::ofstream file;
    bool alsoPrintToConsole;
};
