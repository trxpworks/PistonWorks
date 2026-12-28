#pragma once
#include "physics/Simulation.h"
#include "rendering/Renderer.h"
namespace pw {
// A pedal update and a discrete command can arrive together (e.g. lift and
// pause). Apply both before the next simulation tick.
struct WorkbenchInput {
    std::optional<Action> action;
    double throttle{};
    bool brake{};
    EventBatch apply(Simulation& engine) const;
};

class Workbench {
public:
    WorkbenchInput draw(const Snapshot&, std::uint64_t pulses, Fonts, View&, bool focused=true);
    void release() { target=0; waitForRelease=true; }
private:
    double target{};
    bool waitForRelease=false, loadPanel=false;
};
}
