#include "infra/EventLoop.hpp"

#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <string>

EventLoop::EventLoop(Logger& eventLogger) : logger(eventLogger) {
}

void EventLoop::watch(int descriptor, const Callback& onReadable) {
    watchedDescriptors[descriptor] = onReadable;
}

void EventLoop::unwatch(int descriptor) {
    watchedDescriptors.erase(descriptor);
}

int EventLoop::startTimer(int delayMs, const Callback& onExpired) {
    Timer timer;
    timer.deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(delayMs);
    timer.onExpired = onExpired;

    lastTimerId++;
    timers[lastTimerId] = timer;
    return lastTimerId;
}

void EventLoop::cancelTimer(int timerId) {
    timers.erase(timerId);
}

void EventLoop::run() {
    isRunning = true;

    while (isRunning && hasSomethingToWaitFor()) {
        std::vector<pollfd> events = waitForEvents();
        handleEvents(events);
        runExpiredTimers();
    }

    isRunning = false;
}

void EventLoop::stop() {
    isRunning = false;
}

bool EventLoop::hasSomethingToWaitFor() const {
    return !watchedDescriptors.empty() || !timers.empty();
}

int EventLoop::findNextTimer() const {
    int nextTimerId = noTimer;

    for (const auto& entry : timers) {
        int timerId = entry.first;
        const Timer& timer = entry.second;

        if (nextTimerId == noTimer || timer.deadline < timers.at(nextTimerId).deadline) {
            nextTimerId = timerId;
        }
    }

    return nextTimerId;
}

int EventLoop::computeWaitTimeMs() const {
    int nextTimerId = findNextTimer();
    if (nextTimerId == noTimer) {
        const int waitWithoutLimit = -1;
        return waitWithoutLimit;
    }

    std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    std::chrono::steady_clock::time_point deadline = timers.at(nextTimerId).deadline;
    if (deadline <= now) {
        return 0;
    }

    std::chrono::milliseconds remainingTime = std::chrono::ceil<std::chrono::milliseconds>(deadline - now);
    return static_cast<int>(remainingTime.count());
}

std::vector<pollfd> EventLoop::waitForEvents() const {
    std::vector<pollfd> events;
    for (const auto& entry : watchedDescriptors) {
        int descriptor = entry.first;

        pollfd event{};
        event.fd = descriptor;
        event.events = POLLIN;
        events.push_back(event);
    }

    int readyCount = poll(events.data(), events.size(), computeWaitTimeMs());
    bool wasInterruptedBySignal = readyCount == -1 && errno == EINTR;
    if (readyCount == -1 && !wasInterruptedBySignal) {
        throw std::runtime_error(std::string("la surveillance des descripteurs a echoue : ") + std::strerror(errno));
    }

    return events;
}

void EventLoop::handleEvents(const std::vector<pollfd>& events) {
    for (const pollfd& event : events) {
        bool nothingHappened = event.revents == 0;
        bool isStillWatched = watchedDescriptors.contains(event.fd);
        if (!isRunning || nothingHappened || !isStillWatched) {
            continue;
        }

        bool isClosed = (event.revents & POLLNVAL) != 0;
        if (isClosed) {
            logger.error("Descripteur " + std::to_string(event.fd) + " ferme alors qu'il etait encore surveille");
            unwatch(event.fd);
            continue;
        }

        Callback onReadable = watchedDescriptors.at(event.fd);
        onReadable();
    }
}

void EventLoop::runExpiredTimers() {
    std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    int nextTimerId = findNextTimer();

    while (isRunning && nextTimerId != noTimer && timers.at(nextTimerId).deadline <= now) {
        Callback onExpired = timers.at(nextTimerId).onExpired;
        timers.erase(nextTimerId);
        onExpired();

        nextTimerId = findNextTimer();
    }
}
