#include "ui/Workbench.h"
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
    auto frame = [&]() {
        ImGui::NewFrame();
        auto cmd = workbench(sim.snapshot(), 0, {font, font, font, font});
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
    auto click = [&](float x) {
        io.AddMousePosEvent(x, 480);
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
    ImGui::DestroyContext();
    if (!ok) std::cerr << "Workbench keyboard or mouse action failed\n";
    return ok ? 0 : 1;
}
