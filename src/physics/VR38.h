#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace pw::vr {
constexpr double pi = std::numbers::pi;
constexpr double rad = pi/180.;
constexpr double bore = .0955, stroke = .0884, rod = .1651, radius = stroke/2;
constexpr double area = pi*bore*bore/4, swept = area*stroke, compression = 9;
constexpr double clearance = swept/(compression-1);
constexpr double redline = 7000, ambient = 101325;
constexpr std::array<int,6> order{1,2,3,4,5,6};
constexpr auto firingTdc = [] {
    std::array<double,order.size()> angles{};
    for (int i=0;i<6;++i) angles[order[i]-1]=120.*i;
    return angles;
}();
constexpr double bank(int cylinder) { return cylinder%2 ? -30. : 30.; } // zero-based
constexpr double station(int cylinder) {
    return (1-cylinder/2)*.108 + (cylinder%2 ? -.016 : .016);
}

inline double wrap(double degrees) {
    degrees = std::fmod(degrees,720.);
    return degrees < 0 ? degrees+720 : degrees;
}
// Local angle zero is firing TDC. Rotation is clockwise seen from the nose.
inline double phase(double crank, int cylinder) {
    return wrap(crank - firingTdc[cylinder]);
}
struct Motion {
    double pinX, pinY, wrist, displacement, volume, dVdTheta;
};
inline Motion motion(double degrees) {
    const double x = radius*std::sin(degrees*rad);
    const double y = radius*std::cos(degrees*rad);
    const double height = std::sqrt(rod*rod - x*x);
    const double travel = rod+radius-(height+y);
    return {x,y,height+y,travel,clearance+area*travel,area*x*(1+y/height)};
}
enum class Stroke { power, exhaust, intake, compression };
inline Stroke strokeAt(double a) {
    return a<180 ? Stroke::power : a<360 ? Stroke::exhaust :
           a<540 ? Stroke::intake : Stroke::compression;
}
constexpr double liftMax = .009;
inline double lift(double angle, bool intake) {
    const double t = (angle - (intake ? 360. : 180.))/180.;
    if (t <= 0 || t >= 1) return 0;
    return .5*liftMax*(1-std::cos(2*pi*t));
}
}
