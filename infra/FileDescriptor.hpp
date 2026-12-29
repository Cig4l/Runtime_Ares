#pragma once

class FileDescriptor {
public:
    FileDescriptor();
    explicit FileDescriptor(int descriptor);
    ~FileDescriptor();

    FileDescriptor(const FileDescriptor& other) = delete;
    FileDescriptor& operator=(const FileDescriptor& other) = delete;

    FileDescriptor(FileDescriptor&& other) noexcept;
    FileDescriptor& operator=(FileDescriptor&& other) noexcept;

    int get() const;
    bool isOpen() const;
    void close();

private:
    static const int noDescriptor = -1;

    int descriptorNumber;
};

void setNonBlocking(int descriptor);
void setCloseOnExec(int descriptor);

bool isNonBlocking(int descriptor);
bool isCloseOnExec(int descriptor);
