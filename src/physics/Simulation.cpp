#include "physics/Simulation.h"
#include <cassert>

namespace pw {
using namespace std::chrono_literals;
namespace {
constexpr double rpmScale = 30./vr::pi, inertia = .245;
constexpr double gasR = 287., intakeK = 313., gammaGas = 1.33;
constexpr double spark = 706., burnDegrees = 54.;
constexpr double afr = 14.7, heatingValue = 43e6, heatFraction = .64;
constexpr double startSeconds = 2.5;

double burned(double degreesAfterSpark) {
    const double x = std::clamp(degreesAfterSpark/burnDegrees,0.,1.);
    return x*x*(3-2*x);
}
void fill(Cylinder& c, double volume, double pressure, double temperature) {
    c = {};
    c.pressure = pressure;
    c.air = pressure*volume/(gasR*temperature);
    c.temperature = temperature;
}
}

Simulation::Simulation() { prime(); }

void Simulation::prime() {
    for (int i=0;i<6;++i)
        fill(state.cylinders[i],vr::motion(vr::phase(state.angle,i)).volume,vr::ambient,intakeK);
}

void Simulation::integrate(double dt, double offset, EventBatch& events) {
    auto& s = state;
    const double delta = omega*dt/vr::rad;
    double torque = 0;
    for (int i=0;i<6;++i) {
        auto& c = s.cylinders[i];
        const double a = vr::phase(s.angle,i);
        const double b = a+delta;
        const auto from = vr::motion(a);
        const auto to = vr::motion(b);
        const double initial = c.pressure;

        // Open strokes connect to lumped reservoirs. Split at BDC so the
        // trapped charge always starts compression at the same volume.
        if (a<540 && b>=540) fill(c,vr::swept+vr::clearance,s.manifold,intakeK);
        if (b>=180 && b<360) {
            fill(c,to.volume,vr::ambient+1500.+s.rpm*1.1,760.);
        } else if (b>=360 && b<540) {
            fill(c,to.volume,s.manifold,intakeK);
        } else {
            if (a<spark && b>=spark && s.ignition && s.rpm>=90 && !s.limiting) {
                c.fuel = c.air/afr;
                // Residual gas dilution reduces combustion efficiency at low charge.
                const double charge = c.air*gasR*intakeK/((vr::swept+vr::clearance)*vr::ambient);
                c.heat = heatingValue*c.fuel*heatFraction*std::clamp(.32+1.25*charge,.4,1.);
                c.burning = true;
                fired = true;
                const double time = static_cast<double>(s.tick)*.001 + offset + dt*(spark-a)/delta;
                assert(events.count < events.pulses.size());
                events.pulses[events.count++] = {s.tick+1,time,i+1,c.heat};
            }
            const double v0 = (a<540 && b>=540) ? vr::swept+vr::clearance : from.volume;
            // Closed-system compression / expansion plus finite heat release.
            c.pressure *= std::pow(v0/to.volume,gammaGas);
            if (c.burning) {
                const double since = a < 180 ? a+720-spark : a-spark;
                const double dq = c.heat*(burned(since+delta)-burned(since));
                c.pressure += (gammaGas-1)*dq/to.volume;
                if (since+delta >= burnDegrees) c.burning = false;
            }
            c.temperature = c.pressure*to.volume/(c.air*gasR);
        }
        // Virtual work: gauge pressure times volume change per radian.
        const double slope = delta>1e-6 ? (to.volume-from.volume)/(delta*vr::rad) : from.dVdTheta;
        torque += (.5*(initial+c.pressure)-vr::ambient)*slope;
    }
    s.angle = vr::wrap(s.angle+delta);
    s.gasTorque = torque;
    s.friction = 14. + .035*omega + .000067*omega*omega;
    s.starterTorque = s.starter ? std::max(0.,185.*(1.-s.rpm/410.)) : 0.;
    const double shaft = torque-s.friction;
    s.shaftTorque += (shaft-s.shaftTorque)*dt/.075; // instrument smoothing only
    omega = std::clamp(omega+(shaft+s.starterTorque-s.load)*dt/inertia,0.,8000./rpmScale);
    s.rpm = omega*rpmScale;
    if (s.rpm >= vr::redline) s.limiting = true;
    if (s.rpm < 6750 || !s.ignition) s.limiting = false;
}

void Simulation::tick(EventBatch& events) {
    auto& s = state;
    if (s.starter && (s.rpm > 480 || (starterSeconds += .001) >= startSeconds))
        s.starter = false;

    if (omega>0 || s.starter) {
        const double error = 820.-s.rpm;
        if (s.throttle<.01 && s.rpm>480 && s.rpm<1150 && s.ignition)
            idleIntegral = std::clamp(idleIntegral+.00000023*error,-.10,.08);
        else idleIntegral *= .998;
        const double idle = std::clamp(.205 + .00032*error + idleIntegral,.082,.39);
        const double demand = idle+(1-idle)*s.throttle;
        const double filling = 1.-.105*std::pow(s.rpm/7000.,2.);
        s.manifold += (vr::ambient*demand*filling-s.manifold)*.019;

        // At most about three crank degrees per pressure update.
        const int n = std::max(1,static_cast<int>(std::ceil(s.rpm*.006/3.)));
        for (int j=0;j<n;++j) {
            integrate(.001/n,.001*j/n,events);
            if (omega==0 && !s.starter) break;
        }
    }
    if (omega==0 && !s.starter) {
        if (s.ignition && (fired || starterSeconds>0)) s.stalled = true;
        s.gasTorque = s.friction = s.starterTorque = s.shaftTorque = 0;
        if (s.manifold!=vr::ambient) {
            prime();
            s.manifold = vr::ambient;
        }
    }
    ++s.tick;
}

EventBatch Simulation::advance(std::chrono::nanoseconds elapsed, std::optional<Action> command) {
    EventBatch events;
    if (!state.paused) {
        scaledTime += std::clamp(elapsed,0ns,100'000'000ns)*state.speedPercent;
        while (scaledTime>=100ms) {
            scaledTime -= 100ms;
            tick(events);
        }
    }
    if (!command || !std::isfinite(command->value)) return events;
    const double value = command->value;
    switch (command->type) {
    case Command::toggle: state.paused = !state.paused; break;
    case Command::step: if (state.paused) tick(events); break;
    case Command::reset: {
        const int speed = state.speedPercent;
        const bool paused = state.paused;
        *this = Simulation{};
        state.speedPercent = speed;
        state.paused = paused;
        events = {};
        events.reset = true;
        break;
    }
    case Command::slow: state.speedPercent = 1; break;
    case Command::quarter: state.speedPercent = 25; break;
    case Command::half: state.speedPercent = 50; break;
    case Command::normal: state.speedPercent = 100; break;
    case Command::ignition:
        state.ignition = !state.ignition;
        state.stalled = false;
        if (!state.ignition) {
            state.starter = state.limiting = fired = false;
            starterSeconds = 0;
        }
        break;
    case Command::starter:
        if (state.rpm<480 && !state.paused) {
            state.starter = !state.starter;
            starterSeconds = 0;
            state.stalled = false;
        }
        break;
    case Command::throttle: state.throttle = std::clamp(value,0.,1.); break;
    case Command::load: state.load = std::clamp(value,0.,500.); break;
    case Command::crank:
        if (state.paused && !state.starter && !state.rpm) {
            state.angle = vr::wrap(value);
            prime();
        }
        break;
    }
    return events;
}
}
