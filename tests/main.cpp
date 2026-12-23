#include "tests/ConfigLoaderTests.hpp"
#include "tests/JsonLibraryTests.hpp"
#include "tests/LoggerTests.hpp"
#include "tests/TestRunner.hpp"

#include <exception>
#include <string>

int main() {
    TestRunner runner;

    try {
        runJsonLibraryTests(runner);
        runConfigLoaderTests(runner);
        runLoggerTests(runner);
    } catch (const std::exception& error) {
        runner.check(false, std::string("Erreur inattendue pendant les tests : ") + error.what());
    }

    return runner.finish();
}
