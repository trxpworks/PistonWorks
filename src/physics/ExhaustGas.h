#pragma once
#include "physics/Simulation.h"

namespace pw {
// Acoustic control volumes and bidirectional pressure waves. One step per
// audio sample, SI units throughout. Each instance owns a single engine.
class ExhaustGas {
public:
    static constexpr int rate=48000;
    struct Reading {
        float pressurePa{},flowKgPerSecond{},massKg{},volume{},lift{};
    };
    struct Outlet {
        float pressurePa{}, velocityPa{}, turbulence{};
    };
    void configure(const Build&);
    void open(const Pulse&);
    std::array<Outlet,2> step(float crankDegrees,float timeScale);
    Reading read(int cylinder) const {return runners[cylinder].state;}
    int tailSamples() const {return tailDelay;}
private:
    struct Runner {
        Reading state{};
        // Absolute cylinder pressure times volume (J), degrees since opening.
        float pv{},angle=222,arrival{},loss{},returnLoss{},energy{};
        int side{},delay{};
        std::array<float,128> forward{},backward{},jet{};
    };
    struct Pipe {
        std::array<float,512> forward{},backward{},jet{};
        float reflected{},port{},flowNoise{};
    };
    struct LiftPoint {float volume,curtain;};
    std::array<LiftPoint,223> geometry{};
    int duration=180;
    std::array<Runner,16> runners{};
    std::array<Pipe,2> tails{};
    int count{},tailDelay{};
    unsigned cursor{};
    float runnerArea{},exitArea{},impedance{},junction{},returnGain{},transmission{},endLoss{};
    float valveFlow(Runner&,float incoming,float degrees,float dt) const;
};
}
