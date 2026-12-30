#pragma once

#include <cstddef>
#include <string>
#include <vector>

struct ReceivedLine {
    std::string text;
    bool isTooLong = false;
};

class LineBuffer {
public:
    explicit LineBuffer(std::size_t maxBytes);

    std::vector<ReceivedLine> addBytes(const std::string& bytes);
    void clear();

private:
    std::size_t maxLineBytes;
    std::string currentLine;
    bool isSkippingLine = false;
};
