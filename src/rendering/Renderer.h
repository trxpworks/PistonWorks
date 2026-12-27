#pragma once
#include "rendering/View.h"
#include "diagnostics/Performance.h"
#include <memory>
struct GLFWwindow;
struct ImFont;
namespace pw {
class Scene;
struct Fonts { ImFont *body, *title, *digits, *small; };
class Renderer {
public:
    explicit Renderer(GLFWwindow* window);
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    void begin();
    DrawStats draw(int width, int height, const View& view);
    Fonts fonts{};
private:
    std::unique_ptr<Scene> scene;
};
bool checkFramebuffer();
bool hasGeometry(const View& view, int framebufferHeight);
void capture(int width, int height);
}
