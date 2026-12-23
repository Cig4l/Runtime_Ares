#include "adapter/outbounds/FileLogger.hpp"

#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <system_error>

std::string formatTimestamp(std::chrono::system_clock::time_point time) {
    std::time_t seconds = std::chrono::system_clock::to_time_t(time);
    std::tm utcTime{};
    gmtime_r(&seconds, &utcTime);

    long long totalMilliseconds =
        std::chrono::duration_cast<std::chrono::milliseconds>(time.time_since_epoch()).count();
    long long milliseconds = totalMilliseconds % 1000;

    std::ostringstream text;
    text << std::put_time(&utcTime, "%Y-%m-%dT%H:%M:%S");
    text << "." << std::setw(3) << std::setfill('0') << milliseconds << "Z";
    return text.str();
}

FileLogger::FileLogger(const std::string& filePath, bool printToConsole) {
    alsoPrintToConsole = printToConsole;

    std::filesystem::path path(filePath);
    if (path.has_parent_path()) {
        std::error_code error;
        std::filesystem::create_directories(path.parent_path(), error);
        if (error) {
            throw std::runtime_error("impossible de creer le dossier du journal " + path.parent_path().string());
        }
    }

    file.open(filePath, std::ios::app);
    if (!file.is_open()) {
        throw std::runtime_error("impossible d'ouvrir le journal " + filePath);
    }
}

void FileLogger::log(LogLevel level, const std::string& message) {
    std::string timestamp = formatTimestamp(std::chrono::system_clock::now());
    std::string line = timestamp + " [" + logLevelName(level) + "] " + replaceNewLines(message);

    file << line << std::endl;

    if (alsoPrintToConsole) {
        std::cout << line << std::endl;
    }
}

std::string FileLogger::replaceNewLines(const std::string& text) const {
    std::string result;
    for (char character : text) {
        if (character == '\n') {
            result += "\\n";
        } else if (character == '\r') {
            result += "\\r";
        } else {
            result += character;
        }
    }
    return result;
}
