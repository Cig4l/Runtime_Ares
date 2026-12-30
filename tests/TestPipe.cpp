#include "tests/TestPipe.hpp"

#include <stdexcept>
#include <unistd.h>

TestPipe createTestPipe() {
    int ends[2];
    if (pipe(ends) != 0) {
        throw std::runtime_error("impossible de creer un tuyau de test");
    }

    TestPipe testPipe;
    testPipe.readEnd = ends[0];
    testPipe.writeEnd = ends[1];
    return testPipe;
}
