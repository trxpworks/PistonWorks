#include "rendering/Geometry.h"
#include "physics/VR38.h"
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
    view.plumbing=true;
    Batches batches;
    glm::vec3 eye;
    for (int frame=0; frame<100; ++frame) {
        view.crankDegrees = frame*7.2;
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
    view.piston = view.crank = view.rod = view.plumbing = view.valves = view.timing = false;
    view.sleeve = 0;
    assemble(view,batches);
    for (auto& batch : batches) CHECK(batch.empty());
    // Inspect the actual world transforms from each independently drawn group.
    // A rod eye must coincide with a pin in the adjacent batch through both turns.
    for (int a=0;a<720;a+=3) {
        view.crankDegrees=a;
        Batches rods,pistons,crank;
        view.rod=true;
        assemble(view,rods);
        view.rod=false;
        view.piston=true;
        assemble(view,pistons);
        view.piston=false;
        view.crank=true;
        assemble(view,crank);
        view.crank=false;
        auto at = [](const Batches& groups,Shape shape,glm::vec3 point) {
            for (const auto& item : groups[static_cast<size_t>(shape)])
                if (glm::distance(glm::vec3(item.model[3]),point)<.0001f) return true;
            return false;
        };
        const auto& eyes=rods[static_cast<size_t>(Shape::bearing)];
        CHECK(eyes.size()==12);
        for (int i=0;i<6;++i) {
            const auto wrist=glm::vec3(eyes[i*2+1].model[3]);
            const auto pin=glm::vec3(eyes[i*2].model[3]);
            CHECK(at(pistons,Shape::tube,wrist) && at(crank,Shape::disc,pin));
            CHECK(std::abs(glm::distance(wrist,pin)-vr::rod*17)<.0001);
        }
    }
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
