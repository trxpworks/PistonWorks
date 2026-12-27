#include "physics/Simulation.h"
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace pw;
using namespace std::chrono_literals;
#define CHECK(x) do { if (!(x)) throw std::runtime_error(#x); } while(false)

static void mechanics() {
    CHECK(std::abs(vr::swept*6e6-3799)<2);
    const auto tdc = vr::motion(0), bdc = vr::motion(180);
    CHECK(std::abs(bdc.displacement-vr::stroke)<1e-10);
    CHECK(std::abs(bdc.volume/tdc.volume-9)<1e-10);
    for (int angle=0;angle<720;++angle) {
        auto m = vr::motion(angle);
        CHECK(std::abs(std::hypot(m.pinX,m.wrist-m.pinY)-vr::rod)<1e-10);
        CHECK(std::abs(vr::motion(angle+360).volume-m.volume)<1e-10);
        const double slope = (vr::motion(angle+.01).volume-vr::motion(angle-.01).volume)/(.02*vr::rad);
        CHECK(std::abs(slope-m.dVdTheta)<1e-10);
        CHECK(m.displacement>=-1e-10 && m.displacement<vr::stroke+1e-10);
        CHECK(vr::lift(angle,true)*vr::lift(angle,false)==0);
        // Crown must clear the simplified valve faces at all crank angles.
        CHECK(m.displacement+.003 > std::max(vr::lift(angle,true),vr::lift(angle,false)));
    }
    CHECK(vr::lift(450,true)==vr::liftMax && vr::lift(270,false)==vr::liftMax);
    for (int i=0;i<6;++i) CHECK(vr::phase(i*120.,vr::order[i]-1)==0);
}

static void runFor(Simulation& s,int milliseconds) {
    while (milliseconds>0) {
        int dt = std::min(milliseconds,100);
        s.advance(std::chrono::milliseconds(dt));
        milliseconds -= dt;
    }
}

int main() try {
    mechanics();
    Simulation sim;
    sim.advance({},Command::starter);
    for (int i=0;i<40;++i) CHECK(sim.advance(100ms).count==0);
    CHECK(!sim.snapshot().starter && sim.snapshot().rpm==0);
    sim.advance({},Command::reset);
    sim.advance({},Command::ignition);
    CHECK(sim.advance(100ms).count==0 && sim.snapshot().rpm==0);
    sim.advance({},Command::starter);
    int last=0, count=0;
    double lastTime=0, peak=0;
    bool compression=false, expansion=false;
    for (int i=0;i<5500;++i) {
        const auto events = sim.advance(1ms);
        auto s = sim.snapshot();
        for (size_t j=0;j<events.count;++j) {
            const auto& e = events.pulses[j];
            CHECK(e.seconds>lastTime && e.seconds<=s.tick*.001+1e-10 && e.joules>0);
            CHECK(!last || e.cylinder==last%6+1);
            ++count;
            last=e.cylinder;
            lastTime=e.seconds;
        }
        for (int id=0;id<6;++id) {
            auto& c = s.cylinders[id];
            CHECK(c.pressure>0 && c.pressure<2e7 && c.temperature>0 && std::isfinite(c.temperature));
            const auto angle = vr::phase(s.angle,id);
            if (angle>690 && angle<706 && c.pressure>s.manifold*3) compression=true;
            if (angle>15 && angle<60 && c.pressure>vr::ambient*4) expansion=true;
            peak = std::max(peak,c.pressure);
        }
    }
    auto idle = sim.snapshot();
    std::cout << "Idle " << idle.rpm << " rpm, sparks " << count << ", peak " << peak/1e5 << " bar\n";
    CHECK(!idle.starter && idle.rpm>740 && idle.rpm<930 && count>140 && compression && expansion);
    sim.advance({},Action{Command::throttle,1});
    bool limited=false;
    double maxRpm=0;
    for (int i=0;i<3000;++i) {
        sim.advance(1ms);
        auto s = sim.snapshot();
        maxRpm = std::max(maxRpm,s.rpm);
        limited |= s.limiting;
    }
    std::cout << "Peak " << maxRpm << " rpm\n";
    CHECK(limited && maxRpm>=7000 && maxRpm<7350 && sim.snapshot().rpm>6500);
    sim.advance({},Action{Command::throttle,0});
    runFor(sim,9000);
    std::cout << "Coast to " << sim.snapshot().rpm << " rpm\n";
    CHECK(sim.snapshot().rpm>730 && sim.snapshot().rpm<980);
    sim.advance({},Action{Command::load,500});
    runFor(sim,1200);
    CHECK(sim.snapshot().stalled && sim.snapshot().rpm==0);
    sim.advance({},Action{Command::load,0});
    sim.advance({},Command::starter);
    runFor(sim,2000);
    CHECK(!sim.snapshot().stalled && sim.snapshot().rpm>700);
    sim.advance({},Command::ignition);
    for (int j=0;j<30;++j) CHECK(sim.advance(100ms).count==0);
    CHECK(sim.snapshot().rpm==0);
    sim.advance({},Action{Command::load,std::numeric_limits<double>::quiet_NaN()});
    CHECK(sim.snapshot().load==0);
    for (int a=0;a<720;a+=15) {
        Simulation start;
        start.advance({},Command::toggle);
        start.advance({},Action{Command::crank,static_cast<double>(a)});
        CHECK(start.snapshot().angle==a);
        start.advance({},Command::toggle);
        start.advance({},Command::ignition);
        start.advance({},Command::starter);
        runFor(start,1200);
        if (start.snapshot().rpm<600) std::cerr << "Start failed at " << a << " degrees\n";
        CHECK(start.snapshot().rpm>=600);
    }
    std::cout << "48 start angles, limiter, stall, restart and shutdown passed\n";
} catch (const std::exception& e) {
    std::cerr << "Failed: " << e.what() << '\n';
    return 1;
}
