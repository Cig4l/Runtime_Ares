#pragma once

#include <string>

struct BotLimits {
    int startTimeoutMs = 3000;
    int turnTimeoutMs = 500;
    int memoryLimitMib = 128;
    int maxOutputBytes = 1024;
};

struct RuntimeConfig {
    std::string leagueToRuntimeFifo = "/tmp/ares/league-to-runtime.fifo";
    std::string engineToRuntimeFifo = "/tmp/ares/engine-to-runtime.fifo";
    std::string runtimeToEngineFifo = "/tmp/ares/runtime-to-engine.fifo";

    int maxEngineMessageBytes = 1048576;
    int maxLeagueMessageBytes = 65536;

    int preparationTimeoutMs = 5000;
    int launchedWithoutGameStartTimeoutMs = 30000;

    BotLimits defaultBotLimits;

    std::string logFile = "/tmp/ares/runtime.log";
    bool printLogToConsole = true;
};
