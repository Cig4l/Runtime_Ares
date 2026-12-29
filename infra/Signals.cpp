#include "infra/Signals.hpp"

#include <csignal>

void ignoreBrokenPipeSignal() {
    std::signal(SIGPIPE, SIG_IGN);
}
