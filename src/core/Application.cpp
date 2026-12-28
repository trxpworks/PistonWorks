#include "core/Application.h"
#include "core/FramePacer.h"
#include "core/Window.h"
#include "audio/PulseMonitor.h"
#include "ui/Workbench.h"
#include "ui/Diagnostics.h"
#include "ui/Lab.h"
#include <imgui.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <stdexcept>

namespace pw {
using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

int run(Mode mode, Config config,int model) {
    const bool interactive = mode == Mode::interactive || mode==Mode::workbench;
    const bool benchmark = mode == Mode::benchmark;
    const bool statsCapture = mode == Mode::captureStats;
    const bool timed = interactive || benchmark || statsCapture;
    Window window(config, interactive);
    auto* handle = window.handle();
    if (mode == Mode::probe) {
        const bool passed = checkFramebuffer();
        std::cout << "Graphics check: " << (passed ? "PASS" : "FAIL") << '\n';
        return passed ? 0 : 1;
    }

    Renderer renderer(handle);
    View view;
    Workbench controls;
    Simulation sim(mode==Mode::workbench?preset(0):studioPreset(interactive?1:model));
    auto lab=std::make_unique<Lab>();
    std::unique_ptr<Audio> sound;
    if(interactive)sound=std::make_unique<Audio>();
    view.lab=mode==Mode::lab;
    PulseMonitor audio;
    if (!interactive) {
        view.show3D=mode!=Mode::cylinders;
        view.parts=mode==Mode::parts;
        sim.advance(0ns,Command::ignition);
        sim.advance(0ns,Command::starter);
        for (int i=0;i<40;++i) audio.consume(sim.advance(100ms));
        if (sim.snapshot().rpm<600) throw std::runtime_error("V6 did not start");
    }
    if (config.paused) sim.advance(0ns, Command::toggle);
    Diagnostics diagnostics;
    FramePacer pacer;
    const int refresh = interactive ? window.refreshRate() : 0;
    diagnostics.visible = statsCapture;
    Performance perf;
    perf.reset();
    if (benchmark) {
        view.detail = 0;
        csvHeader(std::cout);
    }
    int samples = 0;
    bool warming = benchmark || statsCapture;
    auto previous = Clock::now();
    auto start = previous;
    auto stageStart = start;
    auto ms = [](auto duration) { return std::chrono::duration<double,std::milli>(duration).count(); };
    int frame = 0;
    bool suspended = false;
    auto advanceTo = [&](Clock::time_point time) {
        const auto elapsed=time-previous;
        previous=time;
        auto batch=sim.advance(elapsed);
        audio.consume(batch);
        if(sound) sound->push(sim.read(),batch,std::chrono::duration<double>(elapsed).count());
        view.rotorAngle=std::fmod(view.rotorAngle+float(ms(elapsed)*.1*sim.read().turbine*
            (sim.read().paused?0:sim.read().speedPercent*.01)),6.2831853f);
    };
    std::clog << "[runtime] Fixed step 1 ms, " << (sound && sound->device ? "48 kHz stereo" : "silent") << '\n';
    while (!glfwWindowShouldClose(handle)) {
        glfwPollEvents();
        int width, height;
        glfwGetFramebufferSize(handle, &width, &height);
        const bool focused = !interactive || glfwGetWindowAttrib(handle, GLFW_FOCUSED);
        if (interactive && (!focused || !width || !height || glfwGetWindowAttrib(handle, GLFW_ICONIFIED))) {
            controls.release();
            if (sim.read().throttle>0) sim.advance(0ns, Action{Command::throttle,0});
            if (sim.read().braking) sim.advance(0ns, Action{Command::brake,0});
        }
        if (interactive && (!width || !height || glfwGetWindowAttrib(handle, GLFW_ICONIFIED))) {
            // An intentional pause must not drain the device and later
            // register as an underrun. Re-prime once on the next push.
            if (!suspended) sound->reset();
            suspended = true;
            glfwWaitEventsTimeout(0.1);
            continue;
        }
        if (suspended) {
            suspended = false;
            perf.reset();
            previous = start = Clock::now();
        }

        const auto now = Clock::now();
        if (timed) advanceTo(now);
        const auto simulated = Clock::now();
        if (benchmark) view.camera.yaw = .68f + static_cast<float>(ms(now-stageStart)*.0005);
        auto& io=ImGui::GetIO();
        if(view.lab)io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard;
        else io.ConfigFlags&=~ImGuiConfigFlags_NavEnableKeyboard;
        renderer.begin();
        if(ImGui::IsKeyPressed(ImGuiKey_Escape,false) && !io.WantTextInput &&
           !ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopup)){
            if(!view.lab){ImGui::EndFrame();break;}
            view.lab=false;
        }
        if(view.lab) {
            if(lab->draw(sim,sound.get(),view)){
                audio={};
                if(sound)sound->reset();
            }
        } else {
            if(view.waveform && sound)view.samples=sound->meter().samples;
            const auto input=controls.draw(sim.read(),audio.received,renderer.fonts,view,focused);
            if(input.action || sim.read().throttle!=input.throttle || sim.read().braking!=input.brake){
                const auto update=input.apply(sim);
                audio.consume(update);
                if(sound && update.reset)sound->reset();
            }
            diagnostics.draw(perf);
        }
        const auto built = Clock::now();
        auto display=view;
        if(view.lab)display.show3D=false;
        const auto draws = renderer.draw(width,height,display);
        const auto rendered = Clock::now();
        const bool saveStats = statsCapture && perf.latest().frames;
        if (!interactive) {
            if ((mode == Mode::smoke || (benchmark && warming && frame == 0)) &&
                (!draws.instances || !hasGeometry(view,height)))
                throw std::runtime_error("3D scene produced no depth samples");
            if ((!timed && mode!=Mode::smoke && frame==1) || saveStats) capture(width,height);
            if (timed) glFinish();
            if (glGetError() != GL_NO_ERROR) throw std::runtime_error("Workbench GL error");
            if (mode == Mode::smoke && frame == 1 && (width != 800 || height != 560))
                throw std::runtime_error("Framebuffer resize failed");
        }
        glfwSwapBuffers(handle);
        if (interactive) {
            const int rate=diagnostics.limit ? 30 : refresh;
            if (rate==30 && pacer.audioUpdateDue(start)) advanceTo(Clock::now());
            pacer.wait(start,rate);
        }
        const auto end = Clock::now();
        if (warming) {
            ++frame;
            if (end-stageStart >= 2s) {
                perf.reset();
                warming = false;
            }
        } else if (perf.record({ms(end-start),ms(simulated-now),ms(built-simulated),
                                ms(rendered-built),ms(end-rendered)},draws) && benchmark) {
            csvRow(std::cout,view.detail,perf.latest());
            if (++samples == 15) {
                if (view.detail == 2) break;
                ++view.detail;
                frame = 0;
                samples = 0;
                warming = true;
                stageStart = end;
            }
        }
        start = end;
        if (saveStats || (!timed && ++frame == 2)) glfwSetWindowShouldClose(handle, GLFW_TRUE);
        if (mode == Mode::smoke && frame == 1) {
            view.detail = 0;
            glfwSetWindowSize(handle, 800, 560);
        }
    }
    std::clog << "[runtime] Stopped at tick " << sim.snapshot().tick
              << ", received " << audio.received << " test pulses\n";
    return 0;
}
}
