#pragma once

#include <chrono>
#include <cstdio>
#include <cstdlib>

namespace Omogiscript {

// With OMOGISCRIPT_TIMINGS set, prints "[timings] <name>=<ms>" to stderr when stop() runs or the scope ends.
class PhaseTimer {
public:
    explicit PhaseTimer(const char* name) : name_(name), start_(std::chrono::steady_clock::now()) {}
    PhaseTimer(const PhaseTimer&) = delete;
    PhaseTimer& operator=(const PhaseTimer&) = delete;
    ~PhaseTimer() { stop(); }

    void stop() {
        if (!name_) return;
        if (std::getenv("OMOGISCRIPT_TIMINGS")) {
            const std::chrono::duration<double, std::milli> ms = std::chrono::steady_clock::now() - start_;
            std::fprintf(stderr, "[timings] %s=%.1f\n", name_, ms.count());
        }
        name_ = nullptr;
    }

private:
    const char* name_;
    std::chrono::steady_clock::time_point start_;
};

}  // namespace Omogiscript
