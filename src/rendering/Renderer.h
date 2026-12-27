#pragma once
struct GLFWwindow;
struct ImFont;
namespace pw {
struct Fonts { ImFont *body, *title, *digits, *small; };
class Renderer {
public:
    explicit Renderer(GLFWwindow* window);
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    void begin();
    void draw(int width, int height);
    Fonts fonts{};
};
bool checkFramebuffer();
void capture(int width, int height);
}
