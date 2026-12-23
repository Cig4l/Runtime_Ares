#include "infra/ConfigLoader.hpp"

#include <algorithm>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>

RuntimeConfig ConfigLoader::loadFromFile(const std::string& path) const {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("impossible d'ouvrir le fichier " + path);
    }

    std::stringstream content;
    content << file.rdbuf();
    return loadFromText(content.str());
}

RuntimeConfig ConfigLoader::loadFromText(const std::string& jsonText) const {
    nlohmann::json root;
    try {
        root = nlohmann::json::parse(jsonText);
    } catch (const nlohmann::json::parse_error& error) {
        throw std::runtime_error(std::string("JSON invalide : ") + error.what());
    }

    checkIsObject(root, "la configuration");
    checkKnownKeys(root, "", {"fifos", "maxMessageBytes", "timeouts", "defaultBotLimits", "log"});

    RuntimeConfig config;
    readFifos(root, config);
    readMaxMessageBytes(root, config);
    readTimeouts(root, config);
    readDefaultBotLimits(root, config);
    readLog(root, config);
    return config;
}

void ConfigLoader::readFifos(const nlohmann::json& root, RuntimeConfig& config) const {
    if (!root.contains("fifos")) {
        return;
    }

    const nlohmann::json& fifos = root["fifos"];
    checkIsObject(fifos, "fifos");
    checkKnownKeys(fifos, "fifos", {"leagueToRuntime", "engineToRuntime", "runtimeToEngine"});

    config.leagueToRuntimeFifo = readPath(fifos, "fifos", "leagueToRuntime", config.leagueToRuntimeFifo);
    config.engineToRuntimeFifo = readPath(fifos, "fifos", "engineToRuntime", config.engineToRuntimeFifo);
    config.runtimeToEngineFifo = readPath(fifos, "fifos", "runtimeToEngine", config.runtimeToEngineFifo);
}

void ConfigLoader::readMaxMessageBytes(const nlohmann::json& root, RuntimeConfig& config) const {
    if (!root.contains("maxMessageBytes")) {
        return;
    }

    const nlohmann::json& sizes = root["maxMessageBytes"];
    checkIsObject(sizes, "maxMessageBytes");
    checkKnownKeys(sizes, "maxMessageBytes", {"engine", "league"});

    config.maxEngineMessageBytes = readPositiveInt(sizes, "maxMessageBytes", "engine", config.maxEngineMessageBytes);
    config.maxLeagueMessageBytes = readPositiveInt(sizes, "maxMessageBytes", "league", config.maxLeagueMessageBytes);
}

void ConfigLoader::readTimeouts(const nlohmann::json& root, RuntimeConfig& config) const {
    if (!root.contains("timeouts")) {
        return;
    }

    const nlohmann::json& timeouts = root["timeouts"];
    checkIsObject(timeouts, "timeouts");
    checkKnownKeys(timeouts, "timeouts", {"preparationMs", "launchedWithoutGameStartMs"});

    config.preparationTimeoutMs =
        readPositiveInt(timeouts, "timeouts", "preparationMs", config.preparationTimeoutMs);
    config.launchedWithoutGameStartTimeoutMs =
        readPositiveInt(timeouts, "timeouts", "launchedWithoutGameStartMs", config.launchedWithoutGameStartTimeoutMs);
}

void ConfigLoader::readDefaultBotLimits(const nlohmann::json& root, RuntimeConfig& config) const {
    if (!root.contains("defaultBotLimits")) {
        return;
    }

    const nlohmann::json& limits = root["defaultBotLimits"];
    checkIsObject(limits, "defaultBotLimits");
    checkKnownKeys(limits, "defaultBotLimits", {"startTimeoutMs", "turnTimeoutMs", "memoryLimitMib", "maxOutputBytes"});

    BotLimits& botLimits = config.defaultBotLimits;
    botLimits.startTimeoutMs = readPositiveInt(limits, "defaultBotLimits", "startTimeoutMs", botLimits.startTimeoutMs);
    botLimits.turnTimeoutMs = readPositiveInt(limits, "defaultBotLimits", "turnTimeoutMs", botLimits.turnTimeoutMs);
    botLimits.memoryLimitMib = readPositiveInt(limits, "defaultBotLimits", "memoryLimitMib", botLimits.memoryLimitMib);
    botLimits.maxOutputBytes = readPositiveInt(limits, "defaultBotLimits", "maxOutputBytes", botLimits.maxOutputBytes);
}

void ConfigLoader::readLog(const nlohmann::json& root, RuntimeConfig& config) const {
    if (!root.contains("log")) {
        return;
    }

    const nlohmann::json& logSettings = root["log"];
    checkIsObject(logSettings, "log");
    checkKnownKeys(logSettings, "log", {"file", "printToConsole"});

    config.logFile = readPath(logSettings, "log", "file", config.logFile);
    config.printLogToConsole = readBool(logSettings, "log", "printToConsole", config.printLogToConsole);
}

int ConfigLoader::readPositiveInt(const nlohmann::json& section, const std::string& sectionName,
                                  const std::string& key, int defaultValue) const {
    if (!section.contains(key)) {
        return defaultValue;
    }

    const nlohmann::json& value = section[key];
    std::string name = fullName(sectionName, key);

    if (!value.is_number_integer()) {
        throw std::runtime_error(name + " doit etre un nombre entier");
    }

    long long number = value.get<long long>();
    if (number <= 0) {
        throw std::runtime_error(name + " doit etre superieur a 0");
    }
    if (number > std::numeric_limits<int>::max()) {
        throw std::runtime_error(name + " est trop grand");
    }

    return static_cast<int>(number);
}

std::string ConfigLoader::readPath(const nlohmann::json& section, const std::string& sectionName,
                                   const std::string& key, const std::string& defaultValue) const {
    if (!section.contains(key)) {
        return defaultValue;
    }

    const nlohmann::json& value = section[key];
    std::string name = fullName(sectionName, key);

    if (!value.is_string()) {
        throw std::runtime_error(name + " doit etre du texte");
    }

    std::string path = value.get<std::string>();
    if (path.empty()) {
        throw std::runtime_error(name + " ne doit pas etre vide");
    }

    return path;
}

bool ConfigLoader::readBool(const nlohmann::json& section, const std::string& sectionName,
                            const std::string& key, bool defaultValue) const {
    if (!section.contains(key)) {
        return defaultValue;
    }

    const nlohmann::json& value = section[key];
    if (!value.is_boolean()) {
        throw std::runtime_error(fullName(sectionName, key) + " doit etre true ou false");
    }

    return value.get<bool>();
}

void ConfigLoader::checkIsObject(const nlohmann::json& value, const std::string& name) const {
    if (!value.is_object()) {
        throw std::runtime_error(name + " doit etre un objet JSON");
    }
}

void ConfigLoader::checkKnownKeys(const nlohmann::json& section, const std::string& sectionName,
                                  const std::vector<std::string>& allowedKeys) const {
    for (const auto& item : section.items()) {
        const std::string& key = item.key();
        bool isAllowed = std::find(allowedKeys.begin(), allowedKeys.end(), key) != allowedKeys.end();
        if (!isAllowed) {
            throw std::runtime_error("cle inconnue : " + fullName(sectionName, key));
        }
    }
}

std::string ConfigLoader::fullName(const std::string& sectionName, const std::string& key) const {
    if (sectionName.empty()) {
        return key;
    }
    return sectionName + "." + key;
}
