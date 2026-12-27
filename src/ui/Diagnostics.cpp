#include "ui/Diagnostics.h"
#include <imgui.h>
#include <cstdio>

namespace pw {
void Diagnostics::draw(const Performance& perf) {
    const auto& r = perf.latest();
    auto& io = ImGui::GetIO();
    if (ImGui::IsKeyPressed(ImGuiKey_F3,false)) visible = !visible;
    if (ImGui::IsKeyPressed(ImGuiKey_F4,false)) limit = !limit;

    ImGui::SetNextWindowPos({io.DisplaySize.x-313,13});
    ImGui::SetNextWindowSize({174,42});
    ImGui::Begin("Stats button",nullptr,ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);
    char title[64];
    if (r.frames) std::snprintf(title,sizeof(title),"%.1f FPS   /   F3###stats",r.fps);
    else std::snprintf(title,sizeof(title),"Performance   F3###stats");
    ImGui::PushStyleColor(ImGuiCol_Button,IM_COL32(33,42,52,255));
    ImGui::PushStyleColor(ImGuiCol_Text,visible ? IM_COL32(255,176,65,255) : IM_COL32(201,215,228,255));
    if (ImGui::Button(title,{158,26})) visible = !visible;
    ImGui::PopStyleColor(2);
    ImGui::End();
    if (!visible) return;

    ImGui::SetNextWindowPos({34,149},ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({232,290});
    ImGui::PushStyleColor(ImGuiCol_WindowBg,IM_COL32(13,18,25,242));
    ImGui::PushStyleColor(ImGuiCol_TitleBg,IM_COL32(38,47,59,255));
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive,IM_COL32(45,55,68,255));
    ImGui::PushStyleColor(ImGuiCol_PlotLines,IM_COL32(94,223,183,255));
    ImGui::Begin("Performance",&visible,ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);
    ImGui::Text("Frame %.2f ms",r.mean.total);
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
