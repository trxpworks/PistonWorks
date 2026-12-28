#pragma once
#include "physics/ExhaustGas.h"
#include <memory>
namespace pw {
struct Mix {
    float volume=.38f,exhaust=1,intake=.6f,mechanical=.5f,whine=.4f,pan=0;
};
// At normal speed every completed simulation tick maps to exactly 48
// samples. Paused and slow-motion playback still need continuous output.
struct SampleClock {
    std::uint64_t tick=0;
    double remainder=0;
    int advance(const Snapshot& s,double seconds) {
        const auto ticks=s.tick>=tick?s.tick-tick:0;
        tick=s.tick;
        if(!s.paused && s.speedPercent==100){
            remainder=0;
            return static_cast<int>(std::min<std::uint64_t>(ticks,100))*48;
        }
        remainder+=std::clamp(seconds,0.,.1)*48000;
        const int frames=static_cast<int>(remainder);
        remainder-=frames;
        return frames;
    }
};
struct ImpulseResponse {
    static constexpr int taps=96;
    std::array<float,taps> kernel{};
    std::array<float,2*taps> history{};
    int pointer{};
    void design(const Build&,int side);
    float filter(float x);
};
struct Synth {
    static constexpr int rate=ExhaustGas::rate;
    ExhaustGas gas;
    bool configured{};
    struct Mode {
        float x{},v{};
        float band(float input,float frequency,float damping);
    };
    struct Sample {
        float impact{},intake{},burst{};
    };
    struct Bank {
        std::array<Sample,2048> pipe{};
        std::array<float,2048> room{};
        std::array<float,128> crossover{};
        Mode collector,jet,axle;
        float gasSpeed{},flutter{};
        Mode body,runner,port,caseLow,caseHigh,block,plenum,throat,outlet;
        ImpulseResponse response;
        float previous{},slope{},fast{},mid{},slow{},hit{},rattle{};
        float air{},wind{},reed{},reflected{},dc{};
    } banks[2];
    unsigned cursor{},seed=1755,inlet=891;
    float gain{},lastBoost{},vent{},spool{},induction{},starter{},speed{},air{};
    Mode compressor,pinion,solenoid;
    float crankPhase{},engage{};
    float level=1,meanSquare{},firing{},hot{};
    void openValve(const Pulse&);
    void render(short* stereo,int frames,const Snapshot& s,const EventBatch& batch,
                double start,const Mix& mix);
};
struct Audio {
    struct Interruptions {
        unsigned underruns{}, overflows{};
        unsigned total() const { return underruns + overflows; }
    };
    struct Output;
    std::unique_ptr<Output> device;
    Mix mix;
    unsigned gaps=0;
    Audio();
    ~Audio();
    void reset();
    Interruptions interruptions() const;
    unsigned completedBlocks() const;
    struct Meter {
        std::array<float,160> samples{};
        double blockMs{},queueMs{};
    };
    Meter meter() const;
    void push(const Snapshot&,const EventBatch&,double duration);
};
}
