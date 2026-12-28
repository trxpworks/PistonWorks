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
    const Build& spec=view.build;
    const float deck=static_cast<float>(spec.deck());
    const float camHeight=deck+76.5f;
    const float pistonR=static_cast<float>(spec.bore*.5);
    const float nose=static_cast<float>(spec.station(0))+67;
    const float span=static_cast<float>(spec.pitch()*spec.count()/spec.banks());
    const mat4 root = scale(turn(view.rock),vec3(.017f));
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
        part(Shape::rim,base,{0,-5,0},{47.35f,42,47.35f},steel);
        part(Shape::disc,base,{0,22,0},{46,16,46},black);
        for (int j=0;j<3;++j)
            part(Shape::rim,base,{0,18.f+4.5f*j,0},{47.75f,2.8f,47.75f},j ? silver : bronze);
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
        const float length = static_cast<float>(spec.rod);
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
        const float r=static_cast<float>(spec.stroke*.5);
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
            const float lift=static_cast<float>(spec.valveLift(phase,intake));
            const float lobe=static_cast<float>((phase-.5*(spec.opens(intake)+spec.closes(intake)))*vr::rad*.5);
            for (float z : {-18.f,18.f}) {
                if(spec.model==1 && z>0) continue;
                if(spec.model==1) z=0;
                // Lobe nose points down at peak lift. The cam turns once per 720 degrees.
                const auto cam=translate(base,vec3(x,camHeight,z))*turn(-lobe);
                if(spec.model==1) {
                    const vec3 bottom{side*74,74,z+x*.32f};
                    const vec3 tip{side*59,y+60+lift,z};
                    link(base,bottom,tip,3,steel);
                    link(base,tip,{x,y+60-lift,z},5,iron);
                    shaft(Shape::cam,translate(base,bottom)*turn(-lobe),{},13,12,steel);
                } else shaft(Shape::cam,cam,{},15,13,steel);
                part(Shape::disc,base,{x,y+4.5f-lift,z},{float(spec.valve*.5),3,float(spec.valve*.5)},intake ? blue : bronze);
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

    void casing(const mat4& bank, float side,int row) {
        const float z=((spec.banks()-1)*.5f-row)*(spec.model==3?51.f:32.f);
        const vec4 shell{.39f,.56f,.70f,view.sleeve};
        if (view.sleeve>0) {
            part(Shape::cover,bank,{0,deck+35,z},{111,67,span},shell);
            part(Shape::cover,bank,{0,deck+86,z},{105,40,span-3},{.12f,.25f,.32f,view.sleeve});
        }
        if(view.valves && spec.model==1 && row==0)
            shaft(Shape::disc,root,{0,104.65f,0},9,2*nose,iron);
        if (view.valves && spec.model!=1) for (float x : {-camSpacing,camSpacing}) {
            shaft(Shape::disc,bank,{x,camHeight,15},8.5f,2*nose+15,iron);
            for (float station=-span/2; station<=span/2+.1f;station+=float(spec.pitch()))
                shaft(Shape::disc,bank,{x,camHeight,station+z},12,12,bronze);
        }
        if (view.plumbing) {
            shaft(Shape::tube,bank,{side*97,deck+34,z},31,span,steel);
            shaft(Shape::tube,bank,{-side*112,deck-35,z},23,span,iron);
            shaft(Shape::disc,bank,{side*62,deck+32,z},5,span,blue);
        }
    }

    void build() {
        const float angle=static_cast<float>(view.crankDegrees*vr::rad);
        for (int i=0;i<spec.count();++i) {
            const float side=spec.bank(i)<0 ? -1.f : 1.f;
            const auto bank=root*turn(static_cast<float>(spec.bank(i)*vr::rad));
            const auto base=translate(bank,vec3(0,0,float(spec.station(i))));
            const double a=spec.phase(view.crankDegrees,i);
            const auto m=spec.motion(a);
            const bool firing=(view.firingMask & (1<<i))!=0;
            if (view.piston) piston(scale(translate(base,vec3(0,mm(m.wrist),0)),vec3(pistonR/47.75f,1,pistonR/47.75f)),firing);
            if (view.rod) connectingRod(translate(base,vec3(mm(m.pinX),mm(m.pinY),0))*
                                      turn(static_cast<float>(std::asin(m.pinX/(spec.rod*.001)))));
            if (view.crank) throwAndWeb(base*turn(static_cast<float>(-a*vr::rad)));
            if (view.valves) head(base,a,side,firing);
            if (view.sleeve>0) {
                part(Shape::sleeve,base,{0,deck-75,0},{pistonR*1.037f,150,pistonR*1.037f},
                     {.55f,.74f,.90f,view.sleeve});
                part(Shape::block,base,{0,deck-75,0},{pistonR*1.13f,150,pistonR*1.13f},{.32f,.52f,.66f,view.sleeve});
            }
            if (view.plumbing) {
                link(base,{side*32,deck+18,0},{side*88,deck+34,0},16,steel);
                link(base,{-side*34,deck+18,0},{-side*76,deck+18,0},16,iron);
                link(base,{-side*76,deck+18,0},{-side*112,deck-35,0},16,iron);
            }
            if (i<spec.banks()) {
                casing(bank,side,i);
                if(view.timing && spec.model!=1)
                    drive(translate(bank,vec3(0,0,nose+13.f*i)),angle);
                if(view.timing && spec.model==1 && i==0) {
                    const vec3 hub{0,104.65f,nose};
                    shaft(Shape::disc,root,hub,24,10,bronze);
                    shaft(Shape::disc,root,{0,0,nose},12,10,bronze);
                    shaft(Shape::bolt,translate(root,hub)*turn(-angle*.5f),{0,13,6},5,4,iron);
                    for(float edge:{-1.f,1.f}) link(root,{edge*11,0,nose},hub+vec3(edge*22,0,0),3,iron);
                }
            }
        }
        if(view.plumbing && spec.induction) {
            const int count=spec.induction==1?2:spec.induction==2?4:1;
            for(int k=0;k<count;++k) {
                auto center=translate(root,vec3(count==1?0.f:(k%2?1.f:-1.f)*245.f,
                    count==1?325.f:89.f,k<2?90.f:-90.f));
                shaft(Shape::tube,center,{},63,75,steel);
                shaft(Shape::rim,center,{0,0,40},43,10,iron);
                shaft(Shape::disc,center,{},12,85,bronze);
                for(int blade=0;blade<8;++blade)
                    part(Shape::box,center*turn(view.rotorAngle+blade*pi/4),{0,21,32},{4,26,19},silver);
                link(center,{0,42,0},{0,42,-95},18,iron);
            }
        }
        if (view.crank) {
            const auto rotor=root*turn(-angle);
            for (float z=-span/2;z<=span/2+.1f;z+=spec.model==3?51.f:float(spec.pitch())) {
                shaft(Shape::disc,rotor,{0,0,z},30,spec.model==3?14.f:float(spec.pitch())-69,steel);
                shaft(Shape::disc,rotor,{0,0,z},31,spec.model==3?9.f:17.f,bronze);
            }
            shaft(Shape::disc,rotor,{0,0,nose+12},10,90,steel);
            shaft(Shape::disc,rotor,{0,0,nose+44},52,14,iron);
            shaft(Shape::rim,rotor,{0,0,nose+44},54,20,steel);
            shaft(Shape::bolt,rotor,{0,0,nose+55},15,12,bronze);
            for (int j=0;j<8;++j)
                shaft(Shape::bolt,rotor*turn(j*pi/4),{0,34,nose+52},5,5,silver);
            shaft(Shape::disc,rotor,{0,0,-nose-2},88,24,iron);
            shaft(Shape::disc,rotor,{0,0,-nose+21},22,37,steel);
            shaft(Shape::rim,rotor,{0,0,-nose-2},92,26,steel);
        }
        if (view.sleeve>0)
            part(Shape::cover,root,{0,0,0},{172,179,span+30},{.29f,.39f,.50f,view.sleeve});
    }
};
}

void assemble(const View& v,Batches& out) {
    for (auto& batch : out) batch.clear();
    Builder{out,v}.build();
}
}
