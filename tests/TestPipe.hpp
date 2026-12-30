#pragma once

struct TestPipe {
    int readEnd = -1;
    int writeEnd = -1;
};

TestPipe createTestPipe();
