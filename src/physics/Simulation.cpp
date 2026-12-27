#include "physics/Simulation.h"
#include <algorithm>

namespace pw {
using namespace std::chrono_literals;

void Simulation::tick(EventBatch& events) {
    ++state.tick;
    if (state.tick % 250 == 0) events.pulses[events.count++] = {state.tick};
}

EventBatch Simulation::advance(std::chrono::nanoseconds elapsed, std::optional<Command> command) {
    EventBatch events;
    // Account for the elapsed frame at the old rate before applying fresh input.
    if (!state.paused) {
        scaledTime += std::clamp(elapsed, 0ns, 100'000'000ns) * state.speedQuarters;
        while (scaledTime >= 4ms) {
            scaledTime -= 4ms;
            tick(events);
        }
    }
    if (command) {
        switch (*command) {
        case Command::toggle: state.paused = !state.paused; break;
        case Command::step:
            if (state.paused) tick(events);
            break;
        case Command::reset:
            state.tick = 0;
            scaledTime = 0ns;
            events = {};
            events.reset = true;
            break;
        case Command::quarter: state.speedQuarters = 1; break;
        case Command::half: state.speedQuarters = 2; break;
        case Command::normal: state.speedQuarters = 4; break;
        }
    }
    return events;
}
}
