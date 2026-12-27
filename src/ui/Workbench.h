#pragma once
#include "physics/Simulation.h"
#include "rendering/Renderer.h"
namespace pw {
std::optional<Action> workbench(const Snapshot& state, std::uint64_t pulses, Fonts fonts, View& view);
}
