#include "tests/ConfigLoaderTests.hpp"

#include "infra/ConfigLoader.hpp"
#include "infra/RuntimeConfig.hpp"

#include <exception>
#include <string>

void testEmptyConfigKeepsDefaultValues(TestRunner& runner) {
    ConfigLoader loader;
    RuntimeConfig config = loader.loadFromText("{}");

    runner.check(config.leagueToRuntimeFifo == "/tmp/ares/league-to-runtime.fifo",
                 "Config vide : FIFO League par defaut");
    runner.check(config.preparationTimeoutMs == 5000,
                 "Config vide : delai de preparation par defaut");
    runner.check(config.defaultBotLimits.turnTimeoutMs == 500,
                 "Config vide : delai de tour par defaut");
    runner.check(config.logFile == "/tmp/ares/runtime.log",
                 "Config vide : fichier journal par defaut");
    runner.check(config.printLogToConsole == true,
                 "Config vide : journal affiche dans la console par defaut");
}

void testCompleteConfigIsRead(TestRunner& runner) {
    std::string text = R"({
        "fifos": {
            "leagueToRuntime": "/tmp/test/league.fifo",
            "engineToRuntime": "/tmp/test/engine-in.fifo",
            "runtimeToEngine": "/tmp/test/engine-out.fifo"
        },
        "maxMessageBytes": {"engine": 2000, "league": 1000},
        "timeouts": {"preparationMs": 1234, "launchedWithoutGameStartMs": 5678},
        "defaultBotLimits": {"startTimeoutMs": 10, "turnTimeoutMs": 20, "memoryLimitMib": 30, "maxOutputBytes": 40},
        "log": {"file": "/tmp/test/journal.log", "printToConsole": false}
    })";

    ConfigLoader loader;
    RuntimeConfig config = loader.loadFromText(text);

    runner.check(config.leagueToRuntimeFifo == "/tmp/test/league.fifo", "Config complete : FIFO League lu");
    runner.check(config.engineToRuntimeFifo == "/tmp/test/engine-in.fifo", "Config complete : FIFO Engine entrant lu");
    runner.check(config.runtimeToEngineFifo == "/tmp/test/engine-out.fifo", "Config complete : FIFO Engine sortant lu");
    runner.check(config.maxEngineMessageBytes == 2000, "Config complete : taille max Engine lue");
    runner.check(config.maxLeagueMessageBytes == 1000, "Config complete : taille max League lue");
    runner.check(config.preparationTimeoutMs == 1234, "Config complete : delai de preparation lu");
    runner.check(config.launchedWithoutGameStartTimeoutMs == 5678, "Config complete : delai sans GAME_START lu");
    runner.check(config.defaultBotLimits.startTimeoutMs == 10, "Config complete : delai de demarrage lu");
    runner.check(config.defaultBotLimits.turnTimeoutMs == 20, "Config complete : delai de tour lu");
    runner.check(config.defaultBotLimits.memoryLimitMib == 30, "Config complete : memoire lue");
    runner.check(config.defaultBotLimits.maxOutputBytes == 40, "Config complete : taille de reponse lue");
    runner.check(config.logFile == "/tmp/test/journal.log", "Config complete : fichier journal lu");
    runner.check(config.printLogToConsole == false, "Config complete : affichage console lu");
}

void testPartialConfigKeepsOtherDefaults(TestRunner& runner) {
    ConfigLoader loader;
    RuntimeConfig config = loader.loadFromText(R"({"timeouts": {"preparationMs": 800}})");

    runner.check(config.preparationTimeoutMs == 800, "Config partielle : la valeur donnee est lue");
    runner.check(config.launchedWithoutGameStartTimeoutMs == 30000,
                 "Config partielle : la valeur absente garde sa valeur par defaut");
    runner.check(config.engineToRuntimeFifo == "/tmp/ares/engine-to-runtime.fifo",
                 "Config partielle : la section absente garde ses valeurs par defaut");
}

std::string errorWhenLoadingText(const std::string& text) {
    ConfigLoader loader;
    try {
        loader.loadFromText(text);
    } catch (const std::exception& error) {
        return error.what();
    }
    return "";
}

std::string errorWhenLoadingFile(const std::string& path) {
    ConfigLoader loader;
    try {
        loader.loadFromFile(path);
    } catch (const std::exception& error) {
        return error.what();
    }
    return "";
}

void testBadJsonIsRefused(TestRunner& runner) {
    runner.check(contains(errorWhenLoadingText("{ pas du json"), "JSON invalide"),
                 "Config refusee : JSON mal forme");
    runner.check(contains(errorWhenLoadingText("[1, 2, 3]"), "la configuration doit etre un objet JSON"),
                 "Config refusee : ce n'est pas un objet JSON");
    runner.check(contains(errorWhenLoadingText(R"({"fifos": 3})"), "fifos doit etre un objet JSON"),
                 "Config refusee : une section n'est pas un objet JSON");
}

void testBadNumbersAreRefused(TestRunner& runner) {
    std::string mustBeInteger = "timeouts.preparationMs doit etre un nombre entier";

    runner.check(contains(errorWhenLoadingText(R"({"timeouts": {"preparationMs": "cinq"}})"), mustBeInteger),
                 "Config refusee : du texte a la place d'un nombre");
    runner.check(contains(errorWhenLoadingText(R"({"timeouts": {"preparationMs": 500.9}})"), mustBeInteger),
                 "Config refusee : un nombre decimal");
    runner.check(contains(errorWhenLoadingText(R"({"timeouts": {"preparationMs": true}})"), mustBeInteger),
                 "Config refusee : un booleen");
    runner.check(contains(errorWhenLoadingText(R"({"timeouts": {"preparationMs": 0}})"),
                          "timeouts.preparationMs doit etre superieur a 0"),
                 "Config refusee : delai egal a 0");
    runner.check(contains(errorWhenLoadingText(R"({"maxMessageBytes": {"engine": -5}})"),
                          "maxMessageBytes.engine doit etre superieur a 0"),
                 "Config refusee : taille negative");
    runner.check(contains(errorWhenLoadingText(R"({"timeouts": {"preparationMs": 99999999999}})"),
                          "timeouts.preparationMs est trop grand"),
                 "Config refusee : nombre trop grand");
}

void testBadPathsAreRefused(TestRunner& runner) {
    runner.check(contains(errorWhenLoadingText(R"({"fifos": {"leagueToRuntime": ""}})"),
                          "fifos.leagueToRuntime ne doit pas etre vide"),
                 "Config refusee : chemin vide");
    runner.check(contains(errorWhenLoadingText(R"({"fifos": {"leagueToRuntime": 12}})"),
                          "fifos.leagueToRuntime doit etre du texte"),
                 "Config refusee : chemin qui n'est pas du texte");
}

void testBadLogSettingsAreRefused(TestRunner& runner) {
    std::string mustBeBoolean = "log.printToConsole doit etre true ou false";

    runner.check(contains(errorWhenLoadingText(R"({"log": {"printToConsole": "oui"}})"), mustBeBoolean),
                 "Config refusee : du texte a la place de true ou false");
    runner.check(contains(errorWhenLoadingText(R"({"log": {"printToConsole": 1}})"), mustBeBoolean),
                 "Config refusee : un nombre a la place de true ou false");
    runner.check(contains(errorWhenLoadingText(R"({"log": {"file": ""}})"), "log.file ne doit pas etre vide"),
                 "Config refusee : fichier journal vide");
}

void testUnknownKeysAreRefused(TestRunner& runner) {
    runner.check(contains(errorWhenLoadingText(R"({"timeouts": {"preparationMS": 800}})"),
                          "cle inconnue : timeouts.preparationMS"),
                 "Config refusee : faute de frappe dans une cle");
    runner.check(contains(errorWhenLoadingText(R"({"timeout": {"preparationMs": 800}})"),
                          "cle inconnue : timeout"),
                 "Config refusee : faute de frappe dans une section");
}

void testConfigFile(TestRunner& runner) {
    runner.check(contains(errorWhenLoadingFile("config/fichier-qui-n-existe-pas.json"), "impossible d'ouvrir"),
                 "Fichier absent : erreur");
    runner.check(errorWhenLoadingFile("config/runtime.json") == "",
                 "Le fichier config/runtime.json du projet est valide");
}

void runConfigLoaderTests(TestRunner& runner) {
    testEmptyConfigKeepsDefaultValues(runner);
    testCompleteConfigIsRead(runner);
    testPartialConfigKeepsOtherDefaults(runner);
    testBadJsonIsRefused(runner);
    testBadNumbersAreRefused(runner);
    testBadPathsAreRefused(runner);
    testBadLogSettingsAreRefused(runner);
    testUnknownKeysAreRefused(runner);
    testConfigFile(runner);
}
