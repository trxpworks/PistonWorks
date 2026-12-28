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
    Workbench controls;
    bool focused=true;
    Performance perf;
    Diagnostics diagnostics;
    auto frame = [&]() {
        ImGui::NewFrame();
        auto input = controls.draw(sim.read(), 0, {font, font, font, font}, view, focused);
        diagnostics.draw(perf);
        ImGui::Render();
        input.apply(sim);
        return input.action;
    };
    auto key = [&](ImGuiKey k) {
        io.AddKeyEvent(k, true);
        auto cmd = frame();
        io.AddKeyEvent(k, false);
        frame();
        return cmd;
    };
    auto click = [&](float x, float y = 520) {
        io.AddMousePosEvent(x, y);
        frame();
        io.AddMouseButtonEvent(0, true);
        frame();
        io.AddMouseButtonEvent(0, false);
        return frame();
    };
    frame();
    bool ok = true;
    auto check=[&](int line,bool passed){
        if(!passed){std::cerr<<"Input check failed at line "<<line<<'\n';ok=false;}
    };
    check(__LINE__,key(ImGuiKey_P) == Command::toggle &&
        sim.snapshot().paused && click(270) == Command::step &&
        key(ImGuiKey_RightArrow) == Command::step && sim.snapshot().tick == 2 &&
        key(ImGuiKey_Backspace) == Command::reset && sim.snapshot().tick == 0 &&
        click(72) == Command::toggle && !sim.snapshot().paused);
    auto speed=[&](int index){
        click(280);
        return click(270,369.f+34*index);
    };
    check(__LINE__,speed(2)==Command::quarter);
    check(__LINE__,speed(1)==Command::half);
    check(__LINE__,speed(0)==Command::normal);
    auto more=[&](int index){
        click(730,30);
        click(592,80.f+36*index);
    };
    more(1);
    check(__LINE__,view.parts);
    click(600,150);
    check(__LINE__,!view.piston);
    click(730,425);
    check(__LINE__,view.detail == 2);
    io.AddMousePosEvent(200,300);
    frame();
    io.AddMouseWheelEvent(0,1);
    frame();
    check(__LINE__,view.camera.distance < Camera{}.distance);
    for (int button : {0,1}) {
        io.AddMouseButtonEvent(button,true);
        frame();
        io.AddMousePosEvent(245.f+button*50,330);
        frame();
        io.AddMouseButtonEvent(button,false);
        frame();
    }
    check(__LINE__,view.camera.yaw != Camera{}.yaw && view.camera.panX != 0);
    key(ImGuiKey_F);
    check(__LINE__,view.camera.yaw == Camera{}.yaw && view.camera.panX == 0);
    more(0);
    check(__LINE__,!view.show3D);
    more(0);
    check(__LINE__,view.show3D && !view.piston);
    click(580,110);
    check(__LINE__,!view.parts && key(ImGuiKey_I)==Command::ignition && sim.read().ignition);
    key(ImGuiKey_I);
    click(650,205);
    check(__LINE__,sim.read().ignition && sim.read().starter);
    for (int i=0;i<15;++i) sim.advance(std::chrono::milliseconds(100));
    check(__LINE__,sim.read().rpm>650);
    auto settle=[&](double throttle){
        for(int n=0;n<18;++n)frame();
        if(std::abs(sim.read().throttle-throttle)>.00001){
            std::cerr<<"Throttle "<<sim.read().throttle<<" expected "<<throttle<<'\n';
            ok=false;
        }
    };
    auto hold=[&](ImGuiKey k,bool down){io.AddKeyEvent(k,down);frame();};
    ImGuiKey keys[]{ImGuiKey_Q,ImGuiKey_W,ImGuiKey_E,ImGuiKey_R};
    double amounts[]{.01,.1,.2,1.};
    for(int i=0;i<4;++i) {
        hold(keys[i],true);
        settle(amounts[i]);
        hold(keys[i],false);
        settle(0);
        io.AddMousePosEvent(560.f+i*57,336);
        frame();
        io.AddMouseButtonEvent(0,true);
        settle(amounts[i]);
        io.AddMouseButtonEvent(0,false);
        settle(0);
    }
    io.AddMousePosEvent(646,288);
    frame();
    io.AddMouseButtonEvent(0,true);
    settle(.5);
    io.AddMouseButtonEvent(0,false);
    settle(0);
    io.AddMousePosEvent(205,300);
    io.DeltaTime=1.f/30;
    hold(ImGuiKey_W,true);
    check(__LINE__,std::abs(sim.read().throttle-.075)<1.e-6);
    hold(ImGuiKey_Space,true);
    hold(ImGuiKey_W,false);
    settle(.1);
    io.AddMouseWheelEvent(0,1);
    settle(.112);
    io.AddMouseWheelEvent(0,100);
    settle(1);
    io.AddMouseWheelEvent(0,-100);
    settle(0);
    check(__LINE__,view.camera.distance==Camera{}.distance && !sim.read().paused);
    hold(ImGuiKey_E,true);
    hold(ImGuiKey_E,false);
    settle(.2);
    hold(ImGuiKey_Space,false);
    settle(0);
    // Exercise the live GT-R as well as checking pedal targets.
    for(int i=0;i<25;++i)sim.advance(std::chrono::milliseconds(100));
    const double idle=sim.read().rpm;
    hold(ImGuiKey_W,true);
    for(int i=0;i<24;++i){
        frame();
        sim.advance(std::chrono::milliseconds(33));
    }
    const double revs=sim.read().rpm;
    hold(ImGuiKey_W,false);
    for(int i=0;i<90;++i){
        frame();
        sim.advance(std::chrono::milliseconds(33));
    }
    std::cout<<"GT-R rpm at idle, W, release: "<<idle<<", "<<revs<<", "<<sim.read().rpm<<'\n';
    check(__LINE__,revs>idle+100 && std::abs(sim.read().rpm-idle)<100);
    hold(ImGuiKey_R,true);
    focused=false;
    frame();
    check(__LINE__,sim.read().throttle==0 && sim.read().rpm>650);
    focused=true;
    settle(0);
    hold(ImGuiKey_R,false);
    hold(ImGuiKey_W,true);
    key(ImGuiKey_P);
    check(__LINE__,sim.read().paused && sim.read().throttle==0);
    key(ImGuiKey_P);
    settle(0);
    hold(ImGuiKey_W,false);
    hold(ImGuiKey_W,true);
    key(ImGuiKey_F1);
    check(__LINE__,ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopup) && sim.read().throttle==0);
    key(ImGuiKey_Escape);
    hold(ImGuiKey_W,false);
    key(ImGuiKey_UpArrow);
    check(__LINE__,sim.read().gear==1);
    sim.advance(std::chrono::milliseconds(100));
    sim.advance(std::chrono::milliseconds(100));
    hold(ImGuiKey_R,true);
    click(717,410);
    check(__LINE__,sim.read().gear==2 && sim.read().throttle>.5);
    hold(ImGuiKey_R,false);
    sim.advance(std::chrono::milliseconds(100));
    sim.advance(std::chrono::milliseconds(100));
    key(ImGuiKey_DownArrow);
    check(__LINE__,sim.read().gear==1);
    click(590,453);
    check(__LINE__,sim.read().gear==0);
    hold(ImGuiKey_B,true);
    check(__LINE__,sim.read().braking);
    hold(ImGuiKey_B,false);
    check(__LINE__,!sim.read().braking);
    more(2);
    click(690,340);
    check(__LINE__,sim.read().load>0);
    for(int i=0;i<10;++i)sim.advance(std::chrono::milliseconds(100));
    check(__LINE__,sim.read().stalled);
    key(ImGuiKey_S);
    check(__LINE__,sim.read().starter && sim.read().load==0);
    for(int i=0;i<15;++i)sim.advance(std::chrono::milliseconds(100));
    click(690,340);
    click(645,405);
    check(__LINE__,sim.read().load==0);
    click(580,110);
    click(650,205);
    check(__LINE__,!sim.read().ignition);
    key(ImGuiKey_Backspace);
    key(ImGuiKey_S);
    check(__LINE__,sim.read().starter && sim.read().ignition);
    hold(ImGuiKey_W,true);
    click(600,30);
    check(__LINE__,view.lab && sim.read().throttle==0);
    view.lab=false;
    hold(ImGuiKey_W,false);
    key(ImGuiKey_Backspace);
    key(ImGuiKey_P);
    click(561,518);
    check(__LINE__,sim.snapshot().angle>100 && !sim.snapshot().ignition);
    key(ImGuiKey_F3);
    key(ImGuiKey_F4);
    check(__LINE__,diagnostics.visible && diagnostics.limit);
    key(ImGuiKey_F3);
    key(ImGuiKey_F4);
    check(__LINE__,!diagnostics.visible && !diagnostics.limit);
    ImGui::DestroyContext();
    if (!ok) std::cerr << "Workbench keyboard or mouse action failed\n";
    return ok ? 0 : 1;
}
