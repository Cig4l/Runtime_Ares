#include "infra/FileDescriptor.hpp"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <stdexcept>
#include <string>
#include <unistd.h>

FileDescriptor::FileDescriptor() {
    descriptorNumber = noDescriptor;
}

FileDescriptor::FileDescriptor(int descriptor) {
    descriptorNumber = descriptor;
}

FileDescriptor::~FileDescriptor() {
    close();
}

FileDescriptor::FileDescriptor(FileDescriptor&& other) noexcept {
    descriptorNumber = other.descriptorNumber;
    other.descriptorNumber = noDescriptor;
}

FileDescriptor& FileDescriptor::operator=(FileDescriptor&& other) noexcept {
    if (this != &other) {
        close();
        descriptorNumber = other.descriptorNumber;
        other.descriptorNumber = noDescriptor;
    }
    return *this;
}

int FileDescriptor::get() const {
    return descriptorNumber;
}

bool FileDescriptor::isOpen() const {
    return descriptorNumber >= 0;
}

void FileDescriptor::close() {
    if (isOpen()) {
        ::close(descriptorNumber);
        descriptorNumber = noDescriptor;
    }
}

void throwDescriptorError(const std::string& action, int descriptor) {
    throw std::runtime_error("impossible de " + action + " du descripteur " + std::to_string(descriptor) +
                             " : " + std::strerror(errno));
}

void setNonBlocking(int descriptor) {
    int flags = fcntl(descriptor, F_GETFL);
    if (flags == -1) {
        throwDescriptorError("lire les options", descriptor);
    }

    if (fcntl(descriptor, F_SETFL, flags | O_NONBLOCK) == -1) {
        throwDescriptorError("modifier les options", descriptor);
    }
}

void setCloseOnExec(int descriptor) {
    int flags = fcntl(descriptor, F_GETFD);
    if (flags == -1) {
        throwDescriptorError("lire les options", descriptor);
    }

    if (fcntl(descriptor, F_SETFD, flags | FD_CLOEXEC) == -1) {
        throwDescriptorError("modifier les options", descriptor);
    }
}

bool isNonBlocking(int descriptor) {
    int flags = fcntl(descriptor, F_GETFL);
    if (flags == -1) {
        return false;
    }
    return (flags & O_NONBLOCK) != 0;
}

bool isCloseOnExec(int descriptor) {
    int flags = fcntl(descriptor, F_GETFD);
    if (flags == -1) {
        return false;
    }
    return (flags & FD_CLOEXEC) != 0;
}
