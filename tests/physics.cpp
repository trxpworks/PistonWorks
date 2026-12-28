#include "physics/Bench.h"
#include "audio/Synth.h"
#include <iostream>
#include <utility>

using namespace pw;
using namespace std::chrono_literals;
#define CHECK(x) do { if (!(x)) throw std::runtime_error("Failed " #x); } while(false)

namespace {
void near(double actual,double reference,double tolerance) {
    if (!std::isfinite(actual) || std::abs(actual-reference)>tolerance) {
        std::cerr<<"Observed "<<actual<<" expected "<<reference<<" +/- "<<tolerance<<'\n';
        throw std::runtime_error("outside tolerance");
    }
}
void start(Simulation& s, double rpm) {
    s.holdSpeed(rpm);
    s.advance({},Command::ignition);
    s.advance({},Action{Command::throttle,1});
    s.advance({},Command::starter);
    for(int j=0;j<20;++j)s.advance(100ms);
}
void mechanism(const Build& b) {
    near(b.volume(),std::array{3.799,7.011,6.498,7.993}[b.model],.01);
    near(b.motion(180).volume/b.motion(0).volume,b.compression,1e-10);
    for(int i=0;i<b.count();++i) {
        const int id=b.order[i]-1;
        near(b.phase(i*720./b.count(),id),0,1e-9);
        for(int j=0;j<i;++j)CHECK(b.station(id)!=b.station(b.order[j]-1));
    }
    for(int deg=0;deg<720;++deg) {
        const auto m=b.motion(deg);
        near(std::hypot(m.pinX,m.wrist-m.pinY),b.rod*.001,1e-10);
        const auto diff=(b.motion(deg+.01).volume-b.motion(deg-.01).volume)/(.02*vr::rad);
        near(m.dVdTheta,diff,1e-10);
        CHECK(m.displacement*1000+3>std::max(b.valveLift(deg,true),b.valveLift(deg,false)));
    }
    near(b.valveLift(450+b.cam,true),b.lift,1e-9);
    near(b.valveLift(270,false),b.lift,1e-9);
}
void timing(const Build& b) {
    Simulation s(b);
    start(s,3000);
    std::array<double,16> ignition{};
    int slot=-1, paired=0, breaths=0;
    double last=0;
    for(int chunk=0;chunk<5;++chunk) {
        const auto events=s.advance(10ms);
        for(size_t i=0;i<events.intakeCount;++i) {
            const auto& e=events.intake[i];
            CHECK(e.joules>0 && std::isfinite(e.joules));
            near(e.rpm,3000.,.01);
            if(const auto t=ignition[e.cylinder-1]) {
                near(e.seconds-t,(554.+b.advance+b.cam)/18000.,1e-9);
                ++breaths;
            }
        }
        // Each cylinder's spark and opening are separated by >10 ms at 3000.
        for(size_t i=0;i<events.exhaustCount;++i) {
            const auto& e=events.exhaust[i];
            CHECK(e.joules>0 && std::isfinite(e.joules));
            CHECK(e.burnJ>0 && std::isfinite(e.burnJ));
            CHECK(e.pressurePa>vr::ambient && e.gasKg>0);
            if(const auto t=ignition[e.cylinder-1]) {
                near(e.seconds-t,(194.+b.advance)/18000.,1e-9);
                ++paired;
            }
        }
        for(size_t i=0;i<events.count;++i) {
            const auto& e=events.pulses[i];
            if(slot<0)slot=static_cast<int>(std::find(b.order.begin(),b.order.end(),e.cylinder)-b.order.begin());
            CHECK(slot<b.count() && e.cylinder==b.order[slot]);
            if(last)near(e.seconds-last,.04/b.count(),1e-9);
            ignition[e.cylinder-1]=last=e.seconds;
            slot=(slot+1)%b.count();
        }
    }
    CHECK(paired>=b.count()-1);
    CHECK(breaths>=b.count()/3);
}
void overrun() {
    Simulation s(preset(0));
    start(s,3000);
    s.advance({},Action{Command::throttle,0});
    CHECK(s.advance(80ms).count>0);
    s.advance(40ms);
    const auto fuel=s.fuelKg();
    const auto coast=s.advance(100ms);
    CHECK(coast.count==0 && coast.exhaustCount==15 && coast.intakeCount==15);
    CHECK(s.fuelKg()==fuel && !s.read().limiting && s.read().ignition);
    for(size_t i=0;i<coast.exhaustCount;++i)
        CHECK(coast.exhaust[i].burnJ==0 && coast.exhaust[i].gasKg>0);
    s.holdSpeed(1700);
    CHECK(s.advance(100ms).count==0);
    s.advance({},Action{Command::throttle,.12});
    CHECK(s.advance(25ms).count>0 && s.fuelKg()>fuel);
    s.holdSpeed(3000);
    s.advance({},Action{Command::throttle,0});
    s.advance(100ms);
    CHECK(s.advance(50ms).count==0);
    s.holdSpeed(1400);
    CHECK(s.advance(50ms).count>0);
    s.holdSpeed(1700);
    CHECK(s.advance(100ms).count>0);
    CHECK(s.advance(100ms).count>0);
}
void gasExchange() {
    const auto b=preset(0);
    ExhaustGas gas;
    gas.configure(b);
    gas.open({0,0,1,100,3000,1500,.001f,250000.f});
    double mass=.001;
    int flowing=0,arrival=-1;
    double neighbor=0,peak=0,late=0;
    for(int j=0;j<6000;++j){
        const auto outlet=gas.step(.375f,1); // 3,000 rpm
        const auto r=gas.read(0);
        CHECK(r.massKg>0 && r.volume>0 && r.lift>=0 && r.lift<=1);
        CHECK(std::isfinite(r.pressurePa) && std::isfinite(outlet[0].pressurePa));
        mass-=r.flowKgPerSecond/48000.;
        near(r.massKg,mass,2e-9);
        if(r.flowKgPerSecond>1e-4f)++flowing;
        if(j>=480)CHECK(!r.flowKgPerSecond && !r.lift);
        neighbor=std::max(neighbor,std::abs(gas.read(2).pressurePa-vr::ambient));
        CHECK(!gas.read(2).flowKgPerSecond && !outlet[1].pressurePa);
        const double pressure=std::abs(outlet[0].pressurePa);
        if(pressure>0 && arrival<0)arrival=j;
        peak=std::max(peak,pressure);
        if(j>5000)late=std::max(late,pressure);
    }
    CHECK(flowing>100 && mass<.001 && neighbor>100);
    CHECK(arrival>gas.tailSamples() && arrival<gas.tailSamples()+128);
    CHECK(peak>100 && late<.01*peak);
    gas.open({0,0,1,-20,3000,0,.0004f,60000.f});
    for(int i=0;i<30;++i)gas.step(.375f,1);
    CHECK(gas.read(0).flowKgPerSecond<0 && gas.read(0).massKg>.0004f);

    // Motored cycles transport mass after ignition cut, without extra sparks.
    Simulation engine(b);
    start(engine,3000);
    engine.advance({},Command::ignition);
    engine.advance(100ms);
    const auto pumped=engine.advance(100ms);
    CHECK(!pumped.count && pumped.exhaustCount==15 && pumped.motionCount==100);
    for(size_t j=0;j<pumped.exhaustCount;++j){
        const auto& e=pumped.exhaust[j];
        CHECK(!e.burnJ && e.pressurePa>0 && e.gasKg>0);
    }
}
void convolution(){
    for(int m=0;m<4;++m)for(int k=0;k<2;++k){
        ImpulseResponse ir;
        ir.design(preset(m),k);
        double sum=0;
        for(int j=0;j<ir.taps*2;++j){
            const float y=ir.filter(j==0?1.f:0.f);
            near(y,j<ir.taps?ir.kernel[j]:0.,1e-7);
            sum+=y;
        }
        near(sum,1.,1e-5);
    }
}
void acoustics() {
    Snapshot state;
    state.tick=100;
    state.rpm=3000;
    Mix mix;
    mix.intake=mix.mechanical=mix.whine=0;
    mix.volume=1;
    EventBatch e;
    e.count=1;
    e.pulses[0]={1,.001,1,1000};
    std::array<short,9600> pcm{};
    Synth synth;
    synth.render(pcm.data(),4800,state,e,0,mix);
    for(auto sample:pcm)CHECK(sample==0);
    e.exhaustCount=1;
    e.exhaust[0]={2,.002,1,250};
    auto pulse=[&](double length,double attenuation){
        Synth path;
        state.build.pipe=length;
        state.build.muffler=attenuation;
        path.render(pcm.data(),4800,state,e,0,mix);
        int first=-1;
        double energy=0;
        for(int j=0;j<4800;++j){
            if(first<0 && pcm[2*j])first=j;
            energy+=double(pcm[2*j])*pcm[2*j];
        }
        CHECK(first>=96 && energy>0);
        return std::pair{first,energy};
    };
    auto shortPipe=pulse(.6,0);
    auto longPipe=pulse(2.6,0);
    near(longPipe.first-shortPipe.first,2.*Synth::rate/490,1);
    CHECK(pulse(.6,1).second<shortPipe.second);
    // Equal pressure at opening must not silence a fired cylinder. Gas
    // displacement still produces a pulse even without a pressure front.
    e.exhaust[0]={2,.002,1,0,820,183};
    CHECK(pulse(1.65,.48).second>0);
    // A silenced mixer must stay quiet even while all event paths are active.
    mix.exhaust=0;
    e.intakeCount=1;
    e.intake[0]={3,.003,1,1,820};
    synth.render(pcm.data(),4800,state,e,0,mix);
    for(auto sample:pcm)CHECK(sample==0);
}
void induction() {
    Build turbo;
    auto pressure=[&](Build b) {
        Simulation s(b);
        start(s,4500);
        const double full=s.read().boost;
        if(!b.induction)CHECK(s.read().turbine==0);
        s.advance({},Action{Command::throttle,0});
        s.advance(100ms);
        near(s.read().boost,full*std::pow(.975,100),1e-9);
        s.advance(100ms);
        CHECK(s.read().boost<.01);
        return full;
    };
    near(pressure(turbo),turbo.boost,.02);
    turbo.induction=0;
    near(pressure(turbo),0,1e-10);
    turbo.induction=3;
    near(pressure(turbo),turbo.boost,.02);
    turbo.induction=1;
    turbo.boostMap.fill(.5);
    near(pressure(turbo),turbo.boost*.5,.02);
}
enum class Run { steady, accelerating, lift };
void cadence(Run run) {
    std::vector<short> baseline;
    for(int fps:{15,30,60,144}) {
        Simulation s;
        if(run==Run::accelerating){
            s.advance({},Command::ignition);
            s.advance({},Command::starter);
            s.advance({},Action{Command::throttle,.5});
        } else {
            start(s,3000);
            if(run==Run::lift) {
                s.holdSpeed(0);
                s.advance({},Action{Command::throttle,0});
            }
        }
        SampleClock clock;
        clock.tick=s.read().tick;
        Synth synth;
        Mix mix;
        if(run==Run::steady)mix.intake=mix.mechanical=mix.whine=0;
        std::vector<short> pcm(Synth::rate*2);
        int total=0;
        for(int frame=0;frame<fps;++frame) {
            const auto elapsed=1'000'000'000ns*(frame+1)/fps-1'000'000'000ns*frame/fps;
            const double previous=clock.tick*.001;
            const auto events=s.advance(elapsed);
            const int n=clock.advance(s.read(),std::chrono::duration<double>(elapsed).count());
            CHECK(total+n<=Synth::rate);
            synth.render(pcm.data()+2*total,n,s.read(),events,previous,mix);
            total+=n;
        }
        CHECK(total==Synth::rate);
        if(run==Run::accelerating)CHECK(s.read().rpm>1500);
        if(run==Run::lift)CHECK(s.read().rpm<3000);
        if(baseline.empty())baseline=pcm;
        CHECK(pcm==baseline);
        s.advance({},Command::toggle);
        CHECK(clock.advance(s.read(),.1)==4800);
        s.advance({},Command::quarter);
        s.advance({},Command::toggle);
        s.advance(100ms);
        CHECK(clock.advance(s.read(),.1)==4800);
    }
}
void idleVariation(const Build& b) {
    Simulation engine(b);
    engine.advance({},Command::ignition);
    engine.advance({},Command::starter);
    CHECK(engine.advance(50ms).count==0);
    for(int i=0;i<25;++i)engine.advance(100ms);
    // Check the same cylinder on successive cycles, independent of audio noise.
    double low=1e6,high=0;
    for(int j=0;j<20;++j) {
        const auto batch=engine.advance(100ms);
        CHECK(std::abs(engine.read().rpm-b.idle)<100);
        for(size_t i=0;i<batch.count;++i) {
            const auto& e=batch.pulses[i];
            if(e.cylinder==1) {
                low=std::min(low,e.joules);
                high=std::max(high,e.joules);
            }
        }
    }
    CHECK(low>0 && high>1.02*low && high<1.6*low);
}
void highSpeed() {
    auto b=preset(3);
    b.limit=9500;
    b.boost=2;
    b.pipe=.45;
    b.diameter=40;
    b.muffler=0;
    Simulation s(b);
    start(s,9499);
    Mix loud;
    loud.volume=loud.exhaust=loud.whine=loud.intake=loud.mechanical=1;
    Synth synth;
    std::array<short,9600> pcm{};
    int peak=0;
    for(int i=0;i<10;++i){
        const auto t=s.read().tick*.001;
        const auto events=s.advance(100ms);
        CHECK(events.count>=126 && events.count<=127);
        CHECK(events.exhaustCount>=126 && events.exhaustCount<=127);
        CHECK(events.intakeCount>=126 && events.intakeCount<=127);
        synth.render(pcm.data(),4800,s.read(),events,t,loud);
        for(short x:pcm)peak=std::max(peak,std::abs(int(x)));
    }
    std::cout<<"W16 at 9499 rpm, peak PCM "<<peak<<'\n';
    CHECK(peak>1000 && peak<30000);
}
void vehicle() {
    RoadTest road;
    double baseline=0;
    for(int fps:{15,30,60,144}) {
        road.launch(preset(0));
        bool spun=false;
        for(int i=0;i<6*fps;++i){
            road.update(1./fps,1,0);
            spun|=road.car.slip>.05;
            CHECK(std::abs(road.car.acceleration)<9.81*(road.car.grip+.1));
        }
        CHECK(spun && road.car.gear>=2 && road.car.km100>2);
        CHECK(road.road.read().tick==8000);
        if(fps==15)baseline=road.car.distance;
        near(road.car.distance,baseline,1e-9);
    }
    auto& car=road.car;
    road.driving=false;
    road.update(.1,1,0);
    near(car.distance,baseline,1e-9);
    road.driving=true;
    car.automatic=false;
    car.change(0);
    CHECK(car.gear==0);
    for(int i=0;i<80;++i)road.update(.1,0,1);
    near(car.velocity,0,1e-8);
    near(car.wheelSpeed,0,1e-8);
    CHECK(road.road.read().rpm>650);
    car.clutch=0;
    car.change(1);
    for(int i=0;i<5;++i)road.update(.1,.35,0);
    near(car.velocity,0,1e-8);
    CHECK(road.road.read().rpm>1000);
    car.change(-1);
    car.clutch=.12;
    for(int i=0;i<6;++i)road.update(.1,.5,0);
    std::cout<<"Gear "<<car.gear<<" speed "<<car.velocity<<" rpm "<<road.road.read().rpm<<'\n';
    CHECK(car.velocity<-.5);
    std::cout<<"6 s distance "<<baseline<<" m, four render rates; brakes, clutch and reverse passed\n";
}
void liveGearbox() {
    for(int model=0;model<4;++model) {
        Simulation engine(preset(model));
        const auto& s=engine.read();
        auto send=[&](Action a){engine.advance({},a);};
        send(Command::upshift);
        CHECK(s.gear==0);
        send(Command::ignition);
        send(Command::starter);
        for(int i=0;i<20;++i)engine.advance(100ms);
        CHECK(s.gear==0 && s.kmh==0 && s.rpm>600);
        send(Command::upshift);
        send(Action{Command::throttle,1});
        const auto cut=engine.advance(100ms);
        CHECK(s.shifting && s.gear==1 && cut.motionCount==100 && cut.motion.back().throttle==0);
        for(int i=0;i<17;++i)engine.advance(100ms);
        CHECK(s.kmh>12 && s.rpm>1300 && s.gear==1 && !s.shifting);
        const double first=s.rpm;
        send(Command::upshift);
        send(Command::toggle);
        const auto paused=s.tick;
        engine.advance(100ms);
        CHECK(s.tick==paused && s.shifting);
        send(Command::toggle);
        engine.advance(100ms);
        const auto trace=engine.advance(100ms);
        CHECK(s.gear==2 && trace.motion.front().throttle==0 && trace.motion.back().throttle==1);
        CHECK(trace.exhaustCount>0 && !s.shifting && s.ignition);
        std::cout<<"Live gearbox model "<<model<<" first "<<first<<" second "<<s.rpm
                 <<" rpm at "<<s.kmh<<" km/h\n";
        if(model==0)CHECK(s.rpm<first);
        for(int i=0;i<35;++i)engine.advance(100ms);
        send(Command::downshift);
        CHECK(s.gear==2 && s.blockedGear==1);
        send(Command::neutral);
        CHECK(!s.gear && !s.shifting && !s.blockedGear && !s.load && s.kmh>0);
        send(Action{Command::throttle,0});
        send(Action{Command::brake,1});
        for(int i=0;i<60;++i)engine.advance(100ms);
        CHECK(std::abs(s.kmh)<.01 && s.rpm>500);
        send(Action{Command::brake,0});
        for(int i=1;i<=6;++i) {
            send(Command::upshift);
            engine.advance(100ms);
            engine.advance(50ms);
            CHECK(s.gear==i && s.rpm>500);
        }
        send(Command::upshift);
        CHECK(s.gear==6);
        send(Command::downshift);
        CHECK(s.gear==5);
        send(Command::ignition);
        CHECK(!s.gear && !s.load);
        send(Command::reset);
        CHECK(!s.gear && !s.kmh && !s.braking);
    }
}
void studioChecks() {
    for(int m:{1,0,2}){
        const auto b=studioPreset(m);
        b.validate();
        if(m!=0)for(int d=0;d<720;++d)for(int i=0;i<b.count();i+=2){
            const double left=(b.phase(d,i)-b.bank(i))*vr::rad;
            const double right=(b.phase(d,i+1)-b.bank(i+1))*vr::rad;
            near(std::cos(left),std::cos(right),1.e-10);
            near(std::sin(left),std::sin(right),1.e-10);
        }
        if(b.street())CHECK(b.valveLift(360,false)>0 && b.valveLift(360,true)>0);
        Simulation s(b);
        start(s,3000);
        int banks[2]{};
        for(int j=0;j<10;++j){
            auto e=s.advance(100ms);
            for(size_t k=0;k<e.count;++k)++banks[b.row(e.pulses[k].cylinder-1)];
        }
        CHECK(banks[0]==b.count()*25/2 && banks[0]==banks[1]);
        Simulation road(b);
        road.advance({},Command::ignition);
        road.advance({},Command::starter);
        double lo=2000,hi=0;
        for(int i=0;i<400;++i){
            auto e=road.advance(10ms);
            if(i>=200){lo=std::min(lo,road.read().rpm);hi=std::max(hi,road.read().rpm);}
            for(size_t j=0;j<e.exhaustCount;++j)CHECK(!e.exhaust[j].afterburnJ);
        }
        CHECK(lo>500 && hi<1300);
        road.advance({},Command::upshift);
        road.advance({},Action{Command::throttle,1});
        for(int j=0;j<20;++j)road.advance(100ms);
        CHECK(road.read().kmh>15);
        road.advance({},Command::upshift);
        for(int j=0;j<15;++j)road.advance(100ms);
        CHECK(road.read().gear==2 && road.read().rpm>2000);
        road.advance({},Action{Command::throttle,0});
        double energy=0;
        for(int j=0;j<10;++j){
            auto e=road.advance(100ms);
            for(size_t k=0;k<e.exhaustCount;++k)energy+=e.exhaust[k].afterburnJ;
        }
        std::cout<<b.name()<<" idle "<<lo<<" to "<<hi<<" bank events "<<banks[0]
                 <<" lift J "<<energy<<" exhaust "<<road.read().exhaust<<'\n';
        CHECK(energy>0 && energy<=260);
        road.advance({},Command::neutral);
        for(int j=0;j<55;++j)road.advance(100ms);
        CHECK(road.read().rpm>500 && road.read().rpm<1300);
        Dyno sweep;
        sweep.start(b);
        while(sweep.running)sweep.step();
        if(b.svj())std::cout<<"SVJ 6750 Nm "<<sweep.torque.at(23)<<" 8500 hp "<<sweep.power.at(30)<<'\n';
        std::cout<<"Studio peak hp "<<*std::max_element(sweep.power.begin(),sweep.power.end())
                 <<" peak Nm "<<*std::max_element(sweep.torque.begin(),sweep.torque.end())<<'\n';
    }
}
void thermal() {
    Build b=preset(3);
    b.damage=true;
    Simulation s(b);
    start(s,6500);
    for(int i=0;i<750;++i)s.advance(100ms);
    const auto& heat=s.read();
    std::cout<<"W16 77 s load "<<heat.block<<" C block, "<<heat.coolant<<" C coolant, "
             <<heat.exhaust<<" C exhaust, "<<heat.turboTemp<<" C turbine, wear "<<heat.wear<<'\n';
    CHECK(heat.coolant>85 && heat.coolant<115 && heat.block>heat.coolant);
    CHECK(!heat.failure && heat.wear==0);
    double hot=heat.block;
    s.holdSpeed(0);
    s.advance({},Command::ignition);
    for(int i=0;i<200;++i)s.advance(100ms);
    CHECK(heat.block<hot && heat.rpm==0 && heat.oilPressure==0);
    b.cooling=.25;
    Simulation restricted(b);
    start(restricted,6500);
    for(int i=0;i<750 && !restricted.read().failure;++i)restricted.advance(100ms);
    std::cout<<"Reduced cooling "<<restricted.read().coolant<<" C, wear "<<restricted.read().wear<<'\n';
    CHECK(restricted.read().wear>0);
    restricted.advance({},Command::reset);
    CHECK(!restricted.read().failure && restricted.read().wear==0);
}
}

int main() try {
    for(int m=0;m<4;++m) {
        auto b=preset(m);
        idleVariation(b);
        mechanism(b);
        timing(b);
        b.cam=18;
        b.lift=13;
        b.advance=6;
        std::swap(b.order[0],b.order[2]);
        mechanism(b);
        timing(b);
    }
    overrun();
    gasExchange();
    convolution();
    acoustics();
    cadence(Run::steady);
    cadence(Run::accelerating);
    cadence(Run::lift);
    induction();
    highSpeed();
    vehicle();
    liveGearbox();
    studioChecks();
    thermal();
    std::cout<<"Physics checks passed\n";
} catch(const std::exception& e) { std::cerr<<e.what()<<'\n';return 1; }
