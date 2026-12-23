#pragma once

#include <string>

class TestRunner {
public:
    void check(bool condition, const std::string& description);
    int finish() const;

private:
    int passedCount = 0;
    int failedCount = 0;
};

bool contains(const std::string& text, const std::string& part);
