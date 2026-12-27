#include "rendering/Geometry.h"
#include <glm/gtc/matrix_transform.hpp>
#include <numbers>

namespace pw {
using namespace glm;

// Dimensionless render fixture. The clock drives the eccentric directly;
// no pressure, dynamics or engine specifications enter this preview.
void assemble(const View& v, Batches& out) {
    for (auto& batch : out) batch.clear();
    const vec4 steel{.58f,.65f,.73f,1}, bright{.86f,.9f,.95f,1};
    const vec4 iron{.29f,.35f,.42f,1}, black{.105f,.13f,.16f,1};
    const vec4 brass{1.f,.59f,.17f,1};
    constexpr float pi = std::numbers::pi_v<float>;
    const mat4 axial = rotate(mat4(1), pi*.5f, vec3(1,0,0));
    auto part = [&](Shape shape, mat4 base, vec3 offset, vec3 size, vec4 color) {
        out[static_cast<size_t>(shape)].push_back({scale(translate(base,offset),size),color});
    };
    auto shaft = [&](Shape shape, mat4 base, vec3 pos, float radius, float depth, vec4 color) {
        part(shape,translate(base,pos)*axial,{}, {radius,depth,radius},color);
    };

    const float angle = v.phase*2*pi;
    const mat4 crank = rotate(mat4(1),angle,vec3(0,0,1));
    constexpr float eccentric = .72f, length = 3.12f;
    const vec3 pin = vec3(crank*vec4(0,-eccentric,0,1));
    const float wrist = pin.y + std::sqrt(length*length - pin.x*pin.x);
    const mat4 crown = translate(mat4(1),vec3(0,wrist,0));
    if (v.piston) {
        part(Shape::rim,crown,{0,.08f,0},{.994f,1.06f,.994f},steel);
        part(Shape::disc,crown,{0,.743f,0},{.969f,.399f,.969f},black);
        for (int i=0; i<3; ++i) {
            part(Shape::rim,crown,{0,.61f+.13f*i,0},{1,.071f,1},i==0 ? brass : bright);
        }
        part(Shape::disc,crown,{0,1.01f,0},{.99f,.18f,.99f},bright);
        part(Shape::rim,crown,{0,1.108f,0},{.93f,.032f,.93f},steel);
        part(Shape::disc,crown,{0,1.101f,0},{.665f,.018f,.665f},iron);
        for (float side : {-1.f,1.f}) {
            shaft(Shape::tube,crown,{0,0,side*.933f},.302f,.162f,iron);
            shaft(Shape::bearing,crown,{0,0,side*1.021f},.231f,.036f,brass);
        }
        shaft(Shape::tube,crown,{},.195f,2.1f,bright);
    }
    if (v.rod) {
        const mat4 rod = rotate(translate(mat4(1),pin),std::asin(pin.x/length),vec3(0,0,1));
        part(Shape::box,rod,{0,1.62f,0},{.45f,2.77f,.14f},iron);
        for (float side : {-1.f,1.f}) {
            part(Shape::box,rod,{side*.204f,1.61f,0},{.105f,2.77f,.36f},steel);
            part(Shape::box,rod,{side*.42f,0,0},{.225f,.43f,.46f},steel);
            part(Shape::bolt,rod,{side*.42f,-.267f,0},{.109f,.122f,.109f},brass);
        }
        shaft(Shape::bearing,rod,{},.51f,.61f,steel);
        shaft(Shape::bearing,rod,{},.39f,.628f,brass);
        shaft(Shape::tube,rod,{0,length,0},.32f,.52f,steel);
    }
    if (v.crank) {
        shaft(Shape::disc,crank,{0,-eccentric,0},.295f,1.44f,bright);
        for (float side : {-1.f,1.f}) {
            const float z = side*.565f;
            // Paired crank webs, counterweights and journal collars.
            shaft(Shape::disc,crank,{0,.32f,z},.955f,.39f,iron);
            shaft(Shape::rim,crank,{0,.32f,z+side*.194f},.932f,.048f,steel);
            part(Shape::box,crank,{0,-.4f,z},{.932f,.75f,.38f},iron);
            shaft(Shape::disc,crank,{0,-eccentric,z},.472f,.38f,iron);
            shaft(Shape::disc,crank,{0,-eccentric,side*.756f},.302f,.048f,steel);
            shaft(Shape::bolt,crank,{0,-eccentric,side*.79f},.147f,.063f,black);
            for (int i=-2; i<=2; ++i) {
                float a = i*.52f;
                vec3 p{.72f*std::sin(a),.32f+.72f*std::cos(a),side*.775f};
                shaft(Shape::disc,crank,p,.104f,.046f,black);
                p.z += side*.03f;
                shaft(Shape::bolt,crank,p,.072f,.054f,bright);
            }
            shaft(Shape::disc,crank,{0,0,side*.843f},.52f,.195f,steel);
            shaft(Shape::disc,crank,{0,0,side*.967f},.476f,.075f,brass);
            shaft(Shape::tube,crank,{0,0,side*1.34f},.37f,.712f,bright);
            shaft(Shape::rim,crank,{0,0,side*1.57f},.389f,.069f,iron);
        }
    }
    if (v.sleeve > 0) {
        part(Shape::sleeve,mat4(1),{0,3.47f,0},{1.075f,3.25f,1.075f},
             {.48f,.8f,1.f,v.sleeve});
    }
}
}
