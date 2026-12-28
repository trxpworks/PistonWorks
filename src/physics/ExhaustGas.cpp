#include "physics/ExhaustGas.h"
#include <cassert>

namespace pw {
namespace {
constexpr float ambient=static_cast<float>(vr::ambient);
constexpr float gamma=1.33f;
constexpr float soundSpeed=490.f;
constexpr float referenceDensity=gamma*ambient/(soundSpeed*soundSpeed);
constexpr float area(float diameter) {
    return .78539816f*diameter*diameter;
}
}

void ExhaustGas::configure(const Build& b) {
    count=b.count();
    const bool turbo=b.induction==1||b.induction==2;
    const float portDiameter=static_cast<float>(b.valve*.001)*(b.model==1?1.16f:1.36f);
    runnerArea=area(portDiameter);
    exitArea=area(static_cast<float>(b.diameter*.001));
    impedance=soundSpeed/runnerArea; // Pa per kg/s for an outgoing plane wave
    junction=2.f/(exitArea+runnerArea*count*.5f);
    tailDelay=static_cast<int>(std::lround(rate*b.pipe/soundSpeed));
    assert(tailDelay>0 && tailDelay<512);
    returnGain=.72f-.42f*static_cast<float>(b.muffler);
    transmission=turbo?.74f:.94f;
    endLoss=.46f-.31f*static_cast<float>(b.muffler);
    for(int i=0;i<count;++i){
        auto& r=runners[i];
        r.side=b.bank(i)<0;
        const double station=(b.station(i)-b.station(count-1))*.001;
        const double path=b.model==3?.24+.52*std::fmod(station,.408):
                          b.model==2?.36+.24*station:b.model==1?.32+.84*station:.22+.52*station;
        r.delay=static_cast<int>(std::lround(rate*path/soundSpeed));
        assert(r.delay>0 && r.delay<128);
    }
    const double valves=b.model==1?1.:2.;
    duration=static_cast<int>(b.closes(false)-b.opens(false));
    for(int d=0;d<=duration;++d){
        const double angle=b.opens(false)+d;
        const double curtain=valves*vr::pi*b.valve*b.valveLift(angle,false)*1.e-6;
        geometry[d]={static_cast<float>(b.motion(angle).volume),
                     std::min(runnerArea,.72f*static_cast<float>(curtain))};
    }
}

void ExhaustGas::open(const Pulse& event) {
    assert(event.cylinder>=1 && event.cylinder<=count);
    auto& r=runners[event.cylinder-1];
    r.angle=0;
    r.state.volume=geometry[0].volume;
    const float pressure=event.pressurePa>0?event.pressurePa:
        std::max(1000.f,ambient+static_cast<float>(event.joules)/r.state.volume);
    r.pv=pressure*r.state.volume;
    r.state.massKg=event.gasKg>0?event.gasKg:r.pv/(287.f*730.f);
    // Unfired chambers still pump, with less energy at the outlet.
    r.energy=event.burnJ>0?1.f:.22f;
}

float ExhaustGas::valveFlow(Runner& r,float incoming,float degrees,float dt) const {
    auto& state=r.state;
    if(r.angle>=duration || dt<=0) {state.lift=0;return 0;}
    r.angle=std::min(float(duration),r.angle+degrees);
    const int i=std::min(duration-1,static_cast<int>(r.angle));
    const float t=r.angle-i;
    const auto a=geometry[i],b=geometry[i+1];
    const float nextVolume=a.volume+t*(b.volume-a.volume);
    const float opening=a.curtain+t*(b.curtain-a.curtain);
    state.lift=opening/runnerArea;
    // First law for a moving boundary. Compression work before valve flow.
    r.pv*=1+(gamma-1)*(state.volume/nextVolume-1);
    state.volume=nextVolume;
    const float pressure=r.pv/nextVolume;
    const float delta=pressure-std::max(1000.f,ambient+2*incoming);
    const float density=delta>=0?state.massKg/nextVolume:referenceDensity;
    const float rt=delta>=0?r.pv/state.massKg:ambient/referenceDensity;
    // Solve the orifice and pipe load together. The pressure driving the
    // flow falls by Z*q, including both the runner and chamber compliance.
    // q^2 = 2*rho*A^2*(|delta|-Z*|q|). Use the stable positive root.
    const float z=impedance+dt*gamma*rt/nextVolume;
    const float k=2*density*opening*opening;
    const float drive=std::abs(delta);
    const float root=std::sqrt(k*k*z*z+4*k*drive);
    const float magnitude=2*k*drive/(root+k*z+1.e-20f);
    // Sonic limit for the upstream gas. Bound outgoing mass on a coarse step.
    const float sonic=.67f*opening*density*std::sqrt(rt);
    float q=std::copysign(std::min(sonic,magnitude),delta);
    q=std::min(q,.45f*state.massKg/dt);
    const float dm=q*dt;
    state.massKg-=dm;
    r.pv-=gamma*rt*dm;
    return q;
}

std::array<ExhaustGas::Outlet,2> ExhaustGas::step(float degrees,float timeScale) {
    const float dt=timeScale/rate;
    const unsigned head=cursor&127,tail=cursor&511;
    float arrivals[2]{},jets[2]{};
    for(int i=0;i<count;++i) {
        auto& r=runners[i];
        const unsigned from=(head-r.delay)&127;
        const float wave=r.backward[from];
        r.returnLoss+=.64f*(wave-r.returnLoss);
        const float incoming=.91f*r.returnLoss;
        const float flow=valveFlow(r,incoming,degrees,dt);
        r.state.flowKgPerSecond=flow;
        r.state.pressurePa=ambient+2*incoming+impedance*flow;
        const float outgoing=incoming+impedance*flow;
        r.loss+=.68f*(outgoing-r.loss);
        r.forward[head]=.96f*r.loss;
        r.arrival=r.forward[from];
        arrivals[r.side]+=runnerArea*r.arrival;
        r.jet[head]=std::abs(flow)*r.energy;
        jets[r.side]+=r.jet[from];
    }
    std::array<Outlet,2> out{};
    float collector[2]{};
    for(int k=0;k<2;++k){
        auto& p=tails[k];
        const unsigned from=(tail-tailDelay)&511;
        const float back=transmission*p.backward[from];
        // Common pressure, zero net mass flow at a lossless junction.
        collector[k]=junction*(arrivals[k]+exitArea*back);
        p.port+=.51f*(collector[k]-back-p.port);
        p.forward[tail]=transmission*p.port;
        const float incident=p.forward[from];
        p.reflected+=endLoss*(incident-p.reflected);
        p.backward[tail]=-returnGain*p.reflected;
        const float velocity=(incident-p.backward[tail])/(referenceDensity*soundSpeed);
        p.jet[tail]=jets[k];
        p.flowNoise+=.014f*(p.jet[from]-p.flowNoise);
        out[k]={incident+p.backward[tail],.5f*referenceDensity*velocity*std::abs(velocity),p.flowNoise};
    }
    for(int i=0;i<count;++i){
        auto& r=runners[i];
        r.backward[head]=collector[r.side]-r.arrival;
    }
    ++cursor;
    return out;
}
}
