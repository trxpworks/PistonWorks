#include "core/Application.h"
#include "core/Window.h"
#include "audio/PulseMonitor.h"
#include "ui/Workbench.h"
#include "ui/Diagnostics.h"
#include <thread>
#include <GLFW/glfw3.h>
#include <iostream>
#include <stdexcept>

namespace pw {
using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

int run(Mode mode, Config config) {
    const bool interactive = mode == Mode::interactive;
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
    Simulation sim;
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
    std::clog << "[runtime] Fixed step 1 ms, silent pulse monitor online\n";
    while (!glfwWindowShouldClose(handle)) {
        glfwPollEvents();
        if (glfwGetKey(handle, GLFW_KEY_ESCAPE) == GLFW_PRESS) break;
        int width, height;
        glfwGetFramebufferSize(handle, &width, &height);
        if (interactive && (!width || !height || glfwGetWindowAttrib(handle, GLFW_ICONIFIED))) {
            glfwWaitEventsTimeout(0.1);
            perf.reset();
            previous = start = Clock::now();
            continue;
        }

        const auto now = Clock::now();
        if (timed) audio.consume(sim.advance(now - previous));
        previous = now;
        const auto simulated = Clock::now();
        if (benchmark) view.camera.yaw = .68f + static_cast<float>(ms(now-stageStart)*.0005);
        renderer.begin();
        const auto command = workbench(sim.snapshot(), audio.received, renderer.fonts, view);
        if (command) audio.consume(sim.advance(0ns, command));
        diagnostics.draw(perf);
        const auto built = Clock::now();
        const auto draws = renderer.draw(width, height, view);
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
        if (interactive && diagnostics.limit)
            std::this_thread::sleep_until(start + 33'333'334ns);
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
