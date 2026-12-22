#include "tests/JsonLibraryTests.hpp"

#include <nlohmann/json.hpp>

#include <string>

void runJsonLibraryTests(TestRunner& runner) {
    nlohmann::json message = nlohmann::json::parse(R"({"type": "GAME_END", "matchId": "ch01-m007"})");

    runner.check(message["type"] == "GAME_END", "La bibliotheque JSON lit un message");

    std::string line = message.dump();
    bool hasNoNewLine = line.find('\n') == std::string::npos;
    runner.check(hasNoNewLine, "Un message JSON s'ecrit sur une seule ligne");
}
