#pragma once
#include <chrono>

namespace pw {
class FramePacer {
public:
    using Clock = std::chrono::steady_clock;
    FramePacer();
    ~FramePacer();
    FramePacer(const FramePacer&) = delete;
    FramePacer& operator=(const FramePacer&) = delete;
    void wait(Clock::time_point frameStart, int hz);
    // Service sound between 30 Hz draws when the GPU leaves time to do so.
    bool audioUpdateDue(Clock::time_point frameStart);

    // Carry sub-frame wake-up error forward, but do not burst after a stall.
    static Clock::time_point deadline(Clock::time_point start, Clock::time_point previous,
                                      Clock::duration period) {
        if (previous > start || start - previous >= period / 2) previous = start;
        return previous + period;
    }
private:
    void waitUntil(Clock::time_point time);
    void* timer{};
    Clock::time_point target{};
    int rate{};
};
}
