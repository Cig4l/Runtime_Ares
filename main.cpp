#include "infra/ConfigLoader.hpp"
#include "infra/RuntimeConfig.hpp"

#include <exception>
#include <iostream>
#include <string>

void printConfig(const RuntimeConfig& config) {
    std::cout << "Configuration du Runtime" << std::endl;
    std::cout << "  FIFO League -> Runtime : " << config.leagueToRuntimeFifo << std::endl;
    std::cout << "  FIFO Engine -> Runtime : " << config.engineToRuntimeFifo << std::endl;
    std::cout << "  FIFO Runtime -> Engine : " << config.runtimeToEngineFifo << std::endl;
    std::cout << "  Taille max message Engine : " << config.maxEngineMessageBytes << " octets" << std::endl;
    std::cout << "  Taille max message League : " << config.maxLeagueMessageBytes << " octets" << std::endl;
    std::cout << "  Delai de preparation : " << config.preparationTimeoutMs << " ms" << std::endl;
    std::cout << "  Delai bots sans GAME_START : " << config.launchedWithoutGameStartTimeoutMs << " ms" << std::endl;
    std::cout << "  Limites des bots par defaut :" << std::endl;
    std::cout << "    demarrage : " << config.defaultBotLimits.startTimeoutMs << " ms" << std::endl;
    std::cout << "    tour : " << config.defaultBotLimits.turnTimeoutMs << " ms" << std::endl;
    std::cout << "    memoire : " << config.defaultBotLimits.memoryLimitMib << " Mio" << std::endl;
    std::cout << "    taille de reponse : " << config.defaultBotLimits.maxOutputBytes << " octets" << std::endl;
}

int main(int argc, char* argv[]) {
    RuntimeConfig config;

    if (argc > 1) {
        std::string configPath = argv[1];
        ConfigLoader loader;
        try {
            config = loader.loadFromFile(configPath);
        } catch (const std::exception& error) {
            std::cerr << "Erreur de configuration : " << error.what() << std::endl;
            return 1;
        }
    }

    printConfig(config);
    return 0;
}
