#pragma once
#include "core/Config.h"
struct GLFWwindow;
namespace pw {
class Window {
public:
    Window(Config config, bool visible);
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    GLFWwindow* handle() const { return window; }
    int refreshRate() const;
private:
    GLFWwindow* window{};
};
}
