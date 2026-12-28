#include "physics/Simulation.h"
#include <cassert>

namespace pw {
using namespace std::chrono_literals;
namespace {
constexpr double rpmScale = 30./vr::pi;
constexpr double gasR = 287., intakeK = 313., gammaGas = 1.33;
constexpr double burnDegrees = 54.;
constexpr double afr = 14.7, heatingValue = 43e6;
constexpr double startSeconds = 2.5;

// Estimated full-load cylinder pressure / plenum pressure at intake
// closing. Rows follow preset order. Columns are 0 to 10k in 1k rpm steps.
// These are breathing coefficients, independent of the selected limiter.
constexpr double heads[4][11] = {
    {.78,.84,.93,1.00,.99,1.01,1.03,.94,.69,.55,.43},
    {.77,.82,.88,.93,.96,1.00,.995,.89,.62,.49,.40},
    {.75,.82,.87,.96,1.02,1.075,1.10,1.07,1.047,.99,.75},
    {.80,.82,.94,.935,.935,.945,.96,.98,.84,.68,.54}
};
constexpr double retainedHeat[]={.69,.724,.735,.653};

double breathing(const Snapshot& s,double flowRatio) {
    const auto& b=s.build;
    const double x=std::min(9.999,s.rpm*.001);
    const int i=static_cast<int>(x);
    const auto& row=heads[b.model];
    const double head=std::lerp(row[i],row[i+1],x-i);
    // Pressure loss scales with the square of the port velocity.
    const double restriction=.0025*x*x*(flowRatio*flowRatio-1);
    const double tuning=.018*(std::sin(.72*x*b.pipe)-std::sin(.72*x*1.65));
    // Studio SVJ filling correction anchored to 6750 and 8500 RPM.
    const double trim=b.svj()?(x<6.75?std::lerp(1.,1.061,std::clamp((x-5.75),0.,1.)):
        std::lerp(1.061,.981,std::clamp((x-6.75)/1.75,0.,1.))):1.;
    return std::lerp(1.,std::clamp(head*trim-restriction+tuning,.4,1.22),s.throttle);
}

double curve(const double* v,double t) {
    const double p=std::clamp(t,0.,1.)*2;
    return p<1 ? std::lerp(v[0],v[1],p) : std::lerp(v[1],v[2],p-1);
}
double table(const std::array<double,9>& values,double speed,double load) {
    const int row=load<.5?0:1;
    const auto* a=values.data()+row*3;
    return std::lerp(curve(a,speed),curve(a+3,speed),load*2-row);
}
double burned(double degreesAfterSpark) {
    const double x = std::clamp(degreesAfterSpark/burnDegrees,0.,1.);
    return x*x*(3-2*x);
}
void fill(Cylinder& c, double volume, double pressure, double temperature) {
    c = {};
    c.pressure = pressure;
    c.air = pressure*volume/(gasR*temperature);
    c.temperature = temperature;
}
}

Simulation::Simulation(Build b) {
    b.validate();
    state.build=b;
    live.automatic=false;
    live.gear=0;
    const auto ref=preset(b.model);
    flowRatio=b.swept()/ref.swept()*(ref.lift*ref.valve)/(b.lift*b.valve);
    for(int i=0;i<b.count();++i) offsets[b.order[i]-1]=i*720./b.count();
    prime();
}

void Simulation::prime() {
    for (int i=0;i<state.build.count();++i)
        fill(state.cylinders[i],state.build.motion(vr::wrap(state.angle-offsets[i])).volume,vr::ambient,intakeK);
}

void Simulation::integrate(double dt, double offset, EventBatch& events) {
    auto& s = state;
    const auto& cfg=s.build;
    const double delta = omega*dt/vr::rad;
    // Allow the starter to turn the engine through compression before the
    // first synchronized injection. A dyno can also motor the crank.
    cranked=std::min(360.,cranked+delta);
    double torque = 0;
    for (int i=0;i<state.build.count();++i) {
        auto& c = s.cylinders[i];
        const double a = vr::wrap(s.angle-offsets[i]);
        const double b = a+delta;
        const auto from = state.build.motion(a);
        const auto to = state.build.motion(b);
        const double initial = c.pressure;
        const double vMax=cfg.swept()*cfg.compression/(cfg.compression-1);
        const double end=cfg.closes(true), start=cfg.opens(true),evo=cfg.opens(false);
        const double temp=273.15+s.charge;
        const bool closing=a<end && b>=end;
        const double trapped=closing?cfg.motion(end).volume:0;

        // Intake closes at the actual cam phase. Only the trapped charge
        // includes the pressure recovery or restriction of the runners.
        if (closing) {
            fill(c,trapped,s.manifold*filling,temp);
            if(cfg.street())c.air*=1-residual[i];
            // Mean flow over the intake stroke, using the combined curtain
            // area and an estimated effective flow coefficient.
            const double area=vr::pi*cfg.valve*cfg.lift*1e-6*(cfg.model==1?1:2)*.78;
            const double airSpeed=cfg.swept()*s.rpm/(30*area);
            const double time=static_cast<double>(s.tick)*.001+offset+dt*(end-a)/delta;
            assert(events.intakeCount<events.intake.size());
            events.intake[events.intakeCount++]={s.tick+1,time,i+1,.5*c.air*airSpeed*airSpeed,
                                                static_cast<float>(s.rpm)};
        }
        if (b>=evo && b<(cfg.street()?cfg.closes(false):start)) {
            const double back=vr::ambient+1500.+s.rpm*1.1*(70/cfg.diameter)*(.52+cfg.muffler);
            if(a<evo) {
                const double volume=cfg.street()?cfg.motion(evo).volume:vMax;
                const double pressure=initial*std::pow(from.volume/volume,gammaGas);
                lastBurn[i]=c.heat;
                // Mix the expanded gas into an effective exhaust reservoir.
                // Skipped firings also move air and cool the exhaust.
                // Gas enthalpy after blowdown and displacement at back pressure
                // is approximated by m*Cv*T + p_back*V. No expansion if p<=back.
                const double outlet=(pressure+(gammaGas-1)*std::min(pressure,back))
                                    *volume/(gammaGas*gasR*c.air)-273.15;
                const double fraction=c.air/(c.air+.009*cfg.volume());
                s.exhaust+=fraction*(outlet-s.exhaust);
                const double time=static_cast<double>(s.tick)*.001+offset+dt*(evo-a)/delta;
                // Effective energy available for combustion in a hot runner
                // during lift. Consume the finite reservoir once per outlet event.
                const double heat=std::clamp((s.exhaust-200.)/240.,0.,1.);
                // Accumulate evaporated film until a hot pulse entrains a
                // combustible pocket. Unburned gas leaves during a cold lift.
                double after=0;
                if(s.ignition && s.throttle<.01 && s.rpm>1700 && vaporJ>18+16*(1-heat)){
                    after=vaporJ*heat;
                    vaporJ=0;
                }
                assert(events.exhaustCount<events.exhaust.size());
                events.exhaust[events.exhaustCount++]={s.tick+1,time,i+1,(pressure-back)*volume,
                    static_cast<float>(s.rpm),static_cast<float>(c.heat),
                    static_cast<float>(c.air+c.fuel),static_cast<float>(pressure),static_cast<float>(after)};
            }
            double port=back;
            if(cfg.street() && b>start){
                const double in=cfg.valveLift(b,true),out=cfg.valveLift(b,false);
                port=std::lerp(back,s.manifold,in/(in+out+1.e-9));
                // Lumped overlap estimate. Dilution depends on reversion,
                // residence time and the previous burn in this cylinder.
                const double flow=std::max(0.,(back-s.manifold)/vr::ambient);
                const double dilution=flow*std::min(in,out)/cfg.lift;
                residual[i]=std::min(.30,residual[i]+dt*1470*dilution*
                    std::clamp(lastBurn[i]/280.,.15,1.6));
            }
            fill(c,to.volume,port,273.15+s.exhaust);
        } else if (b>=start && b<end) {
            fill(c,to.volume,s.manifold,temp);
        } else {
            if(a<=600 && b>600) c.spark=ignitionAngle;
            if (a<c.spark && b>=c.spark && !s.failure && s.ignition && s.rpm>=90 &&
                cranked>=360 && !s.limiting && !fuelCut) {
                const double mix=cfg.fuel*table(cfg.fuelMap,s.rpm/cfg.limit,s.throttle);
                c.fuel = c.air/afr*mix;
                injected+=c.fuel;
                consumed+=c.fuel;
                // Residual gas dilution reduces combustion efficiency at low charge.
                const double charge = c.air*gasR*temp/((vMax)*vr::ambient);
                const double fraction=std::lerp(.64,retainedHeat[cfg.model],std::clamp((charge-.35)*2,0.,1.));
                c.heat = heatingValue*c.fuel*fraction*std::clamp(.32+1.25*charge,.4,1.)*std::min(1.,1.04/mix)*(1-.35*s.wear);
                // At idle a diluted charge varies slightly from cycle to cycle.
                // The resulting torque ripple also drives the acoustic events.
                burnSeed=1664525u*burnSeed+1013904223u;
                const double dilution=std::clamp((.37-charge)/.18,0.,1.);
                const double idle=std::clamp((1700-s.rpm)/650,0.,1.);
                const double variation=cfg.model==0?.075:.14;
                c.heat*=1+variation*dilution*idle*((burnSeed>>8)/8388608.-1);
                if(cfg.street()){
                    c.heat*=1-.85*residual[i];
                    residual[i]=0;
                }
                release+=c.heat;
                c.burning = true;
                fired = true;
                const double time = static_cast<double>(s.tick)*.001 + offset + dt*(c.spark-a)/delta;
                assert(events.count < events.pulses.size());
                events.pulses[events.count++] = {s.tick+1,time,i+1,c.heat,static_cast<float>(s.rpm)};
            }
            const double v0 = closing ? trapped : from.volume;
            // Closed-system compression / expansion plus finite heat release.
            c.pressure *= std::pow(v0/to.volume,gammaGas);
            if (c.burning) {
                const double since = a < 180 ? a+720-c.spark : a-c.spark;
                const double dq = c.heat*(burned(since+delta)-burned(since));
                c.pressure += (gammaGas-1)*dq/to.volume;
                if (since+delta >= burnDegrees) c.burning = false;
            }
            c.temperature = c.pressure*to.volume/(c.air*gasR);
        }
        // Virtual work: gauge pressure times volume change per radian.
        const double slope = delta>1e-6 ? (to.volume-from.volume)/(delta*vr::rad) : from.dVdTheta;
        torque += (.5*(initial+c.pressure)-vr::ambient)*slope;
    }
    s.angle = vr::wrap(s.angle+delta);
    s.gasTorque = torque;
    const double size=cfg.volume()/3.8;
    const double sliding=omega*cfg.stroke/88.4;
    s.friction = (14. + .035*omega + .000067*sliding*sliding)*size*(1+s.wear*.5)
        +(cfg.induction==3?22*size*s.boost:0.)+(s.failure ? 180*size:0.);
    s.starterTorque = s.starter ? std::max(0.,185.*size*(1.-s.rpm/410.)) : 0.;
    const double shaft = torque-s.friction;
    work+=shaft*omega*dt;
    s.shaftTorque += (shaft-s.shaftTorque)*dt/.075; // instrument smoothing only
    omega = std::clamp(omega+(shaft+s.starterTorque-s.load)*dt/cfg.inertia,0.,10500./rpmScale);
    if(heldRpm>0) omega=std::clamp(heldRpm,100.,cfg.limit)/rpmScale;
    s.rpm = omega*rpmScale;
    if (s.rpm >= cfg.limit) s.limiting = true;
    if (s.rpm < cfg.limit-250 || !s.ignition) s.limiting = false;
}

void Simulation::systems() {
    auto& s=state;
    const auto& cfg=s.build;
    const double speed=s.rpm/cfg.limit;
    ignitionAngle=706.-cfg.advance-table(cfg.timingMap,speed,s.throttle);
    const double target=cfg.induction ? cfg.boost*curve(cfg.boostMap.data(),speed)*s.throttle:0;
    // A staged quad installation routes the low-speed flow to the first pair.
    const double stage=cfg.induction==2 ? std::clamp(2.-s.rpm/3800.,1.,1.5) : 1.;
    const double drive=cfg.induction==0 ? 0. : cfg.induction==3 ? speed :
                       std::clamp(stage*heatRate/(120000*cfg.volume()),0.,1.);
    s.turbine+=(drive-s.turbine)*.001/(cfg.induction==3?.015:cfg.spool);
    s.boost+=(target*std::min(1.,s.turbine*1.8)-s.boost)*.025;
    s.charge=39.85+23*s.boost+.09*std::max(0.,s.block-90);
    heatRate+=(release*1000-heatRate)*.009;
    s.fuelRate+=(injected*3600000/.745-s.fuelRate)*.005;
    injected=release=0;
    s.hp=s.shaftTorque*omega/745.7;
    // Lumped thermal capacities (J/K per litre). The same heat flux leaves
    // the block and enters the coolant. Thermostat opens above 85 C.
    const double jacket=5500*(s.block-s.coolant);
    const double radiator=cfg.cooling*8500*std::max(0.,s.coolant-85);
    s.block+=(.38*heatRate/cfg.volume()-jacket-42*(s.block-25))*.001/45000;
    s.coolant+=(jacket-radiator-12*(s.coolant-25))*.001/12000;
    s.oil+=(s.block+25*speed-s.oil)*.00012;
    s.exhaust+=(25-s.exhaust)*.00008;
    const bool turbo=cfg.induction==1 || cfg.induction==2;
    s.turboTemp+=(25+(turbo?.85:0.)*(s.exhaust-25)-s.turboTemp)*.0004;
    s.oilPressure=std::clamp(s.rpm/410.,0.,5.)*std::clamp(1.-(s.oil-115)*.014,.1,1.);
    const double mixture=cfg.fuel*table(cfg.fuelMap,speed,s.throttle);
    s.knock=s.ignition && heatRate>1000 ? std::max(0.,(cfg.compression*s.manifold*filling/1e5+.55*(706-ignitionAngle)
             +std::max(0.,1.-mixture)*20-23.)/8.) : 0.;
    const std::array risks={s.knock,(s.block-150)/35,(s.oil-150)/20,
        (s.rpm-(cfg.model==2?8900.:7700.))/600.,(s.coolant-115)/20,
        (cfg.induction==1||cfg.induction==2)?(s.turboTemp-980)/100.:0.};
    const auto worst=std::max_element(risks.begin(),risks.end());
    s.stress=std::max(0.,*worst);
    if(cfg.damage && !s.failure && s.rpm>0) {
        s.wear=std::min(1.,s.wear+s.stress*.00025);
        if(s.wear>=1) {s.failure=1+static_cast<int>(worst-risks.begin());s.starter=false;}
    }
}

void Simulation::selectGear(int gear) {
    auto& s=state;
    if(gear<0 || gear>6 || gear==s.gear)return;
    if(gear && (s.paused || s.failure || !s.ignition || s.starter || s.rpm<480 || live.shift>0))return;
    // A locked clutch after a downshift must not force the crank past redline.
    if(gear && live.wheelSpeed*live.finalDrive*live.ratios[gear-1]*rpmScale>s.build.limit){
        s.blockedGear=gear;
        return;
    }
    live.change(gear);
    if(!gear)live.shift=0;
    s.gear=live.gear;
    s.shifting=live.shift>0;
    s.blockedGear=0;
    s.load=0;
}

void Simulation::tick(EventBatch& events) {
    auto& s = state;
    const auto& cfg=s.build;
    if(s.gear && (s.failure || s.stalled || !s.ignition))selectGear(0);
    const bool rolling=s.gear || live.velocity!=0 || live.wheelSpeed!=0;
    const double pedal=s.throttle;
    if(rolling){
        const double torque=live.couple(s,true);
        if(s.gear)setBrake(torque);
        // Open the throttle progressively just before the clutch reconnects.
        if(s.shifting)s.throttle*=std::clamp(1.-live.shift/.035,0.,1.);
    }
    const double initialAngle=s.angle;
    if(cfg.studio)filmJ=std::min(260.,filmJ*.992+injected*heatingValue*.002);
    systems();
    if (s.starter && (s.rpm > 480 || (starterSeconds += .001) >= startSeconds))
        s.starter = false;

    // Estimated GT-R overrun strategy. Delay the cut to let the plenum
    // discharge. Resume on pedal input or well before idle, with hysteresis.
    // Only future injections are inhibited. Burning charges finish normally.
    if(cfg.studio){
        // Approximate a small wall-film energy store from recent injection.
        if(lastPedal>=.01 && s.throttle<.01 && s.ignition && s.rpm>1800){
            liftFuelJ=filmJ;
            filmJ=0;
        }
        if(!s.ignition || s.rpm<1500 || s.throttle>=.01)liftFuelJ=vaporJ=0;
        vaporJ+=liftFuelJ*.009;
        liftFuelJ*=.991;
        vaporJ*=.998;
        lastPedal=s.throttle;
    }
    if ((!cfg.studio && cfg.model!=0) || !s.ignition || s.starter || !fired || s.throttle>=.01 || s.rpm<=1450) {
        liftTicks=0;
        fuelCut=false;
    } else if (!fuelCut) {
        liftTicks=s.rpm>=2000 ? liftTicks+1 : 0;
        fuelCut=liftTicks>=90;
    }

    if (omega>0 || s.starter) {
        const double error = cfg.idle-s.rpm;
        if (s.throttle<.01 && s.rpm>480 && s.rpm<1150 && s.ignition)
            idleIntegral = std::clamp(idleIntegral+.00000023*error,-.10,.08);
        else idleIntegral *= .998;
        const double idle = std::clamp(.205 + .00032*error + idleIntegral,.082,.39);
        const double demand = idle+(1-idle)*s.throttle;
        filling=breathing(s,flowRatio);
        s.manifold += ((vr::ambient+s.boost*1e5)*demand-s.manifold)*.019;

        // At most about three crank degrees per pressure update.
        const int n = std::max(1,static_cast<int>(std::ceil(s.rpm*.006/3.)));
        for (int j=0;j<n;++j) {
            integrate(.001/n,.001*j/n,events);
            if (omega==0 && !s.starter) break;
        }
    }
    if (omega==0 && !s.starter) {
        cranked=0;
        if (s.ignition && (fired || starterSeconds>0)) s.stalled = true;
        s.gasTorque = s.friction = s.starterTorque = s.shaftTorque = 0;
        if (s.manifold!=vr::ambient) {
            prime();
            s.manifold = vr::ambient;
        }
    }
    assert(events.motionCount<events.motion.size());
    events.motion[events.motionCount++]={static_cast<float>(vr::wrap(s.angle-initialAngle)),
        static_cast<float>(s.rpm),static_cast<float>(s.throttle),static_cast<float>(s.boost),
        static_cast<float>(s.turbine),s.starter,static_cast<float>(s.kmh)};
    if(rolling){
        live.roll(s.braking?1.:0.);
        s.kmh=live.velocity*3.6;
        s.shifting=live.shift>0;
        s.throttle=pedal;
        if(s.blockedGear && live.wheelSpeed*live.finalDrive*
            live.ratios[s.blockedGear-1]*rpmScale<=cfg.limit)s.blockedGear=0;
    }
    ++s.tick;
}

EventBatch Simulation::advance(std::chrono::nanoseconds elapsed, std::optional<Action> command) {
    EventBatch events;
    if (!state.paused) {
        scaledTime += std::clamp(elapsed,0ns,100'000'000ns)*state.speedPercent;
        while (scaledTime>=100ms) {
            scaledTime -= 100ms;
            tick(events);
        }
    }
    if (!command || !std::isfinite(command->value)) return events;
    const double value = command->value;
    switch (command->type) {
    case Command::toggle: state.paused = !state.paused; break;
    case Command::step: if (state.paused) tick(events); break;
    case Command::reset: {
        const int speed = state.speedPercent;
        const bool paused = state.paused;
        *this = Simulation{state.build};
        state.speedPercent = speed;
        state.paused = paused;
        events = {};
        events.reset = true;
        break;
    }
    case Command::slow: state.speedPercent = 1; break;
    case Command::quarter: state.speedPercent = 25; break;
    case Command::half: state.speedPercent = 50; break;
    case Command::normal: state.speedPercent = 100; break;
    case Command::ignition:
        state.ignition = !state.ignition;
        state.stalled = false;
        if (!state.ignition) {
            selectGear(0);
            state.starter = state.limiting = fired = false;
            starterSeconds = 0;
        }
        break;
    case Command::starter:
        if (state.rpm<480 && !state.failure && !state.paused) {
            state.starter = !state.starter;
            starterSeconds = 0;
            state.stalled = false;
        }
        break;
    case Command::throttle: state.throttle = std::clamp(value,0.,1.); break;
    case Command::load: if(!state.gear)state.load = std::clamp(value,0.,2500.); break;
    case Command::upshift: selectGear(state.gear+1); break;
    case Command::downshift: selectGear(state.gear-1); break;
    case Command::neutral: selectGear(0); state.blockedGear=0; break;
    case Command::brake: state.braking=value>0; break;
    case Command::crank:
        if (state.paused && !state.starter && !state.rpm) {
            state.angle = vr::wrap(value);
            prime();
        }
        break;
    }
    return events;
}
}
