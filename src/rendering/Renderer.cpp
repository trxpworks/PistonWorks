#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "rendering/Renderer.h"
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include <array>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace pw {
namespace {
ImFont* systemFont(const char* name, float size) {
    char path[MAX_PATH]{};
    const auto length = GetWindowsDirectoryA(path, MAX_PATH);
    auto& atlas = *ImGui::GetIO().Fonts;
    if (length && length < MAX_PATH) {
        const auto file = std::string(path) + "\\Fonts\\" + name;
        if (std::ifstream(file).good()) {
            if (auto* face = atlas.AddFontFromFileTTF(file.c_str(), size)) return face;
        }
    }
    ImFontConfig options;
    options.SizePixels = size;
    return atlas.AddFontDefault(&options);
}
}

Renderer::Renderer(GLFWwindow* window) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    fonts = {systemFont("seguisb.ttf", 18), systemFont("segoeuib.ttf", 26),
             systemFont("consola.ttf", 46), systemFont("consola.ttf", 16)};
    const bool platform = ImGui_ImplGlfw_InitForOpenGL(window, true);
    if (!platform || !ImGui_ImplOpenGL3_Init("#version 330 core")) {
        if (platform) ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        throw std::runtime_error("Cannot initialize workbench rendering");
    }
}
Renderer::~Renderer() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext(); // releases the font atlas before the window closes
}

void Renderer::begin() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}
void Renderer::draw(int width, int height) {
    ImGui::Render();
    glViewport(0, 0, width, height);
    glClearColor(0.05f, 0.06f, 0.08f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
bool checkFramebuffer() {
    glClearColor(0.f, 1.f, 0.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);
    std::array<GLubyte, 4> pixel{};
    glReadPixels(0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel.data());
    return glGetError() == GL_NO_ERROR && pixel[0] == 0 &&
           pixel[1] == 255 && pixel[2] == 0;
}

void capture(int width, int height) {
    // BMP and OpenGL both store scanlines bottom first.
    std::vector<unsigned char> pixels(static_cast<size_t>(width) * height * 4);
    glReadPixels(0, 0, width, height, 0x80E1 /* GL_BGRA */, GL_UNSIGNED_BYTE, pixels.data());
    BITMAPFILEHEADER header{};
    BITMAPINFOHEADER info{};
    header.bfType = 0x4D42;
    header.bfOffBits = sizeof(header) + sizeof(info);
    header.bfSize = header.bfOffBits + static_cast<DWORD>(pixels.size());
    info.biSize = sizeof(info);
    info.biWidth = width;
    info.biHeight = height;
    info.biPlanes = 1;
    info.biBitCount = 32;
    std::ofstream out("workbench.bmp", std::ios::binary);
    out.write(reinterpret_cast<const char*>(&header), sizeof(header));
    out.write(reinterpret_cast<const char*>(&info), sizeof(info));
    out.write(reinterpret_cast<const char*>(pixels.data()), pixels.size());
    out.close();
    if (!out) throw std::runtime_error("Cannot save workbench.bmp");
}
}
