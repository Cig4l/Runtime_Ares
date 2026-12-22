#include "tests/TestRunner.hpp"

#include <iostream>

void TestRunner::check(bool condition, const std::string& description) {
    if (condition) {
        passedCount = passedCount + 1;
        std::cout << "[OK]     " << description << std::endl;
    } else {
        failedCount = failedCount + 1;
        std::cout << "[ECHEC]  " << description << std::endl;
    }
}

int TestRunner::finish() const {
    std::cout << std::endl;
    std::cout << passedCount << " test(s) reussi(s), " << failedCount << " echec(s)" << std::endl;

    if (failedCount == 0) {
        return 0;
    }
    return 1;
}
