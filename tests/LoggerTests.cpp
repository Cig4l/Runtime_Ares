#include "tests/LoggerTests.hpp"

#include "adapter/outbounds/FileLogger.hpp"
#include "adapter/outbounds/MemoryLogger.hpp"
#include "ports/outbounds/Logger.hpp"

#include <chrono>
#include <cstdlib>
#include <ctime>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

std::string testLogFolder() {
    std::filesystem::path folder = std::filesystem::temp_directory_path() / "ares-runtime-tests";
    return folder.string();
}

std::string testLogFile() {
    return testLogFolder() + "/journal.log";
}

void removeTestLogFolder() {
    std::filesystem::remove_all(testLogFolder());
}

std::vector<std::string> readLines(const std::string& path) {
    std::vector<std::string> lines;
    std::ifstream file(path);
    std::string line;
    while (std::getline(file, line)) {
        lines.push_back(line);
    }
    return lines;
}

std::string errorWhenCreatingFileLogger(const std::string& path) {
    try {
        FileLogger logger(path, false);
    } catch (const std::exception& error) {
        return error.what();
    }
    return "";
}

void testLevelNames(TestRunner& runner) {
    runner.check(logLevelName(LogLevel::Info) == "INFO", "Niveau Info ecrit INFO");
    runner.check(logLevelName(LogLevel::Warning) == "WARNING", "Niveau Warning ecrit WARNING");
    runner.check(logLevelName(LogLevel::Error) == "ERROR", "Niveau Error ecrit ERROR");
}

void testShortcutsUseTheRightLevel(TestRunner& runner) {
    MemoryLogger logger;
    logger.info("message info");
    logger.warning("message warning");
    logger.error("message error");

    const std::vector<LogEntry>& entries = logger.entries();
    runner.check(entries.size() == 3, "Journal memoire : les 3 messages sont enregistres");
    if (entries.size() != 3) {
        return;
    }

    runner.check(entries[0].level == LogLevel::Info && entries[0].message == "message info",
                 "Journal memoire : info() enregistre au niveau Info");
    runner.check(entries[1].level == LogLevel::Warning && entries[1].message == "message warning",
                 "Journal memoire : warning() enregistre au niveau Warning");
    runner.check(entries[2].level == LogLevel::Error && entries[2].message == "message error",
                 "Journal memoire : error() enregistre au niveau Error");
}

void testTimestampFormat(TestRunner& runner) {
    setenv("TZ", "CET-1", 1);
    tzset();

    std::chrono::system_clock::time_point epochPlus5Ms =
        std::chrono::system_clock::time_point() + std::chrono::milliseconds(5);
    runner.check(formatTimestamp(epochPlus5Ms) == "1970-01-01T00:00:00.005Z",
                 "Horodatage : format date T heure . millisecondes Z");

    std::chrono::system_clock::time_point knownDate =
        std::chrono::system_clock::time_point() + std::chrono::seconds(1000000000) + std::chrono::milliseconds(123);
    runner.check(formatTimestamp(knownDate) == "2001-09-09T01:46:40.123Z",
                 "Horodatage : date et heure exactes en UTC, meme si la machine est sur un autre fuseau horaire");
}

void testFileLoggerWritesOneLinePerMessage(TestRunner& runner) {
    removeTestLogFolder();
    FileLogger logger(testLogFile(), false);
    logger.info("Premier message");
    logger.warning("Deuxieme message");
    logger.error("Troisieme message");

    std::vector<std::string> lines = readLines(testLogFile());
    runner.check(lines.size() == 3, "Journal fichier : une ligne par message, ecrite immediatement");
    if (lines.size() != 3) {
        return;
    }

    runner.check(contains(lines[0], "Z [INFO] Premier message"), "Journal fichier : ligne INFO");
    runner.check(contains(lines[1], "Z [WARNING] Deuxieme message"), "Journal fichier : ligne WARNING");
    runner.check(contains(lines[2], "Z [ERROR] Troisieme message"), "Journal fichier : ligne ERROR");
}

void testFileLoggerKeepsOneLinePerMessage(TestRunner& runner) {
    removeTestLogFolder();
    FileLogger logger(testLogFile(), false);
    logger.info("ligne 1\nligne 2\rfin");

    std::vector<std::string> lines = readLines(testLogFile());
    runner.check(lines.size() == 1, "Journal fichier : un message avec retours a la ligne reste sur une ligne");
    if (lines.size() != 1) {
        return;
    }

    runner.check(contains(lines[0], "ligne 1\\nligne 2\\rfin"),
                 "Journal fichier : les retours a la ligne sont ecrits \\n et \\r");
}

void testFileLoggerAddsToExistingFile(TestRunner& runner) {
    removeTestLogFolder();
    FileLogger firstLogger(testLogFile(), false);
    firstLogger.info("Avant redemarrage");
    FileLogger secondLogger(testLogFile(), false);
    secondLogger.info("Apres redemarrage");

    std::vector<std::string> lines = readLines(testLogFile());
    runner.check(lines.size() == 2, "Journal fichier : un redemarrage n'efface pas l'ancien journal");
    if (lines.size() != 2) {
        return;
    }

    runner.check(contains(lines[0], "Avant redemarrage") && contains(lines[1], "Apres redemarrage"),
                 "Journal fichier : les messages restent dans l'ordre");
}

void testFileLoggerCreatesMissingFolder(TestRunner& runner) {
    removeTestLogFolder();
    std::string path = testLogFolder() + "/sous-dossier/journal.log";
    FileLogger logger(path, false);
    logger.info("Dossier cree");

    runner.check(std::filesystem::exists(path), "Journal fichier : le dossier manquant est cree");
}

void testFileLoggerRefusesBadPaths(TestRunner& runner) {
    removeTestLogFolder();
    std::filesystem::create_directories(testLogFolder());

    runner.check(contains(errorWhenCreatingFileLogger(testLogFolder()), "impossible d'ouvrir le journal"),
                 "Journal fichier refuse : le chemin est un dossier");

    std::string ordinaryFile = testLogFolder() + "/fichier.txt";
    std::ofstream ordinaryFileStream(ordinaryFile);
    ordinaryFileStream << "pas un dossier";
    ordinaryFileStream.close();
    runner.check(contains(errorWhenCreatingFileLogger(ordinaryFile + "/journal.log"),
                          "impossible de creer le dossier du journal"),
                 "Journal fichier refuse : le dossier parent est un fichier");
}

void testFileLoggerConsoleOutput(TestRunner& runner) {
    removeTestLogFolder();

    std::stringstream captured;
    std::streambuf* originalOutput = std::cout.rdbuf(captured.rdbuf());

    FileLogger silentLogger(testLogFile(), false);
    silentLogger.info("Message silencieux");
    FileLogger visibleLogger(testLogFile(), true);
    visibleLogger.info("Message visible");

    std::cout.rdbuf(originalOutput);

    std::string consoleText = captured.str();
    runner.check(!contains(consoleText, "Message silencieux"),
                 "Journal fichier : sans console, rien n'est affiche");
    runner.check(contains(consoleText, "[INFO] Message visible"),
                 "Journal fichier : avec console, la ligne est aussi affichee");
}

void runLoggerTests(TestRunner& runner) {
    testLevelNames(runner);
    testShortcutsUseTheRightLevel(runner);
    testTimestampFormat(runner);
    testFileLoggerWritesOneLinePerMessage(runner);
    testFileLoggerKeepsOneLinePerMessage(runner);
    testFileLoggerAddsToExistingFile(runner);
    testFileLoggerCreatesMissingFolder(runner);
    testFileLoggerRefusesBadPaths(runner);
    testFileLoggerConsoleOutput(runner);
    removeTestLogFolder();
}
