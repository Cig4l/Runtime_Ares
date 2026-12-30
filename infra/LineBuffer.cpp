#include "infra/LineBuffer.hpp"

LineBuffer::LineBuffer(std::size_t maxBytes) {
    maxLineBytes = maxBytes;
}

std::vector<ReceivedLine> LineBuffer::addBytes(const std::string& bytes) {
    std::vector<ReceivedLine> lines;

    for (char byte : bytes) {
        if (byte == '\n') {
            if (!isSkippingLine) {
                ReceivedLine completeLine;
                completeLine.text = currentLine;
                lines.push_back(completeLine);
            }
            clear();
        } else if (!isSkippingLine) {
            if (currentLine.size() < maxLineBytes) {
                currentLine += byte;
            } else {
                ReceivedLine tooLongLine;
                tooLongLine.isTooLong = true;
                lines.push_back(tooLongLine);
                isSkippingLine = true;
            }
        }
    }

    return lines;
}

void LineBuffer::clear() {
    currentLine.clear();
    isSkippingLine = false;
}
