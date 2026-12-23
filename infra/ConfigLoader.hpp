#pragma once

#include "infra/RuntimeConfig.hpp"

#include <nlohmann/json.hpp>

#include <string>
#include <vector>

class ConfigLoader {
public:
    RuntimeConfig loadFromFile(const std::string& path) const;
    RuntimeConfig loadFromText(const std::string& jsonText) const;

private:
    void readFifos(const nlohmann::json& root, RuntimeConfig& config) const;
    void readMaxMessageBytes(const nlohmann::json& root, RuntimeConfig& config) const;
    void readTimeouts(const nlohmann::json& root, RuntimeConfig& config) const;
    void readDefaultBotLimits(const nlohmann::json& root, RuntimeConfig& config) const;
    void readLog(const nlohmann::json& root, RuntimeConfig& config) const;

    int readPositiveInt(const nlohmann::json& section, const std::string& sectionName,
                        const std::string& key, int defaultValue) const;
    std::string readPath(const nlohmann::json& section, const std::string& sectionName,
                         const std::string& key, const std::string& defaultValue) const;
    bool readBool(const nlohmann::json& section, const std::string& sectionName,
                  const std::string& key, bool defaultValue) const;

    void checkIsObject(const nlohmann::json& value, const std::string& name) const;
    void checkKnownKeys(const nlohmann::json& section, const std::string& sectionName,
                        const std::vector<std::string>& allowedKeys) const;
    std::string fullName(const std::string& sectionName, const std::string& key) const;
};
