#pragma once
#include "physics/Simulation.h"
#include <filesystem>
#include <vector>
namespace pw {
struct Dyno {
    Simulation engine{};
    std::vector<float> rpm, torque, power, fuel;
    bool running=false;
    void start(Build);
    void step();
    void save(const std::filesystem::path& path) const;
};
struct RoadTest {
    Vehicle car;
    Simulation road{};
    bool driving=false;
    void launch(const Build&);
    void update(double seconds,double pedal,double brake);
private:
    double carry=0;
};
}
