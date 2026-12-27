#pragma once
#include "physics/Simulation.h"

namespace pw {
// Silent consumer for testing the simulation-to-audio boundary before Phase 9.
class PulseMonitor {
public:
    void consume(const EventBatch& events) {
        if (events.reset) *this = {};
        for (std::size_t i = 0; i < events.count; ++i) {
            lastTick = events.pulses[i].tick;
            ++received;
        }
    }
    std::uint64_t received = 0;
    std::uint64_t lastTick = 0;
};
}
