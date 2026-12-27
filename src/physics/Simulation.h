#pragma once
#include "physics/VR38.h"
#include <chrono>
#include <cstdint>
#include <optional>

namespace pw {
enum class Command { toggle, step, reset, slow, quarter, half, normal,
                     ignition, starter, throttle, load, crank };
struct Action {
    Command type;
    double value;
    Action(Command command, double setting = 0) : type(command), value(setting) {}
    bool operator==(Command other) const { return type == other; }
};
struct Cylinder {
    double pressure = vr::ambient;
    double air{}, fuel{}, temperature = 300, heat{};
    bool burning = false;
};
struct Snapshot {
    std::uint64_t tick = 0;
    int speedPercent = 100;
    bool paused = false, ignition = false, starter = false, limiting = false, stalled = false;
    double angle = 0, rpm = 0, throttle = 0, load = 0, manifold = vr::ambient;
    double gasTorque = 0, shaftTorque = 0, friction = 0, starterTorque = 0;
    std::array<Cylinder,6> cylinders{};
};
struct Pulse {
    std::uint64_t tick;
    double seconds;
    int cylinder;
    double joules;
};
struct EventBatch {
    // 100 ms at the 8,000 rpm integration guard gives <= 41 sparks.
    std::array<Pulse,48> pulses{};
    std::size_t count = 0;
    bool reset = false;
};
class Simulation {
public:
    Simulation();
    Snapshot snapshot() const { return state; }
    EventBatch advance(std::chrono::nanoseconds elapsed, std::optional<Action> command = {});
private:
    void tick(EventBatch& events);
    void integrate(double dt, double offset, EventBatch& events);
    void prime();
    Snapshot state;
    double omega{}, idleIntegral{}, starterSeconds{};
    bool fired{};
    std::chrono::nanoseconds scaledTime{};
};
}
