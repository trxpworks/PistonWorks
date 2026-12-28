#pragma once
#include "physics/Build.h"
#include <algorithm>
#include <cmath>

namespace pw {
struct Camera {
    float yaw = .82f;
    float pitch = .39f;
    float distance = 18.2f;
    float panX = 0, panY = 0;

    void orbit(float dx, float dy) {
        yaw -= dx * .009f;
        pitch = std::clamp(pitch + dy * .009f, -1.5f, 1.5f);
    }
    void pan(float dx, float dy, float height) {
        const float scale = distance * .5358984f / std::max(height, 1.f);
        panX -= dx * scale;
        panY += dy * scale;
    }
    void zoom(float wheel) {
        distance = std::clamp(distance * std::exp(-.12f * wheel), 4.f, 38.f);
    }
};

struct View {
    Build build{};
    float rotorAngle{};
    bool lab=false;
    int tool=0;
    bool waveform=false;
    std::array<float,160> samples{};
    float rock{};
    Camera camera;
    bool show3D = true;
    bool piston = true, rod = true, crank = true;
    bool valves = true, timing = true, plumbing = false, parts = false;
    float sleeve = .13f;
    int detail = 1;
    float x = 0, y = 0, width = 0, height = 0;
    double crankDegrees = 0;
    int firingMask = 0;
};
}
