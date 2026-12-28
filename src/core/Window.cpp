#include "core/Window.h"
#include <GLFW/glfw3.h>
#include <iostream>
#include <stdexcept>

namespace pw {
Window::Window(Config config, bool visible) {
    glfwSetErrorCallback([](int code, const char* message) {
        std::cerr << "[GLFW " << code << "] " << message << '\n';
    });
    if (!glfwInit()) throw std::runtime_error("Cannot initialize GLFW");
    glfwWindowHint(GLFW_VISIBLE, visible ? GLFW_TRUE : GLFW_FALSE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 2);
    window = glfwCreateWindow(config.width, config.height, "PistonWorks  /  Engineering workbench", nullptr, nullptr);
    if (window) glfwMakeContextCurrent(window);
    if (!window || glfwGetCurrentContext() != window ||
        glfwGetWindowAttrib(window, GLFW_OPENGL_PROFILE) != GLFW_OPENGL_CORE_PROFILE) {
        glfwTerminate();
        throw std::runtime_error("OpenGL 3.3 Core context unavailable");
    }
    glfwSetWindowSizeLimits(window, 800, 560, GLFW_DONT_CARE, GLFW_DONT_CARE);
    glfwSwapInterval(visible ? 1 : 0);
    std::clog << "Renderer: " << glGetString(GL_RENDERER)
              << "\nOpenGL: " << glGetString(GL_VERSION) << " (core)\n";
}
int Window::refreshRate() const {
    auto* monitor = glfwGetPrimaryMonitor();
    const auto* mode = monitor ? glfwGetVideoMode(monitor) : nullptr;
    return mode && mode->refreshRate > 0 ? mode->refreshRate : 60;
}
Window::~Window() {
    glfwDestroyWindow(window);
    glfwTerminate();
    std::clog << "[window] Closed\n";
}
}
