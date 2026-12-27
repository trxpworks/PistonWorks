#pragma once
#include "physics/Simulation.h"
#include "rendering/Renderer.h"
namespace pw {
std::optional<Command> workbench(Snapshot state, std::uint64_t pulses, Fonts fonts, View& view);
}
