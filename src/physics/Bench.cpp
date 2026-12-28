#include "physics/Bench.h"
#include <algorithm>
#include <fstream>
namespace pw {
using namespace std::chrono_literals;
void RoadTest::launch(const Build& b) {
    road=Simulation(b);
    road.advance({},Command::ignition);
    road.advance({},Command::starter);
    for(int i=0;i<20;++i)road.advance(100ms);
    car.reset();
    driving=true;
    carry=0;
}
void RoadTest::update(double seconds,double pedal,double brake) {
    if(!driving || !(seconds>0) || !std::isfinite(seconds))return;
    carry+=std::min(.1,seconds)*1000;
    const int steps=static_cast<int>(std::floor(carry+1e-9));
    carry-=steps;
    for(int i=0;i<steps;++i)car.step(road,pedal,brake);
}
void Dyno::start(Build b) {
    *this=Dyno{};
    engine=Simulation(b);
    engine.advance({},Command::ignition);
    engine.advance({},Action{Command::throttle,1});
    running=true;
}
void Dyno::step() {
    if(!running)return;
    const double target=1000.+rpm.size()*250.;
    if(target>=engine.read().build.limit-50 || engine.read().failure){ running=false; return; }
    engine.holdSpeed(target);
    engine.advance({},Command::starter);
    const int settle=rpm.empty()?20:3;
    for(int i=0;i<settle;++i)engine.advance(100ms);
    // Integrate actual shaft work over complete four-stroke cycles to the
    // nearest millisecond. The dashboard's smoothing lag must not enter CSV.
    const double cycles=std::round(target/300.);
    const int ms=static_cast<int>(std::round(cycles*120000./target));
    const double work=engine.workJ(), mass=engine.fuelKg();
    for(int t=0;t<ms;t+=100) engine.advance(std::chrono::milliseconds(std::min(ms-t,100)));
    if(engine.read().failure){running=false;return;}
    const double watts=(engine.workJ()-work)*1000/ms;
    rpm.push_back(static_cast<float>(target));
    torque.push_back(static_cast<float>(watts*30/(target*vr::pi)));
    power.push_back(static_cast<float>(watts/745.7));
    fuel.push_back(static_cast<float>((engine.fuelKg()-mass)*3600000/(.745*ms)));
}
void Dyno::save(const std::filesystem::path& path) const {
    std::ofstream out(path);
    out<<"rpm,torque_Nm,power_hp,fuel_L_per_h\n";
    for(size_t i=0;i<rpm.size();++i)out<<rpm[i]<<','<<torque[i]<<','<<power[i]<<','<<fuel[i]<<'\n';
    out.close();
    if(!out)throw std::runtime_error("Cannot write dyno CSV");
}
void Vehicle::reset() {
    axleDrive=velocity=distance=time=wheelTorque=wheelSpeed=slip=acceleration=shift=0;
    mph60=km100=km200=quarter=trap=peak=0;
    gear=1;
}
void Vehicle::change(int to) {
    // Selecting neutral can disconnect the driveline during an active shift.
    if(to>=-1 && to<=6 && gear!=to && (shift<=0 || to==0)) {
        gear=to;
        shift=shiftTime;
    }
}
void Vehicle::step(Simulation& engine,double pedal,double brake) {
    pedal=std::isfinite(pedal)?std::clamp(pedal,0.,1.):0.;
    engine.setBrake(couple(engine.read(),automatic));
    engine.advance({},Action{Command::throttle,shift>0?0.:pedal});
    engine.advance(1ms);
    roll(brake);
}

namespace {
constexpr double dt=.001;
constexpr double axle=5.; // Wheel and axle inertia, kg m^2.
}
double Vehicle::couple(const Snapshot& s,bool assist) {
    const double rpm=s.rpm;
    if(automatic && gear>0 && shift<=0) {
        if(rpm>s.build.limit*.93 && gear<6 && velocity/radius*ratios[gear-1]*finalDrive>rpm*.085)
            change(gear+1);
        else if(rpm<1850 && gear>1) change(gear-1);
    }
    const double ratio=(gear>0?ratios[gear-1]:gear==0?0:-3.2)*finalDrive;
    const double engage=assist?std::clamp((rpm-s.build.idle-130.)/1500.,0.,1.):clutch;
    const double delta=rpm*vr::pi/30-wheelSpeed*ratio;
    const double capacity=shift>0?0:engage*2400;
    // Solve the impulse that would synchronize both sides of the clutch.
    // Reverse power flow loses energy on its way back to the crank.
    const double transfer=ratio*(delta>=0?efficiency:1./efficiency);
    const double lock=delta/(dt*(1/s.build.inertia+ratio*transfer/axle));
    const double torque=ratio==0?0:std::clamp(lock,-capacity,capacity);
    axleDrive=torque*transfer;
    return torque;
}
void Vehicle::roll(double brake) {
    brake=std::isfinite(brake)?std::clamp(brake,0.,1.):0.;
    shift=std::max(0.,shift-dt);
    const double before=velocity;
    wheelSpeed+=dt*axleDrive/axle;
    velocity-=dt*.6125*drag*area*velocity*std::abs(velocity)/mass;
    velocity=std::copysign(std::max(0.,std::abs(velocity)-dt*9.81*rolling),velocity);
    // Request no-slip rolling, limited by grip. Unused angular momentum
    // stays in the wheels. Brake torque is bounded to avoid reversing them.
    const double traction=mass*9.81*grip;
    const double brakeDemand=brake*traction*radius;
    const double stop=(wheelSpeed*axle+velocity*mass*radius)/dt;
    const double braking=std::clamp(stop,-brakeDemand,brakeDemand);
    const double requested=(wheelSpeed*radius-velocity-dt*braking*radius/axle)
                            /(dt*(radius*radius/axle+1/mass));
    const double force=std::clamp(requested,-traction,traction);
    wheelTorque=force*radius;
    wheelSpeed-=dt*(wheelTorque+braking)/axle;
    velocity+=dt*force/mass;
    slip=(wheelSpeed*radius-velocity)/std::max(1.,std::abs(velocity));
    acceleration=(velocity-before)/dt;
    distance+=(before+velocity)*.5*dt;
    if(time>0 || velocity>.01)time+=dt;
    peak=std::max(peak,velocity);
    if(!mph60 && velocity>=26.8224)mph60=time;
    if(!km100 && velocity>=100/3.6)km100=time;
    if(!km200 && velocity>=200/3.6)km200=time;
    if(!quarter && distance>=402.336) {quarter=time; trap=velocity*3.6;}
}
}
