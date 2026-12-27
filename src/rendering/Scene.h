#pragma once
#include "rendering/Geometry.h"

namespace pw {
class Scene {
public:
    Scene();
    ~Scene();
    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;
    void draw(const View& view, int framebufferHeight);
private:
    struct Buffer {
        unsigned vao{}, vertices{}, indices{}, instances{};
        int count{};
    };
    void upload(int detail);
    int quality = -1;
    unsigned program{}, backdrop{};
    std::array<Buffer, shapeCount> buffers{};
    Batches batches;
};
}
