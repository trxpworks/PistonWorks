#include <GLFW/glfw3.h>

#include <array>
#include <iostream>
#include <string_view>

static_assert(__cplusplus >= 202002L);

namespace {
bool checkFramebuffer() {
    // Read the back buffer before swapping to verify actual rendering.
    glClearColor(0.0f, 1.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    std::array<GLubyte, 4> pixel{};
    glReadPixels(0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel.data());
    return glGetError() == GL_NO_ERROR && pixel[0] == 0 &&
           pixel[1] == 255 && pixel[2] == 0;
}

int probeGraphics() {
    glfwSetErrorCallback([](int code, const char* message) {
        std::cerr << "GLFW error " << code << ": " << message << '\n';
    });
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* window = glfwCreateWindow(64, 64, "PistonWorks", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    const bool ready = glfwGetCurrentContext() == window &&
        glfwGetWindowAttrib(window, GLFW_OPENGL_PROFILE) == GLFW_OPENGL_CORE_PROFILE;
    if (ready) {
        std::cout << "Renderer: " << glGetString(GL_RENDERER)
                  << "\nOpenGL: " << glGetString(GL_VERSION) << " (core)\n";
    }
    const bool passed = ready && checkFramebuffer();
    glfwDestroyWindow(window);
    glfwTerminate();
    std::cout << "Graphics check: " << (passed ? "PASS" : "FAIL") << '\n';
    return passed ? 0 : 1;
}
}

int main(int argc, char** argv) {
    const std::string_view option = argc > 1 ? argv[1] : "--probe";
    if (argc > 2 || (option != "--probe" && option != "--version")) {
        std::cerr << "Usage: PistonWorks [--version|--probe]\n";
        return 2;
    }
    std::cout << "PistonWorks 0.1.0-dev (Phase 1)\n";
    return option == "--version" ? 0 : probeGraphics();
}
