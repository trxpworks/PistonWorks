#include "audio/Synth.h"

namespace pw {
namespace {
constexpr unsigned mask=2047;
float randomSigned(unsigned& state) {
    state=1664525u*state+1013904223u;
    return static_cast<float>(state>>8)/8388608.f-1;
}
float follow(float& y,float x,float amount) {
    y+=amount*(x-y);
    return y;
}
int sampleOf(const Pulse& p,double start,double scale,int frames) {
    return std::clamp(static_cast<int>(std::llround((p.seconds-start)*scale)),0,frames);
}
}

// Damped resonator, frequency in Hz. Return the velocity (band-pass) output.
float Synth::Mode::band(float input,float frequency,float damping) {
    const float f=frequency*(6.2831853f/rate);
    v+=f*(damping*(input-v)-x);
    x+=f*v;
    return v;
}

// Geometry-dependent short FIR for the outlet, casing and microphone.
// Longer propagation and room delays are handled separately.
void ImpulseResponse::design(const Build& b,int side) {
    const double m=b.muffler;
    const double cutoff=(3300-2100*m)*std::sqrt(70/b.diameter);
    const double alpha=1-std::exp(-2*vr::pi*cutoff/Synth::rate);
    const double mode=std::array{970.,740.,1670.,1040.}[b.model]*(side?.98:1.02);
    const int path=static_cast<int>(Synth::rate*.001*b.diameter*2/343.);
    double sum=0;
    for(int i=0;i<taps;++i) {
        const double t=static_cast<double>(i)/Synth::rate;
        const double direct=alpha*std::pow(1-alpha,i);
        const double scatter=i>=path?-.28*alpha*std::pow(1-alpha,i-path):0.;
        const double shell=.055*(1-.64*m)*std::exp(-1950*t)*std::cos(2*vr::pi*mode*t);
        kernel[i]=static_cast<float>(direct+scatter+shell);
        sum+=kernel[i];
    }
    for(auto& x:kernel)x/=static_cast<float>(sum);
}

float ImpulseResponse::filter(float x) {
    // Mirrored buffer for a contiguous causal convolution without allocation.
    if(--pointer<0)pointer=taps-1;
    history[pointer]=history[pointer+taps]=x;
    float sum[4]{};
    for(int i=0;i<taps;i+=4) {
        for(int k=0;k<4;++k)sum[k]+=history[pointer+i+k]*kernel[i+k];
    }
    return (sum[0]+sum[2])+(sum[1]+sum[3]);
}

void Synth::openValve(const Pulse& e) {
    gas.open(e);
    if(e.afterburnJ>0){
        // Estimated expansion of hot residual fuel downstream of the valve.
        // Shape a finite pressure front followed by a weaker rarefaction.
        auto& line=banks[(e.cylinder-1)&1].pipe;
        const float energy=std::sqrt(e.afterburnJ/80.f);
        const unsigned start=cursor+gas.tailSamples()+86;
        for(unsigned n=0;n<76;++n){
            const float t=n/76.f;
            const float pressure=energy*16*t*t*(1-t)*(1-t);
            line[(start+n)&mask].burst+=pressure;
            line[(start+n+91)&mask].burst-=pressure*.7f;
        }
    }
    firing=e.burnJ>0?1.f:0.f;
}

void Synth::render(short* stereo,int frames,const Snapshot& s,const EventBatch& batch,
                   double start,const Mix& mix) {
    const auto& b=s.build;
    if(!configured){
        gas.configure(b);
        for(int k=0;k<2;++k)banks[k].response.design(b,k);
        configured=true;
    }
    const float muffler=static_cast<float>(b.muffler);
    const float scale=s.paused?0.f:s.speedPercent*.01f;
    const bool turbo=b.induction==1 || b.induction==2;
    const float pipeMode=static_cast<float>(std::clamp(490./(4*b.pipe),52.,180.));
    // Approximate the shorter acoustic length of the GT-R collector and
    // muffler section. Keep the resonance tied to the user's pipe length.
    const bool gtr=b.model==0;
    const float midHz=pipeMode*(gtr?3.34f:b.street()?2.82f:b.svj()?4.28f:3.12f);
    // Approximate the shared section between the two GT-R outlet paths.
    const unsigned crossDelay=static_cast<unsigned>(std::clamp(b.pipe*.29*rate/490.,1.,126.));
    const float amplitude=1.5f-.96f*muffler;
    const float bright=(1-.65f*muffler)*(turbo?.82f:1.f);
    const float portHz=b.model==1?390.f:b.model==2?780.f:b.model==3?485.f:580.f;
    // Approximate effective intake runner lengths in metres.
    const float runner=std::array{.26f,.32f,.14f,.22f}[b.model];
    const float intakeHz=350.f/(4*runner);
    const float density=std::array{1.f,.8f,.90f,.83f}[b.model];
    const double end=s.tick*.001;
    const double samplesPerSecond=end>start?frames/(end-start):0;
    size_t event=0,spark=0,intakeEvent=0;
    const MotionSample fallback{static_cast<float>(s.rpm*.006),static_cast<float>(s.rpm),
        static_cast<float>(s.throttle),static_cast<float>(s.boost),static_cast<float>(s.turbine),s.starter,
        static_cast<float>(s.kmh)};
    for(int j=0;j<frames;++j) {
        const auto& trace=batch.motionCount?batch.motion[j*batch.motionCount/frames]:fallback;
        const float rpm=trace.rpm,throttle=trace.throttle,boost=trace.boost;
        vent+=std::max(0.f,lastBoost-boost);
        lastBoost=boost;
        while(event<batch.exhaustCount && sampleOf(batch.exhaust[event],start,samplesPerSecond,frames)<=j)
            openValve(batch.exhaust[event++]);
        // The colder, motored exhaust still moves air. Smooth the change
        // in radiation over several valve events during cuts and restarts.
        // On GT-R overrun one fired cylinder cannot instantly replace all
        // the cooler gas in the exhaust. Estimate the mixing time from a
        // four-stroke cycle and blend back to the idle response near idle.
        float response=firing?.002f:.00055f;
        if((b.model==0 || b.studio) && throttle<.01f && rpm>1050.f) {
            const float blend=std::clamp((rpm-1050.f)/250.f,0.f,1.f);
            const float cycleRate=rpm/(120.f*rate);
            response=std::lerp(response,cycleRate,blend);
        }
        follow(hot,firing,response);
        const auto outlets=gas.step(trace.degrees*scale/48,scale);
        while(spark<batch.count) {
            const auto& e=batch.pulses[spark];
            const int sample=sampleOf(e,start,samplesPerSecond,frames);
            if(sample>j && j+1<frames)break;
            // Load on the case follows the burn, with a peak after spark.
            const int delay=static_cast<int>(std::clamp(200000.f/std::max(e.rpm,400.f),20.f,500.f));
            auto& bank=banks[b.bank(e.cylinder-1)<0];
            bank.pipe[(cursor+sample-j+delay)&mask].impact+=static_cast<float>(std::sqrt(e.joules/1100.));
            ++spark;
        }
        while(intakeEvent<batch.intakeCount) {
            const auto& e=batch.intake[intakeEvent];
            const int sample=sampleOf(e,start,samplesPerSecond,frames);
            if(sample>j && j+1<frames)break;
            const int id=e.cylinder-1;
            auto& line=banks[b.bank(id)<0].pipe;
            const float path=runner*(1+.018f*(id%4-1.5f)+.04f*randomSigned(inlet));
            const int delay=static_cast<int>(rate*path/350.f);
            const float strength=static_cast<float>(std::sqrt(e.joules))*(turbo?.18f:.32f)*(.12f+.88f*throttle);
            const int width=static_cast<int>(std::clamp(102000.f/std::max(600.f,e.rpm),21.f,64.f));
            for(int n=0;n<width;++n) {
                const float t=static_cast<float>(n)/width;
                const float impulse=strength*16*t*t*(1-t)*(1-t);
                const unsigned pos=cursor+sample-j+n+delay;
                line[pos&mask].intake+=impulse;
                line[(pos+2*delay)&mask].intake-=impulse*.52f;
            }
            ++intakeEvent;
        }

        follow(speed,rpm/7000,.002f);
        follow(spool,static_cast<float>(trace.turbine),.001f);
        follow(induction,speed*throttle,.0015f);
        const float load=std::clamp(3.4f*induction,0.f,1.f);
        const float contact=trace.starter?1.f:0.f;
        if(contact!=starter)engage=1;
        starter=contact;
        engage*=.993f;
        const float noise=randomSigned(seed);
        follow(air,noise,.22f);
        vent*=.99968f;
        const float whine=b.induction?compressor.band(noise,(1100+3900*spool)*scale,.14f)*spool*boost:0;
        const float airRush=(turbo?vent*(gtr?.68f:.31f):0.f)*air;
        // Compression strokes load the starter periodically. The pinion
        // resonates only while the starter is engaged.
        crankPhase+=speed*7000*scale/60*b.count()*.5f/rate;
        crankPhase-=std::floor(crankPhase);
        const float drive=starter*(.22f+.78f*crankPhase*crankPhase);
        const float crank=pinion.band(drive*noise,280+std::min(1000.f,10500*speed),.11f);
        const float click=solenoid.band(noise*engage,1680,.72f);
        float signal[2]{};
        for(int k=0;k<2;++k) {
            auto& p=banks[k];
            const auto src=p.pipe[cursor];
            p.pipe[cursor]={};
            const float rnd=randomSigned(seed);
            follow(p.fast,rnd,.27f);
            follow(p.mid,rnd,.083f);
            follow(p.slow,rnd,.018f);
            // Combine outlet pressure and dynamic head. The band-limited
            // time derivative adds the radiated attack of a moving gas column.
            const auto& tail=outlets[k];
            const float raw=(tail.pressurePa+.35f*tail.velocityPa)/12500.f;
            follow(p.dc,raw,.0032f);
            const float differential=(raw-p.previous)*(rate/(6.2831853f*600));
            p.previous=raw;
            follow(p.slope,differential,.25f);
            const float flowNoise=(1.35f*p.mid+2.7f*p.slow+.38f*p.fast)*tail.turbulence;
            // Resolve the leading edge of each pressure pulse separately
            // from the broadband jet noise attenuated by the two turbines.
            const float shield=gtr && turbo ? .42f+.34f*load : b.studio?.69f:1.f;
            const float edge=gtr ? 4.1f+.4f*load : 3.f+load;
            const float source=(raw-p.dc)*.78f+bright*(edge*p.slope+shield*flowNoise*(2.1f+2.8f*load));
            const float low=p.body.band(source,pipeMode*(k?1.04f:.96f),.72f);
            const float middle=p.runner.band(source,midHz,gtr?.62f:.53f);
            const float port=p.port.band(source,portHz*1.55f,.8f);
            float wave=source+.3f*low+(gtr?.91f-.76f*load:1.2f)*middle+bright*(.25f+1.35f*load)*port;
            if(gtr) {
                // Blend the two banks after the propagation delay. Feed only
                // the direct wave into the crossover, so there is no feedback.
                p.crossover[cursor&127]=wave;
                const float other=banks[1-k].crossover[(cursor-crossDelay)&127];
                wave=.80f*wave+.26f*other;
                // Irregular eddies disturb the pressure fronts. Limit the
                // effect to actual valve flow and soften it during fuel cut.
                follow(p.flutter,p.mid,.012f);
                follow(p.gasSpeed,tail.turbulence,.038f);
                const float texture=p.jet.band((rnd-p.mid)*p.gasSpeed,1050+880*load,.91f);
                const float bark=p.collector.band(p.slope*(1+3.8f*p.flutter),
                    std::clamp((6.1f+1.4f*load)*pipeMode,360.f,830.f),.79f);
                const float shear=std::abs(wave)*(p.fast-p.slow);
                wave+=bright*((7.f+4.f*load)*bark+(1.2f+3.5f*load)*texture+
                    (1.15f+1.05f*load)*shear)*hot;
            }
            if(b.studio && !gtr){
                p.crossover[cursor&127]=wave;
                const float other=banks[1-k].crossover[(cursor-crossDelay)&127];
                const float cross=b.street()?.16f:.30f;
                const float eddies=p.jet.band((rnd-p.mid)*tail.turbulence,1080+1050*load,.81f);
                const float rasp=p.collector.band(p.slope,b.street()?465.f:1210.f,.68f);
                wave=(1-cross*.6f)*wave+cross*other+
                    bright*((b.street()?3.f:5.f)*rasp+(.8f+load)*eddies)*hot;
            }
            if(b.studio && gtr)wave+=bright*load*.55f*port;
            p.outlet.band(wave,b.model==0?81.f:b.street()?47.f:62.f,1.f);
            const float radiation=wave-p.outlet.x-p.outlet.v;
            const float heatGain=gtr ? .32f+.68f*hot : b.studio?.45f+.55f*hot:.28f+.72f*hot;
            const float exhaustSound=p.response.filter(radiation*heatGain+.56f*src.burst)*amplitude*density*
                                     (1-.63f*std::clamp(speed*1.65f-.24f,0.f,1.f)*(1-throttle));

            // Bank-local case transients and intake flutter decay between firing events.
            p.hit=std::max(src.impact,p.hit*.989f);
            p.rattle=std::max(src.impact,p.rattle*.996f);
            const float impact=p.hit*(p.fast-rnd)*.085f;
            const float shell=p.caseLow.band(p.rattle*(rnd-p.slow),860.f+.6f*portHz,.46f);
            const float tick=p.caseHigh.band(impact,2750.f+490*k,.43f);
            const float knock=p.block.band(src.impact,portHz*(k?.67f:.59f),.73f);
            const float mechanical=(1.02f*shell+6.f*tick+10.8f*knock)/(1+3.f*speed);
            const float cranking=1.55f*crank+.87f*click+drive*(.67f*p.slow+.026f*rnd);
            follow(p.air,rnd,.11f);
            follow(p.wind,rnd,.037f);
            follow(p.reed,p.wind,.009f);
            const float hiss=(p.air-p.wind)*.28f+(p.wind-p.reed)*.72f+p.reed*.79f;
            const float draw=p.plenum.band(src.intake,intakeHz,.62f);
            const float throat=p.throat.band(src.intake,intakeHz*2.7f,.47f);
            const float intake=hiss*(induction*1.02f+p.rattle*.58f)+airRush+
                               (draw*1.82f+throat*1.24f)*density*(1+load*(gtr?.85f:turbo?.25f:.75f));
            // At an exterior listening position the closed hood masks the
            // valve train more at idle than under acceleration.
            const float underhood=gtr?std::clamp(.12f+speed*1.18f+.36f*load,.2f,1.f):
                b.studio?.32f+.53f*load:1.f;
            // Tire wash and final drive noise follow road speed through
            // shifts and coasting. Estimate a 39-tooth ring on 335 mm tires.
            const float road=std::min(1.5f,std::abs(trace.kmh)/100);
            const float rolling=road*(.13f*p.slow+.038f*p.mid+
                .15f*p.axle.band(p.fast,80+515*road,.19f));
            const float dry=mix.exhaust*exhaustSound+mix.mechanical*(mechanical*underhood+cranking+rolling)+
                            mix.intake*intake*underhood+mix.whine*whine*(gtr?.56f:.094f);
            // Short early reflections of each bank, with direct sound dominant.
            // Scattered returns for a more distant exterior listening position.
            // Each cross-channel path is delayed and the total loop gain is < 1.
            {
                const float returns=.18f*p.room[(cursor-1943+137*k)&mask]
                                   +.17f*banks[1-k].room[(cursor-1351-267*k)&mask]
                                   -.12f*p.room[(cursor-743-110*k)&mask];
                follow(p.reflected,returns,.058f);
            }
            p.room[cursor]=dry+p.reflected;
            const unsigned side=k?std::array{16,95,22,37}[b.model]:0;
            signal[k]=p.room[(cursor-side)&mask]+.21f*p.room[(cursor-189-64*k)&mask]-.13f*p.room[(cursor-407-101*k)&mask]
                          +.10f*p.room[(cursor-904-170*k)&mask];
        }
        // Slow stereo-linked RMS compensation, before user volume and pan.
        // Bound the gain so silence stays silent and load changes survive.
        const float power=.5f*(signal[0]*signal[0]+signal[1]*signal[1]);
        follow(meanSquare,power,power>meanSquare?.00095f:.00014f);
        const float target=std::clamp(.22f/std::sqrt(meanSquare+.00001f),.19f,1.85f);
        follow(level,target,target<level?.0014f:.000085f);
        follow(gain,s.paused?0.f:mix.volume,.004f);
        for(int k=0;k<2;++k) {
            const float pan=1+(k?1.f:-1.f)*mix.pan*.65f;
            const float x=gain*level*pan*(1.06f*signal[k]+.42f*signal[1-k]);
            stereo[2*j+k]=static_cast<short>(30000*x/std::sqrt(1+x*x));
        }
        cursor=(cursor+1)&mask;
    }
    // A rounded timestamp exactly at the far edge starts the next block.
    while(event<batch.exhaustCount)openValve(batch.exhaust[event++]);
}
}
