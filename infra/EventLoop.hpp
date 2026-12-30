#pragma once

#include "ports/outbounds/Logger.hpp"

#include <chrono>
#include <functional>
#include <map>
#include <poll.h>
#include <vector>

using Callback = std::function<void()>;

struct Timer {
    std::chrono::steady_clock::time_point deadline;
    Callback onExpired;
};

class EventLoop {
public:
    explicit EventLoop(Logger& eventLogger);

    void watch(int descriptor, const Callback& onReadable);
    void unwatch(int descriptor);

    int startTimer(int delayMs, const Callback& onExpired);
    void cancelTimer(int timerId);

    void run();
    void stop();

private:
    static const int noTimer = 0;

    bool hasSomethingToWaitFor() const;
    int findNextTimer() const;
    int computeWaitTimeMs() const;
    std::vector<pollfd> waitForEvents() const;
    void handleEvents(const std::vector<pollfd>& events);
    void runExpiredTimers();

    Logger& logger;
    std::map<int, Callback> watchedDescriptors;
    std::map<int, Timer> timers;
    int lastTimerId = noTimer;
    bool isRunning = false;
};
