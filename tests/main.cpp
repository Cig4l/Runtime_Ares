#include "tests/ConfigLoaderTests.hpp"
#include "tests/EventLoopTests.hpp"
#include "tests/FileDescriptorTests.hpp"
#include "tests/JsonLibraryTests.hpp"
#include "tests/LineBufferTests.hpp"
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
        runFileDescriptorTests(runner);
        runLineBufferTests(runner);
        runEventLoopTests(runner);
    } catch (const std::exception& error) {
        runner.check(false, std::string("Erreur inattendue pendant les tests : ") + error.what());
    }

    return runner.finish();
}
