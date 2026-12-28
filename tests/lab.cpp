#include "core/Window.h"
#include "ui/Lab.h"
#include "ui/Workbench.h"
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <filesystem>
#include <iostream>

#define REQUIRE(x) do {if(!(x))throw std::runtime_error("Lab check failed: " #x);}while(false)
namespace fs=std::filesystem;

namespace pw {
struct LabTest {
    static void run(int w,int h,bool save) {
        Window window({w,h},false);
        // A decorated window can lose client height on a 1280 x 1024 desktop.
        glfwSetWindowAttrib(window.handle(),GLFW_DECORATED,GLFW_FALSE);
        glfwSetWindowSize(window.handle(),w,h);
        glfwPollEvents();
        int fw=0,fh=0;
        glfwGetFramebufferSize(window.handle(),&fw,&fh);
        std::cout<<"Lab framebuffer "<<fw<<" x "<<fh<<'\n';
        REQUIRE(fw==w && fh==h);
        Renderer renderer(window.handle());
        auto& io=ImGui::GetIO();
        io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard;
        Simulation sim;
        View view;
        Workbench controls;
        view.lab=true;
        view.tool=1;
        view.show3D=false;
        Lab lab;
        const float pad=w<950?16.f:26.f;
        auto frame=[&](const char* name=nullptr){
            glfwPollEvents();
            renderer.begin();
            io.DeltaTime=1.f/30;
            if(view.lab)lab.draw(sim,nullptr,view);
            else controls.draw(sim.read(),0,renderer.fonts,view).apply(sim);
            renderer.draw(w,h,view);
            if(name && save){
                capture(w,h);
                fs::rename("workbench.bmp",std::to_string(w)+"-"+name+".bmp");
            }
            REQUIRE(glGetError()==GL_NO_ERROR);
            glfwSwapBuffers(window.handle());
        };
        auto click=[&](float x,float y){
            io.AddMousePosEvent(x,y);
            frame();
            io.AddMouseButtonEvent(0,true);
            frame();
            io.AddMouseButtonEvent(0,false);
            frame();
        };
        auto tab=[&](int i){
            click(w-pad-50,30);
            REQUIRE(!view.lab);
            click(w-72.f,30);
            frame();
            click(w-144.f,193.f+36*i);
            frame();
            REQUIRE(view.lab);
            REQUIRE(lab.tab==i);
        };
        frame();
        frame("build");
        click(w*.38f,185);
        REQUIRE(lab.draft.model==1 && sim.read().build.model==0);
        click(w*.87f,h>900?300.f:280.f);
        REQUIRE(lab.draft.lift==12 && lab.draft.cam==8);
        frame("draft");
        click(w-pad-116,126);
        REQUIRE(lab.advanced);
        io.AddMousePosEvent(w*.5f,230);
        frame();
        io.AddMouseWheelEvent(0,-20);
        frame();
        frame("advanced");
        tab(1);
        click(80,126);
        REQUIRE(lab.dyno.running);
        for(int n=0;n<40 && lab.dyno.running;++n)frame();
        REQUIRE(lab.complete && !lab.dyno.rpm.empty());
        frame("dyno");
        click(80,126);
        frame();
        click(80,126);
        REQUIRE(!lab.complete && !lab.dyno.running && !lab.previous.rpm.empty());
        frame("partial");
        tab(2);
        frame("pending");
        click(80,126);
        REQUIRE(lab.test.driving);
        for(int i=0;i<60;++i)lab.test.update(.1,1,0);
        REQUIRE(lab.test.car.km100>0 && lab.test.car.quarter==0);
        frame("vehicle");
        tab(3);
        frame("garage");
        click(55,h>900?207.f:187.f);
        io.AddInputCharacter('R');
        frame();
        REQUIRE(io.WantTextInput && std::string(lab.filename).find('R')!=std::string::npos);
        tab(4);
        frame("health");
        tab(5);
        frame("audio");
        tab(0);
        REQUIRE(lab.draft.model==1 && lab.advanced && lab.draft.lift==12 && sim.read().build.model==0);
        click(w-pad-80,h-30.f);
        REQUIRE(!view.lab && sim.read().build.model==1 && sim.read().build.lift==12 && !lab.test.driving);
        view.show3D=true;
        frame("engine");
        click(w-154.f,h>900?308.f:205.f);
        REQUIRE(sim.read().ignition && sim.read().starter);
        for(int i=0;i<15;++i)sim.advance(std::chrono::milliseconds(100));
        frame("idle");
        io.AddKeyEvent(ImGuiKey_W,true);
        for(int i=0;i<6;++i)frame();
        frame("rev");
        REQUIRE(sim.read().throttle==.1);
        io.AddKeyEvent(ImGuiKey_W,false);
        for(int i=0;i<6;++i)frame();
        REQUIRE(sim.read().throttle==0);
        const float shiftY=h>900?609.f:410.f;
        io.AddKeyEvent(ImGuiKey_UpArrow,true);
        frame();
        REQUIRE(sim.read().gear==1);
        io.AddKeyEvent(ImGuiKey_UpArrow,false);
        for(int i=0;i<2;++i)sim.advance(std::chrono::milliseconds(100));
        frame();
        click(w-51.f,shiftY);
        REQUIRE(sim.read().gear==2);
        frame("shift");
        click(w-94.f,h-39.f);
        frame();
        frame("help");
        REQUIRE(ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopup));
        io.AddKeyEvent(ImGuiKey_Escape,true);
        frame();
        io.AddKeyEvent(ImGuiKey_Escape,false);
        frame();
        click(w-190.f,32);
        REQUIRE(view.lab && view.tool==0);
        frame();
        frame("choose");
        click(w*.25f,180);
        REQUIRE(!view.lab && sim.read().build.model==0 && sim.read().gear==0);
        frame("dashboard");
        click(w-72.f,30);
        frame();
        frame("more");
        io.AddKeyEvent(ImGuiKey_Escape,true);
        frame();
        io.AddKeyEvent(ImGuiKey_Escape,false);
        frame();
        sim=Simulation(studioPreset(1));
        for(int model:{1,0,2,1}){
            click(w-190.f,32);
            frame();
            REQUIRE(view.lab && view.tool==0);
            if(model==0)frame("selection");
            click(w*(model+.5f)/3,h*.5f);
            REQUIRE(!view.lab && sim.read().build.studio && sim.read().build.model==model);
            frame();
            click(w-154.f,h>900?308.f:205.f);
            for(int i=0;i<25;++i)sim.advance(std::chrono::milliseconds(100));
            REQUIRE(sim.read().rpm>500);
            io.AddMousePosEvent(10,10);
            frame();
            if(model!=1 || !fs::exists(std::to_string(w)+"-LS7.bmp"))
                frame(model==1?"LS7":model==0?"GTR":"SVJ");
        }
        std::cout<<"Lab tools, sweep, launch and apply passed at "<<w<<" x "<<h<<'\n';
    }
};
}

int main(int argc,char** argv) try {
    if(argc==2){
        if(!fs::create_directories(argv[1]))throw std::runtime_error("Choose a new capture directory");
        fs::current_path(argv[1]);
    }
    pw::LabTest::run(800,560,argc==2);
    pw::LabTest::run(1280,1024,argc==2);
    return 0;
} catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
