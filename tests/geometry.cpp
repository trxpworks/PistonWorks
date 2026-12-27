#include "rendering/Geometry.h"
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace pw;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

int main() try {
    for (int segments : {16,48,96}) {
        for (std::size_t i=0; i<shapeCount; ++i) {
            const auto mesh = makeMesh(static_cast<Shape>(i),segments);
            CHECK(!mesh.indices.empty() && mesh.indices.size()%3==0);
            for (auto& vertex : mesh.vertices)
                CHECK(std::abs(glm::length(vertex.normal)-1)<.0001f);
            for (std::size_t k=0; k<mesh.indices.size(); k+=3) {
                const auto& a = mesh.vertices.at(mesh.indices[k]);
                const auto& b = mesh.vertices.at(mesh.indices[k+1]);
                const auto& c = mesh.vertices.at(mesh.indices[k+2]);
                auto normal = glm::cross(b.position-a.position,c.position-a.position);
                CHECK(glm::dot(normal,a.normal)>0);
            }
        }
    }
    View view;
    view.width=504;
    view.height=356;
    Batches batches;
    glm::vec3 eye;
    for (int frame=0; frame<100; ++frame) {
        view.phase = frame*.01f;
        assemble(view,batches);
        auto vp = cameraMatrix(view,eye);
        for (auto& batch : batches) {
            CHECK(!batch.empty());
            for (const auto& instance : batch) {
                CHECK(glm::determinant(instance.model)>0);
                const auto center = vp * instance.model[3];
                CHECK(center.w>0 && std::abs(center.x)<center.w && std::abs(center.y)<center.w);
            }
        }
    }
    view.piston = view.crank = view.rod = false;
    view.sleeve = 0;
    assemble(view,batches);
    for (auto& batch : batches) CHECK(batch.empty());
    view.camera.orbit(200,2000);
    view.camera.zoom(500);
    view.camera.pan(-100,80,view.height);
    CHECK(std::isfinite(glm::determinant(cameraMatrix(view,eye))));
    CHECK(view.camera.distance == 4);
    view.camera.zoom(-500);
    CHECK(view.camera.distance == 38);
    std::cout << "Geometry and camera checks passed\n";
} catch (const std::exception& e) {
    std::cerr << "Failed: " << e.what() << '\n';
    return 1;
}
