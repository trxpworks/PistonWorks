#include "ui/Workbench.h"
#include "ui/Diagnostics.h"
#include <imgui.h>
#include <iostream>

using namespace pw;

int main() {
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = {800, 560};
    auto* font = io.Fonts->AddFontDefault();
    io.Fonts->Build();
    Simulation sim;
    View view;
    Performance perf;
    Diagnostics diagnostics;
    auto frame = [&]() {
        ImGui::NewFrame();
        auto cmd = workbench(sim.snapshot(), 0, {font, font, font, font}, view);
        diagnostics.draw(perf);
        ImGui::Render();
        sim.advance({}, cmd);
        return cmd;
    };
    auto key = [&](ImGuiKey k) {
        io.AddKeyEvent(k, true);
        auto cmd = frame();
        io.AddKeyEvent(k, false);
        frame();
        return cmd;
    };
    auto click = [&](float x, float y = 480) {
        io.AddMousePosEvent(x, y);
        frame();
        io.AddMouseButtonEvent(0, true);
        frame();
        io.AddMouseButtonEvent(0, false);
        return frame();
    };
    frame();
    bool ok = !click(180) && key(ImGuiKey_Space) == Command::toggle &&
        sim.snapshot().paused && click(180) == Command::step &&
        key(ImGuiKey_RightArrow) == Command::step && sim.snapshot().tick == 2 &&
        key(ImGuiKey_R) == Command::reset && sim.snapshot().tick == 0 &&
        click(550) == Command::quarter && click(650) == Command::half &&
        click(740) == Command::normal && click(72) == Command::toggle &&
        !sim.snapshot().paused;
    click(700,110);
    ok = ok && view.parts;
    click(600,150);
    ok = ok && !view.piston;
    click(730,382);
    ok = ok && view.detail == 2;
    io.AddMousePosEvent(200,300);
    frame();
    io.AddMouseWheelEvent(0,1);
    frame();
    ok = ok && view.camera.distance < Camera{}.distance;
    for (int button : {0,1}) {
        io.AddMouseButtonEvent(button,true);
        frame();
        io.AddMousePosEvent(245.f+button*50,330);
        frame();
        io.AddMouseButtonEvent(button,false);
        frame();
    }
    ok = ok && view.camera.yaw != Camera{}.yaw && view.camera.panX != 0;
    key(ImGuiKey_F);
    ok = ok && view.camera.yaw == Camera{}.yaw && view.camera.panX == 0;
    click(400,30);
    ok = ok && !view.show3D;
    click(280,30);
    ok = ok && view.show3D && !view.piston;
    click(580,110);
    ok = ok && !view.parts && key(ImGuiKey_I)==Command::ignition && sim.snapshot().ignition;
    click(690,275);
    ok = ok && sim.snapshot().starter;
    for (int i=0;i<15;++i) sim.advance(std::chrono::milliseconds(100));
    ok = ok && sim.snapshot().rpm>650;
    click(675,336);
    click(690,392);
    ok = ok && sim.snapshot().throttle>0 && sim.snapshot().load>0;
    key(ImGuiKey_R);
    key(ImGuiKey_Space);
    click(561,529);
    ok = ok && sim.snapshot().angle>100 && !sim.snapshot().ignition;
    key(ImGuiKey_F3);
    key(ImGuiKey_F4);
    ok = ok && diagnostics.visible && diagnostics.limit;
    key(ImGuiKey_F3);
    key(ImGuiKey_F4);
    ok = ok && !diagnostics.visible && !diagnostics.limit;
    ImGui::DestroyContext();
    if (!ok) std::cerr << "Workbench keyboard or mouse action failed\n";
    return ok ? 0 : 1;
}
