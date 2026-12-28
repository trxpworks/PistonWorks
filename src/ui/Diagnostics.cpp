#include "ui/Diagnostics.h"
#include <imgui.h>
#include <cstdio>

namespace pw {
void Diagnostics::draw(const Performance& perf) {
    const auto& r = perf.latest();
    if (ImGui::IsKeyPressed(ImGuiKey_F3,false)) visible = !visible;
    if (ImGui::IsKeyPressed(ImGuiKey_F4,false)) limit = !limit;

    if (!visible) return;

    ImGui::SetNextWindowPos({34,149},ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({232,290});
    ImGui::PushStyleColor(ImGuiCol_WindowBg,IM_COL32(13,18,25,242));
    ImGui::PushStyleColor(ImGuiCol_TitleBg,IM_COL32(38,47,59,255));
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive,IM_COL32(45,55,68,255));
    ImGui::PushStyleColor(ImGuiCol_PlotLines,IM_COL32(94,223,183,255));
    ImGui::Begin("Performance",&visible,ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);
    ImGui::Text("%.1f FPS   %.2f ms",r.fps,r.mean.total);
    ImGui::SameLine();
    ImGui::TextDisabled("max %.1f",r.worst);
    ImGui::PlotLines("##ms",perf.history.data(),perf.capacity,perf.head,nullptr,0,50,{216,32});
    ImGui::Text("CPU %.1f%%    RAM %.1f MiB",r.cpuPercent,r.memory.residentMiB);
    ImGui::Separator();
    auto metric = [](const char* name,double ms) {
        ImGui::TextDisabled("%s",name);
        ImGui::SameLine(111);
        if (ms < .001) ImGui::Text("%7.2f us",ms*1000.);
        else ImGui::Text("%7.3f ms",ms);
    };
    metric("Simulation",r.mean.simulation);
    metric("Interface",r.mean.ui);
    metric("Render",r.mean.render);
    metric("Present / wait",r.mean.present);
    ImGui::Separator();
    ImGui::Text("%u draws    %u tris",r.scene.calls,r.scene.triangles);
    ImGui::TextDisabled("%u part instances",r.scene.instances);
    ImGui::Checkbox("30 FPS limit   F4",&limit);
    ImGui::End();
    ImGui::PopStyleColor(4);
}
}
