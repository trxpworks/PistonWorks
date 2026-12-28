#pragma once
#include "physics/Build.h"
#include "physics/Vehicle.h"
#include <chrono>
#include <cstdint>
#include <optional>

namespace pw {
enum class Command { toggle, step, reset, slow, quarter, half, normal,
                     ignition, starter, throttle, load, crank, upshift, downshift, neutral, brake };
struct Action {
    Command type;
    double value;
    Action(Command command, double setting = 0) : type(command), value(setting) {}
    bool operator==(Command other) const { return type == other; }
};
struct Cylinder {
    double spark=706;
    double pressure = vr::ambient;
    double air{}, fuel{}, temperature = 300, heat{};
    bool burning = false;
};
struct Snapshot {
    std::uint64_t tick = 0;
    int speedPercent = 100;
    bool paused = false, ignition = false, starter = false, limiting = false, stalled = false;
    double angle = 0, rpm = 0, throttle = 0, load = 0, manifold = vr::ambient;
    int gear = 0; // 0 = neutral, 1..6 = forward
    double kmh = 0;
    bool shifting = false, braking = false;
    int blockedGear = 0;
    double gasTorque = 0, shaftTorque = 0, friction = 0, starterTorque = 0;
    Build build{};
    double boost{},turbine{},coolant=25,oil=25,block=25,exhaust=25,charge=25,turboTemp=25;
    double hp{},fuelRate{},stress{},wear{},knock{},oilPressure{};
    int failure{};
    std::array<Cylinder,16> cylinders{};
};
struct Pulse {
    std::uint64_t tick;
    double seconds;
    int cylinder;
    double joules;
    float rpm{}, burnJ{};
    float gasKg{},pressurePa{};
    float afterburnJ{};
};
struct MotionSample {
    float degrees{},rpm{},throttle{},boost{},turbine{};
    bool starter{};
    float kmh{};
};
struct EventBatch {
    // One integration trace per millisecond, including ticks with no spark.
    std::array<MotionSample,100> motion{};
    std::size_t motionCount=0;
    // 100 ms at the 10,500 rpm integration guard gives <= 141 sparks.
    std::array<Pulse,160> pulses{};
    std::size_t count = 0;
    // Thermodynamic state at valve opening, including unfired pumping cycles.
    std::array<Pulse,160> exhaust{};
    std::size_t exhaustCount = 0;
    // Approximate kinetic energy of the incoming column at valve closure.
    std::array<Pulse,160> intake{};
    std::size_t intakeCount = 0;
    bool reset = false;
};
class Simulation {
public:
    explicit Simulation(Build build = {});
    const Snapshot& read() const { return state; }
    void setBrake(double torque) { if(std::isfinite(torque))state.load=std::clamp(torque,-3000.,3000.); }
    void holdSpeed(double rpm) { if(std::isfinite(rpm))heldRpm=rpm; }
    double workJ() const { return work; }
    double fuelKg() const { return consumed; }
    Snapshot snapshot() const { return state; }
    EventBatch advance(std::chrono::nanoseconds elapsed, std::optional<Action> command = {});
private:
    void tick(EventBatch& events);
    void integrate(double dt, double offset, EventBatch& events);
    void prime();
    Snapshot state;
    Vehicle live;
    void selectGear(int gear);
    double omega{}, idleIntegral{}, starterSeconds{};
    double cranked{};
    unsigned liftTicks{};
    bool fuelCut{};
    std::uint32_t burnSeed=4179;
    bool fired{};
    double heldRpm{},injected{},release{},heatRate{},ignitionAngle=706;
    double work{},consumed{},filling=1,flowRatio=1;
    std::array<double,16> offsets{};
    std::array<double,16> residual{},lastBurn{};
    double filmJ{},lastPedal{},liftFuelJ{},vaporJ{};
    void systems();
    std::chrono::nanoseconds scaledTime{};
};
}
