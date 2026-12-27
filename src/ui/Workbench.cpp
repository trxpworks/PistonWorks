#include "ui/Workbench.h"
#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>

namespace pw {
namespace {
constexpr auto amber = IM_COL32(255,176,65,255);
constexpr auto white = IM_COL32(236,240,245,255);
constexpr auto muted = IM_COL32(150,164,180,255);
constexpr auto line = IM_COL32(52,62,74,255);
constexpr auto panel = IM_COL32(25,31,39,255);
constexpr auto ink = IM_COL32(14,18,24,255);
constexpr auto mint = IM_COL32(94,223,183,255);
constexpr float tau = 2.f * std::numbers::pi_v<float>;

void label(ImFont* font, float x, float y, ImU32 color, const char* text, float anchor = 0) {
    const auto size = font->CalcTextSizeA(font->FontSize, 10000, 0, text);
    ImGui::GetWindowDrawList()->AddText(font, font->FontSize,
        {x - anchor * size.x, y - size.y * .5f}, color, text);
}

void dial(float x, float y, float radius, float phase, Fonts f) {
    auto* d = ImGui::GetWindowDrawList();
    auto point = [=](float fraction, float r) -> ImVec2 {
        return {x + r * std::sin(fraction*tau), y - r * std::cos(fraction*tau)};
    };
    d->AddCircleFilled({x,y}, radius, ink, 120);
    d->AddCircle({x,y}, radius, line, 120, 5);
    if (phase > 0) {
        d->PathArcTo({x,y}, radius, -.25f*tau, (phase-.25f)*tau, 100);
        d->PathStroke(amber, 0, 5);
    }
    for (int i = 0; i < 120; ++i) {
        const float angle = i / 120.f;
        const bool major = i % 10 == 0;
        d->AddLine(point(angle, radius - 10), point(angle, radius - (major ? 24 : 16)),
                   angle <= phase ? amber : (major ? muted : line), major ? 2.f : 1.f);
        if (i % 30 == 0 && (i % 60 == 0 || radius >= 152)) {
            const auto p = point(angle, radius - 38);
            label(f.small, p.x, p.y, muted, i == 0 ? "0" : i == 30 ? "90" :
                  i == 60 ? "180" : "270", .5f);
        }
    }
    d->AddCircleFilled(point(phase, radius), 7, amber);
    d->AddCircleFilled(point(phase, radius), 3, ink);
    char value[32];
    std::snprintf(value, sizeof(value), "%.1f°", phase * 360);
    label(f.digits, x, y-6, white, value, .5f);
    label(f.small, x, y+26, amber, "PHASE", .5f);
}

void trace(float x, float y, float w, float h, float phase, Fonts f) {
    auto* d = ImGui::GetWindowDrawList();
    d->AddRectFilled({x,y}, {x+w,y+h}, ink, 4);
    for (int i = 0; i <= 8; ++i) {
        float a = x + i*w/8;
        d->AddLine({a,y}, {a,y+h}, line);
    }
    for (int i = 0; i <= 4; ++i) {
        float b = y + i*h/4;
        d->AddLine({x,b}, {x+w,b}, i == 2 ? muted : line);
    }
    ImVec2 endpoint{};
    for (int i = 0; i <= 192; ++i) {
        const float t = i/192.f;
        const float a = x + w*t;
        const float b = y + h*(.5f - .39f*std::sin((phase+2*t)*tau));
        endpoint = {a,b};
        d->PathLineTo(endpoint);
    }
    d->PathStroke(mint, 0, 2.5f);
    d->AddCircleFilled(endpoint, 5, mint);
    label(f.small, x, y+h+18, muted, "-2 s");
    label(f.small, x+w/2, y+h+18, muted, "-1 s", .5f);
    label(f.small, x+w, y+h+18, muted, "0 s", 1);
}
}

std::optional<Command> workbench(Snapshot state, std::uint64_t pulses, Fonts f) {
    const auto [w,h] = ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos({0,0});
    ImGui::SetNextWindowSize({w,h});
    ImGui::Begin("Workbench", nullptr, ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings);
    auto* d = ImGui::GetWindowDrawList();
    d->AddRectFilled({0,0}, {w,h}, ink);
    for (int i = 0; i < 3; ++i) {
        float x = 27.f + 10*i;
        d->AddLine({x,44}, {x+8,22}, amber, 6);
    }
    label(f.title, 72, 32, white, "PistonWorks");
    label(f.small, 252, 34, muted, "TIMING WORKBENCH");
    const auto status = state.paused ? amber : mint;
    d->AddCircleFilled({w-112,33}, 4, status);
    label(f.small, w-98, 33, status, state.paused ? "PAUSED" : "RUNNING");
    d->AddLine({0,66}, {w,66}, line);

    const float split = w*.46f;
    const float bottom = h-120;
    d->AddRectFilled({24,90}, {split-8,bottom}, panel, 10);
    d->AddRectFilled({split+8,90}, {w-24,bottom}, panel, 10);
    const float phase = static_cast<float>(state.tick % 1000) / 1000;
    label(f.body, 46, 118, white, "Cycle position");
    label(f.small, split-30, 118, muted, "1 Hz", 1);
    dial((split+16)/2, (bottom+142)/2,
         std::min((split-92)/2, (bottom-188)/2), phase, f);
    float x = split+32;
    label(f.body, x, 118, white, "Reference signal");
    label(f.small, w-48, 118, mint, "SINE", 1);
    trace(x, 152, w-48-x, bottom-290, phase, f);
    d->AddLine({x,bottom-94}, {w-48,bottom-94}, line);
    const char* names[] = {"SIM TIME", "TICKS", "PULSES"};
    char values[3][40];
    std::snprintf(values[0], 40, "%.3f s", static_cast<double>(state.tick)/1000);
    std::snprintf(values[1], 40, "%llu", static_cast<unsigned long long>(state.tick));
    std::snprintf(values[2], 40, "%llu", static_cast<unsigned long long>(pulses));
    for (int i = 0; i < 3; ++i) {
        const float a = x + (w-48-x) * (i == 0 ? 0.f : i == 1 ? .39f : .74f);
        label(f.small, a, bottom-67, muted, names[i]);
        label(f.body, a, bottom-35, white, values[i]);
    }

    std::optional<Command> command;
    if (ImGui::IsKeyPressed(ImGuiKey_Space, false)) command = Command::toggle;
    if (ImGui::IsKeyPressed(ImGuiKey_RightArrow) && state.paused) command = Command::step;
    if (ImGui::IsKeyPressed(ImGuiKey_R, false)) command = Command::reset;

    auto button = [&](float left, float width, const char* text, Command action,
                      bool active = false, bool enabled = true) {
        ImGui::SetCursorScreenPos({left,bottom+20});
        ImGui::BeginDisabled(!enabled);
        ImGui::PushStyleColor(ImGuiCol_Button, active ? amber : line);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, active ? IM_COL32(255,197,96,255) : IM_COL32(72,85,99,255));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, muted);
        ImGui::PushStyleColor(ImGuiCol_Text, active ? ink : white);
        if (ImGui::Button(text, {width,42})) command = action;
        ImGui::PopStyleColor(4);
        ImGui::EndDisabled();
    };
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6.f);
    button(24, 110, state.paused ? "Resume" : "Pause", Command::toggle, true);
    button(144, 110, "Step 1 ms", Command::step, false, state.paused);
    button(264, 90, "Reset", Command::reset);
    label(f.small, w-334, bottom+41, muted, "RATE");
    button(w-274, 78, "0.25x", Command::quarter, state.speedQuarters == 1);
    button(w-188, 78, "0.5x", Command::half, state.speedQuarters == 2);
    button(w-102, 78, "1x", Command::normal, state.speedQuarters == 4);
    ImGui::PopStyleVar();
    label(f.small, 24, h-27, muted, "SPACE  Run / pause     RIGHT  Step     R  Reset     ESC  Exit");
    label(f.small, w-24, h-27, muted, w < 900 ? "Audio off" : "1 ms step   /   Audio off", 1);
    ImGui::End();
    return command;
}
}
