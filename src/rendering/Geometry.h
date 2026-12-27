#pragma once
#include "rendering/View.h"
#include <glm/glm.hpp>
#include <array>
#include <cstdint>
#include <vector>

namespace pw {
enum class Shape { disc, tube, bearing, rim, box, bolt, spring, pin, cam, sleeve, block, cover, count };
constexpr auto shapeCount = static_cast<std::size_t>(Shape::count);
struct Vertex { glm::vec3 position, normal; };
struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
};
Mesh makeMesh(Shape shape, int segments);
struct Instance {
    glm::mat4 model;
    glm::vec4 color;
};
using Batches = std::array<std::vector<Instance>, shapeCount>;
void assemble(const View& view, Batches& batches);
glm::mat4 cameraMatrix(const View& view, glm::vec3& eye);
}
