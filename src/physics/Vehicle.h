#pragma once
#include <array>

namespace pw {
class Simulation;
struct Snapshot;
struct Vehicle {
    double mass=1570,radius=.335,grip=1.05,drag=.32,area=2.1,rolling=.013;
    double finalDrive=3.54,efficiency=.89,shiftTime=.14,clutch=1;
    std::array<double,6> ratios{3.8,2.3,1.65,1.3,1.02,.8};
    bool automatic=true;
    int gear=1;
    double velocity{},distance{},time{},wheelTorque{},slip{},acceleration{},shift{};
    double axleDrive{},wheelSpeed{}; // rad/s at the driven axle
    double mph60{},km100{},km200{},quarter{},trap{},peak{};
    void reset();
    void change(int to);
    // Both the timed road test and live workbench use the same 1 ms clutch
    // and tire model. The caller integrates the engine between these stages.
    double couple(const Snapshot&,bool assist);
    void roll(double brake);
    void step(Simulation& engine,double pedal,double brake);
};
}
