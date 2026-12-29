#include "adapter/outbounds/FileLogger.hpp"
#include "infra/ConfigLoader.hpp"
#include "infra/RuntimeConfig.hpp"
#include "infra/Signals.hpp"
#include "ports/outbounds/Logger.hpp"

#include <exception>
#include <iostream>
#include <string>

RuntimeConfig loadConfig(int argc, char* argv[]) {
    if (argc > 1) {
        ConfigLoader loader;
        return loader.loadFromFile(argv[1]);
    }
    return RuntimeConfig();
}

void logConfig(Logger& logger, const RuntimeConfig& config) {
    logger.info("Configuration : FIFO League -> Runtime = " + config.leagueToRuntimeFifo);
    logger.info("Configuration : FIFO Engine -> Runtime = " + config.engineToRuntimeFifo);
    logger.info("Configuration : FIFO Runtime -> Engine = " + config.runtimeToEngineFifo);
    logger.info("Configuration : taille max message Engine = " + std::to_string(config.maxEngineMessageBytes) + " octets");
    logger.info("Configuration : taille max message League = " + std::to_string(config.maxLeagueMessageBytes) + " octets");
    logger.info("Configuration : delai de preparation = " + std::to_string(config.preparationTimeoutMs) + " ms");
    logger.info("Configuration : delai bots sans GAME_START = " +
                std::to_string(config.launchedWithoutGameStartTimeoutMs) + " ms");
    logger.info("Configuration : limites des bots par defaut = demarrage " +
                std::to_string(config.defaultBotLimits.startTimeoutMs) + " ms, tour " +
                std::to_string(config.defaultBotLimits.turnTimeoutMs) + " ms, memoire " +
                std::to_string(config.defaultBotLimits.memoryLimitMib) + " Mio, reponse " +
                std::to_string(config.defaultBotLimits.maxOutputBytes) + " octets");
}

int main(int argc, char* argv[]) {
    ignoreBrokenPipeSignal();

    try {
        RuntimeConfig config = loadConfig(argc, argv);
        FileLogger logger(config.logFile, config.printLogToConsole);

        logger.info("Demarrage du Runtime");
        logConfig(logger, config);
        logger.info("Arret du Runtime");
    } catch (const std::exception& error) {
        std::cerr << "Erreur au demarrage du Runtime : " << error.what() << std::endl;
        return 1;
    }

    return 0;
}
