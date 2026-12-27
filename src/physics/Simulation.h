#pragma once
#include <chrono>
#include <cstdint>
#include <optional>
#include <array>

namespace pw {
enum class Command { toggle, step, reset, quarter, half, normal };
struct Snapshot {
    std::uint64_t tick = 0;
    int speedQuarters = 4;
    bool paused = false;
};
struct Pulse { std::uint64_t tick; };
struct EventBatch {
    // At most 100 ticks after a stall. Pulses are 250 ticks apart.
    std::array<Pulse, 1> pulses{};
    std::size_t count = 0;
    bool reset = false;
};
class Simulation {
public:
    Snapshot snapshot() const { return state; }
    EventBatch advance(std::chrono::nanoseconds elapsed, std::optional<Command> command = {});
private:
    void tick(EventBatch& events);
    Snapshot state;
    std::chrono::nanoseconds scaledTime{};
};
}
