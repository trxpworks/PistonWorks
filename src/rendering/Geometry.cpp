#include "rendering/Geometry.h"
#include "physics/VR38.h"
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

// A closed annular prism with a round bore and square outer faces.
Mesh block(int sides) {
    Mesh m;
    const auto face = [&](vec3 a,vec3 b,vec3 c,vec3 d) {
        const auto base = static_cast<std::uint32_t>(m.vertices.size());
        const vec3 normal = normalize(cross(b-a,c-a));
        for (auto p : {a,b,c,d}) m.vertices.push_back({p,normal});
        m.indices.insert(m.indices.end(),{base,base+1,base+2,base,base+2,base+3});
    };
    for (int i=0;i<sides;++i) {
        const float a=2*pi*i/sides, b=2*pi*(i+1)/sides;
        const vec3 u{std::cos(a),0,std::sin(a)}, v{std::cos(b),0,std::sin(b)};
        const vec3 p=u/std::max(std::abs(u.x),std::abs(u.z));
        const vec3 q=v/std::max(std::abs(v.x),std::abs(v.z));
        const vec3 up{0,.5f,0}, r=u*.91f, s=v*.91f;
        face(p-up,p+up,q+up,q-up);
        face(r-up,s-up,s+up,r+up);
        face(r+up,s+up,q+up,p+up);
        face(r-up,p-up,q-up,s-up);
    }
    return m;
}

Mesh spring(int segments) {
    Mesh m;
    const int steps = std::clamp(segments,12,32)*5;
    constexpr int around = 6;
    for (int i=0;i<=steps;++i) {
        const float t = static_cast<float>(i)/steps;
        const vec3 dir{std::cos(t*10*pi),0,std::sin(t*10*pi)};
        const vec3 center = .88f*dir + vec3(0,t-.5f,0);
        for (int j=0;j<around;++j) {
            const float a=2*pi*j/around;
            const vec3 normal = dir*std::cos(a)+vec3(0,std::sin(a),0);
            m.vertices.push_back({center+normal*vec3(.12f,.04f,.12f),normal});
            if (i==steps) continue;
            const unsigned k=i*around+j, n=i*around+(j+1)%around;
            m.indices.insert(m.indices.end(),{k,n,k+around,k+around,n,n+around});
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
    case Shape::block: return block(segments);
    case Shape::spring: return spring(segments);
    case Shape::pin: return lathe(std::min(segments,12),0,false);
    case Shape::cam: {
        // The shaft transform maps local +Z to the follower direction.
        // Form the nose from the same lift curve as the valve animation.
        auto m=lathe(std::max(segments,32),0,false);
        for (auto& vertex : m.vertices) {
            auto& p=vertex.position;
            if (p.x==0 && p.z==0) continue;
            const float a=std::atan2(p.x,p.z);
            const float height=static_cast<float>(vr::lift(450.+2*a/vr::rad,true)*1000);
            const float scale=1+height/15;
            p.x*=scale;
            p.z*=scale;
            if (height>0) {
                const vec3 tangent{std::cos(a),0,-std::sin(a)};
                const auto n=vertex.normal;
                const float k=-18.f*std::sin(4*a)/(15+height);
                vertex.normal=normalize(n-k*std::hypot(n.x,n.z)*tangent);
            }
        }
        return m;
    }
    case Shape::bolt: return lathe(6,0,true);
    case Shape::cover:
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
    const vec3 target = vec3(0,1.66f,0) + right*c.panX + up*c.panY;
    const float fit=v.build.model==3?1.91f:v.build.model==2?1.51f:v.build.model==1?1.22f:1.f;
    const float margin=v.waveform?1.30f:std::clamp(1.f+(580.f-v.height)*.00065f,1.f,1.13f);
    eye = target + direction*c.distance*fit*margin;
    const float aspect = v.width/v.height;
    const float fov = 2*std::atan(std::tan(radians(15.f))/std::min(1.f,aspect/1.22f));
    return perspective(fov,aspect,.08f,120.f)*lookAt(eye,target,up);
}
}
