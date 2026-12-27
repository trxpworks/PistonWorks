#include "rendering/Geometry.h"
#include "physics/VR38.h"
#include <glm/gtc/matrix_transform.hpp>
#include <numbers>

namespace pw {
namespace {
using namespace glm;
constexpr float pi = std::numbers::pi_v<float>;
constexpr vec4 steel{.60f,.67f,.74f,1}, silver{.86f,.90f,.95f,1};
constexpr vec4 iron{.29f,.35f,.42f,1}, black{.105f,.13f,.16f,1};
constexpr vec4 bronze{.94f,.54f,.18f,1}, blue{.20f,.45f,.63f,1}, hot{1.f,.29f,.04f,1};
constexpr vec3 zAxis{0,0,1};
constexpr float deck = static_cast<float>((vr::rod+vr::radius)*1000)+34.25f;
constexpr float pistonR = static_cast<float>(vr::bore*500);
constexpr float camHeight = deck+76.5f;
constexpr float camSpacing = 24;
constexpr float camRadius = 21;
constexpr float driveRadius = camRadius/2;
const mat4 axial = rotate(mat4(1),pi*.5f,vec3(1,0,0));
mat4 turn(float radians) { return rotate(mat4(1),radians,zAxis); }
float mm(double meters) { return static_cast<float>(meters*1000); }

// Local machining dimensions are in mm. Convert only once at the root.
struct Builder {
    Batches& out;
    const View& view;
    const mat4 root = scale(mat4(1),vec3(.017f));
    void part(Shape shape, const mat4& base, vec3 offset, vec3 size, vec4 color) {
        out[static_cast<size_t>(shape)].push_back({scale(translate(base,offset),size),color});
    }
    void shaft(Shape shape, const mat4& base, vec3 pos, float r, float length, vec4 color) {
        part(shape,translate(base,pos)*axial,{}, {r,length,r},color);
    }
    void link(const mat4& base, vec3 a, vec3 b, float radius, vec4 color) {
        const vec3 d=b-a, u=normalize(d);
        const vec3 x=normalize(cross(u,std::abs(u.z)<.95f ? zAxis : vec3(1,0,0)));
        const mat4 frame{vec4(x,0),vec4(u,0),vec4(cross(x,u),0),vec4((a+b)*.5f,1)};
        part(Shape::pin,base*frame,{}, {radius,length(d),radius},color);
    }

    void piston(const mat4& base, bool firing) {
        part(Shape::rim,base,{0,-5,0},{pistonR-.4f,42,pistonR-.4f},steel);
        part(Shape::disc,base,{0,22,0},{46,16,46},black);
        for (int j=0;j<3;++j)
            part(Shape::rim,base,{0,18.f+4.5f*j,0},{pistonR,2.8f,pistonR},j ? silver : bronze);
        part(Shape::disc,base,{0,31.f,0},{47.5f,5.5f,47.5f},silver);
        part(Shape::rim,base,{0,34.f,0},{43,.5f,43},firing ? hot : steel);
        part(Shape::disc,base,{0,34.f,0},{31,.5f,31},firing ? hot : iron);
        for (float side : {-1.f,1.f}) {
            shaft(Shape::tube,base,{0,0,side*43},14,6,iron);
            shaft(Shape::rim,base,{0,0,side*46},12,2,bronze);
        }
        shaft(Shape::tube,base,{},10.8f,94,silver);
    }
    void connectingRod(const mat4& base) {
        const float length = mm(vr::rod);
        part(Shape::box,base,{0,length*.5f+5,0},{21,length-34,9},iron);
        for (float side : {-1.f,1.f}) {
            part(Shape::box,base,{side*10,length*.5f+6,0},{4,length-32,17},steel);
            part(Shape::box,base,{side*32,0,0},{10,23,18},steel);
            part(Shape::bolt,base,{side*32,-13,0},{5,6,5},bronze);
        }
        shaft(Shape::bearing,base,{},36,21,steel);
        shaft(Shape::rim,base,{},29,22,bronze);
        shaft(Shape::bearing,base,{0,length,0},16,20,steel);
    }
    void throwAndWeb(const mat4& base) {
        const float r=mm(vr::radius);
        shaft(Shape::disc,base,{0,r,0},27,22,steel);
        for (float z : {-15.f,15.f}) {
            part(Shape::box,base,{0,10,z},{55,72,8},iron);
            shaft(Shape::disc,base,{0,r,z},30,8,iron);
            shaft(Shape::disc,base,{0,-33,z},41,8,iron);
            shaft(Shape::rim,base,{0,-33,z},41,8.4f,steel);
            for (float x : {-15.f,15.f})
                shaft(Shape::bolt,base,{x,-50,z},6,10,black);
        }
    }

    void head(const mat4& base, double phase, float side, bool firing) {
        const float y=deck;
        for (int row=0;row<2;++row) {
            const bool intake=row==0;
            const float x=(intake ? side : -side)*camSpacing;
            const float lift=mm(vr::lift(phase,intake));
            const float lobe=static_cast<float>((phase-(intake ? 450 : 270))*vr::rad*.5);
            for (float z : {-18.f,18.f}) {
                // Lobe nose points down at peak lift. The cam turns once per 720 degrees.
                const auto cam=translate(base,vec3(x,camHeight,z))*turn(-lobe);
                shaft(Shape::cam,cam,{},15,13,steel);
                part(Shape::disc,base,{x,y+4.5f-lift,z},{15,3,15},intake ? blue : bronze);
                part(Shape::pin,base,{x,y+30-lift,z},{3,55,3},silver);
                part(Shape::spring,base,{x,y+37-lift/2,z},{10,26-lift,10},steel);
                part(Shape::disc,base,{x,y+51-lift,z},{11,3,11},iron);
                part(Shape::disc,base,{x,y+58-lift,z},{11,7,11},silver);
            }
        }
        part(Shape::pin,base,{0,y+27,0},{5,47,5},silver);
        part(Shape::bolt,base,{0,y+53,0},{8,13,8},firing ? hot : black);
        part(Shape::pin,base,{0,y+65,0},{5,11,5},firing ? hot : bronze);
        const auto injector=translate(base,vec3(side*45,y+22,0))*turn(-side*.9f);
        part(Shape::pin,injector,{}, {5,34,5},blue);
        part(Shape::disc,injector,{0,14,0},{7,14,7},black);
    }

    // Two separate, idealized chain loops, one per bank. Build the external
    // tangents between the crank and cam sprockets and sample by arc length.
    void drive(const mat4& base, float phase) {
        const vec2 hubs[3]={{0,0},{camSpacing,camHeight},{-camSpacing,camHeight}};
        const float radii[3]={driveRadius,camRadius,camRadius};
        vec2 normal[3];
        for (int i=0;i<3;++i) {
            const int j=(i+1)%3;
            const vec2 d=hubs[j]-hubs[i], u=normalize(d);
            const float k=(radii[i]-radii[j])/length(d);
            normal[i]=k*u+std::sqrt(1-k*k)*vec2(u.y,-u.x);
            const auto hub=translate(base,vec3(hubs[i],0))*turn(i ? -phase*.5f : -phase);
            const float r=radii[i];
            shaft(Shape::disc,hub,{},r-1,7,iron);
            shaft(Shape::rim,hub,{},r,8,bronze);
            shaft(Shape::bolt,hub,{0,0,5},6,6,silver);
            if (i) for (int hole=0;hole<6;++hole)
                shaft(Shape::pin,hub*turn(hole*pi/3),{0,12,3.5f},3.6f,1,black);
        }
        struct Path { vec2 a,b; float start,arc,line; };
        Path paths[3];
        float total=0;
        for (int i=0;i<3;++i) {
            const int j=(i+1)%3;
            const vec2 n=normal[(i+2)%3], m=normal[i];
            const float start=std::atan2(n.y,n.x);
            float angle=std::atan2(m.y,m.x)-start;
            if (angle<0) angle+=2*pi;
            const vec2 a=hubs[i]+m*radii[i], b=hubs[j]+m*radii[j];
            paths[i]={a,b,start,angle*radii[i],length(b-a)};
            total+=angle*radii[i]+length(b-a);
            link(base,vec3(a,0),vec3(b,0),2.3f,iron);
        }
        constexpr int links=96;
        // Integer pitch counts keep alternating links continuous at 720 degrees.
        const float pitch=total/links;
        const float travel=phase/(2*pi)*std::round(2*pi*driveRadius/pitch)*pitch;
        for (int k=0;k<links;++k) {
            float s=std::fmod(total+k*pitch-travel,total);
            for (int i=0;i<3;++i) {
                const auto& p=paths[i];
                if (s < p.arc+p.line) {
                    const float a=p.start+s/radii[i];
                    const vec2 pos=s<p.arc ? hubs[i]+radii[i]*vec2(std::cos(a),std::sin(a))
                                          : mix(p.a,p.b,(s-p.arc)/p.line);
                    shaft(Shape::pin,base,vec3(pos,0),2.5f,9,k%2 ? steel : iron);
                    break;
                }
                s-=p.arc+p.line;
            }
        }
    }

    void casing(const mat4& bank, float side) {
        const float z=side*16;
        const vec4 shell{.39f,.56f,.70f,view.sleeve};
        if (view.sleeve>0) {
            part(Shape::cover,bank,{0,deck+35,z},{111,67,324},shell);
            part(Shape::cover,bank,{0,deck+86,z},{105,40,321},{.12f,.25f,.32f,view.sleeve});
        }
        if (view.valves) for (float x : {-camSpacing,camSpacing}) {
            shaft(Shape::disc,bank,{x,camHeight,15},8.5f,395,iron);
            for (float station : {-162.f,-54.f,54.f,162.f})
                shaft(Shape::disc,bank,{x,camHeight,station+z},12,12,bronze);
        }
        if (view.plumbing) {
            shaft(Shape::tube,bank,{side*97,deck+34,z},31,331,steel);
            shaft(Shape::tube,bank,{-side*112,deck-35,z},23,331,iron);
            shaft(Shape::disc,bank,{side*62,deck+32,z},5,316,blue);
        }
    }

    void build() {
        const float angle=static_cast<float>(view.crankDegrees*vr::rad);
        for (int i=0;i<6;++i) {
            const float side=i%2 ? -1.f : 1.f;
            const auto bank=root*turn(static_cast<float>(vr::bank(i)*vr::rad));
            const auto base=translate(bank,vec3(0,0,mm(vr::station(i))));
            const double a=vr::phase(view.crankDegrees,i);
            const auto m=vr::motion(a);
            const bool firing=(view.firingMask & (1<<i))!=0;
            if (view.piston) piston(translate(base,vec3(0,mm(m.wrist),0)),firing);
            if (view.rod) connectingRod(translate(base,vec3(mm(m.pinX),mm(m.pinY),0))*
                                      turn(static_cast<float>(std::asin(m.pinX/vr::rod))));
            if (view.crank) throwAndWeb(base*turn(static_cast<float>(-a*vr::rad)));
            if (view.valves) head(base,a,side,firing);
            if (view.sleeve>0) {
                part(Shape::sleeve,base,{0,deck-75,0},{49.5f,150,49.5f},
                     {.55f,.74f,.90f,view.sleeve});
                part(Shape::block,base,{0,deck-75,0},{54,150,54},{.32f,.52f,.66f,view.sleeve});
            }
            if (view.plumbing) {
                link(base,{side*32,deck+18,0},{side*88,deck+34,0},16,steel);
                link(base,{-side*34,deck+18,0},{-side*76,deck+18,0},16,iron);
                link(base,{-side*76,deck+18,0},{-side*112,deck-35,0},16,iron);
            }
            if (i<2) {
                casing(bank,side);
                if (view.timing) drive(translate(bank,vec3(0,0,side>0 ? 191.f : 204.f)),angle);
            }
        }
        if (view.crank) {
            const auto rotor=root*turn(-angle);
            for (float z : {-162.f,-54.f,54.f,162.f}) {
                shaft(Shape::disc,rotor,{0,0,z},30,39,steel);
                shaft(Shape::disc,rotor,{0,0,z},31,17,bronze);
            }
            shaft(Shape::disc,rotor,{0,0,199},10,40,steel);
            shaft(Shape::disc,rotor,{0,0,224},52,14,iron);
            shaft(Shape::rim,rotor,{0,0,224},54,20,steel);
            shaft(Shape::bolt,rotor,{0,0,235},15,12,bronze);
            for (int j=0;j<8;++j)
                shaft(Shape::bolt,rotor*turn(j*pi/4),{0,34,232},5,5,silver);
            shaft(Shape::disc,rotor,{0,0,-193},88,24,iron);
            shaft(Shape::rim,rotor,{0,0,-193},92,26,steel);
        }
        if (view.sleeve>0)
            part(Shape::cover,root,{0,0,0},{172,179,355},{.29f,.39f,.50f,view.sleeve});
    }
};
}

void assemble(const View& v,Batches& out) {
    for (auto& batch : out) batch.clear();
    Builder{out,v}.build();
}
}
