#include "rendering/Geometry.h"
#include <glm/gtc/matrix_transform.hpp>
#include <numbers>
#include <stdexcept>

namespace pw {
using namespace glm;
namespace {
constexpr float pi = std::numbers::pi_v<float>;

// Revolve a closed radius/height profile. Separate edges retain hard normals
// between faces, chamfers, the outer wall and the inner bore.
Mesh lathe(int sides, float bore, bool flat) {
    Mesh m;
    const float bevel = std::min(.046f, (1-bore)*.27f);
    const vec2 profile[] = {{bore,-.5f},{1-bevel,-.5f},{1,-.45f},
                            {1,.45f},{1-bevel,.5f},{bore,.5f}};
    for (int i=0; i<sides; ++i) {
        const float a = 2*pi*i/sides, b = 2*pi*((i+1)%sides)/sides;
        const vec3 start{std::cos(a),0,std::sin(a)}, end{std::cos(b),0,std::sin(b)};
        const vec3 face = normalize(start+end);
        for (int j=0; j<(bore>0 ? 6 : 5); ++j) {
            const vec2 p = profile[j], q = profile[(j+1)%6];
            const auto base = static_cast<std::uint32_t>(m.vertices.size());
            for (auto radial : {start,end}) {
                const vec3 n = normalize((flat ? face : radial)*(q.y-p.y) + vec3(0,p.x-q.x,0));
                for (auto r : {p,q}) m.vertices.push_back({radial*r.x + vec3(0,r.y,0),n});
            }
            if (p.x>0) m.indices.insert(m.indices.end(), {base,base+1,base+2});
            if (q.x>0) m.indices.insert(m.indices.end(), {base+2,base+1,base+3});
        }
    }
    return m;
}
}

Mesh makeMesh(Shape shape, int segments) {
    if (segments < 3 || segments > 256) throw std::invalid_argument("Invalid segment count");
    switch (shape) {
    case Shape::disc: return lathe(segments,0,false);
    case Shape::tube: return lathe(segments,.55f,false);
    case Shape::bearing: return lathe(segments,.74f,false);
    case Shape::rim: return lathe(segments,.9f,false);
    case Shape::sleeve: return lathe(segments,.965f,false);
    case Shape::bolt: return lathe(6,0,true);
    case Shape::box: {
        auto m = lathe(4,0,true);
        const auto rotation = mat3(rotate(mat4(1),pi/4,vec3(0,1,0)));
        for (auto& v : m.vertices) {
            v.position = (rotation*v.position)*vec3(.707107f,1,.707107f);
            v.normal = normalize((rotation*v.normal)*vec3(1.414214f,1,1.414214f));
        }
        return m;
    }
    default: throw std::invalid_argument("Invalid shape");
    }
}

mat4 cameraMatrix(const View& v, vec3& eye) {
    const auto& c = v.camera;
    const vec3 direction{std::sin(c.yaw)*std::cos(c.pitch),std::sin(c.pitch),
                         std::cos(c.yaw)*std::cos(c.pitch)};
    const vec3 right = normalize(cross(vec3(0,1,0),direction));
    const vec3 up = cross(direction,right);
    const vec3 target = vec3(0,1.84f,0) + right*c.panX + up*c.panY;
    eye = target + direction*c.distance;
    const float aspect = v.width/v.height;
    const float fov = 2*std::atan(std::tan(radians(15.f))/std::min(1.f,aspect));
    return perspective(fov,aspect,.08f,80.f)*lookAt(eye,target,up);
}
}
