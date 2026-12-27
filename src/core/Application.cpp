#include "core/Application.h"
#include "core/Window.h"
#include "audio/PulseMonitor.h"
#include "ui/Workbench.h"
#include <GLFW/glfw3.h>
#include <iostream>
#include <stdexcept>

namespace pw {
using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

int run(Mode mode, Config config) {
    const bool interactive = mode == Mode::interactive;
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
    if (config.paused) sim.advance(0ns, Command::toggle);
    if (!interactive) {
        for (int i = 0; i < 6; ++i) audio.consume(sim.advance(100ms));
    }
    auto previous = Clock::now();
    int frame = 0;
    std::clog << "[runtime] Fixed step 1 ms, silent pulse monitor online\n";
    while (!glfwWindowShouldClose(handle)) {
        glfwPollEvents();
        if (glfwGetKey(handle, GLFW_KEY_ESCAPE) == GLFW_PRESS) break;
        int width, height;
        glfwGetFramebufferSize(handle, &width, &height);
        if (interactive && (!width || !height || glfwGetWindowAttrib(handle, GLFW_ICONIFIED))) {
            glfwWaitEventsTimeout(0.1);
            previous = Clock::now();
            continue;
        }

        const auto now = Clock::now();
        if (interactive) audio.consume(sim.advance(now - previous));
        previous = now;
        renderer.begin();
        const auto command = workbench(sim.snapshot(), audio.received, renderer.fonts, view);
        if (command) audio.consume(sim.advance(0ns, command));
        renderer.draw(width, height, view);
        if (!interactive) {
            if (mode == Mode::smoke && !hasGeometry(view,height))
                throw std::runtime_error("3D scene produced no depth samples");
            if (mode == Mode::capture && frame == 1) capture(width, height);
            if (glGetError() != GL_NO_ERROR) throw std::runtime_error("Workbench GL error");
            if (mode == Mode::smoke && frame == 1 && (width != 800 || height != 560))
                throw std::runtime_error("Framebuffer resize failed");
        }
        glfwSwapBuffers(handle);
        if (!interactive && ++frame == 2) glfwSetWindowShouldClose(handle, GLFW_TRUE);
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
