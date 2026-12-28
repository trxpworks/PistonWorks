#include "audio/Synth.h"
#include <iostream>
#include "core/FramePacer.h"

using namespace pw;
using namespace std::chrono_literals;

int main() {
    Audio output;
    if(!output.device) {
        std::cout<<"No compatible Windows playback device available\n";
        return 77;
    }
    output.mix.volume=0; // Exercise the real driver without audible playback.
    FramePacer pacer;
    for(int model:{0,3}){
        Simulation sim(preset(model));
        output.reset();
        const unsigned before=output.completedBlocks();
        sim.advance({},Command::ignition);
        sim.advance({},Command::starter);
        for(int i=1;i<=60;++i){
            const auto start=FramePacer::Clock::now();
            const auto batch=sim.advance(10ms);
            output.push(sim.read(),batch,.01);
            pacer.wait(start,100);
        }
        const auto after=output.completedBlocks();
        std::cout<<"Preset "<<model<<", playback blocks recycled "<<after-before
                 <<", cumulative interruptions "<<output.gaps<<'\n';
        if(!output.device || after<before+15)return 1;
    }
    // Exercise the larger packets submitted by the 30 FPS setting, including
    // the 33/34 ms alternation from the fixed simulation clock.
    Simulation engine(preset(3));
    output.reset();
    engine.advance({},Command::ignition);
    engine.advance({},Command::starter);
    const auto before=output.completedBlocks();
    const auto initial=output.interruptions();
    for(int i=1;i<=45;++i){
        const auto start=FramePacer::Clock::now();
        const auto end=1'000'000'000ns*i/30;
        const auto elapsed=end-1'000'000'000ns*(i-1)/30;
        const auto batch=engine.advance(elapsed);
        output.push(engine.read(),batch,1./30);
        pacer.wait(start,30);
    }
    const auto counts=output.interruptions();
    std::cout<<"W16 at 30 FPS, underruns "<<counts.underruns-initial.underruns
             <<", overflows "<<counts.overflows-initial.overflows<<'\n';
    if(!output.device || output.completedBlocks()<before+75 ||
       counts.overflows!=initial.overflows || engine.read().tick!=1500)return 1;
    // Deliberately drain playback, then submit a complete catch-up batch.
    // The worker must resume recycling without a queue overflow or a reset.
    const auto recycled=output.completedBlocks();
    pacer.wait(FramePacer::Clock::now(),4);
    for(int i=0;i<40;++i){
        const auto start=FramePacer::Clock::now();
        const auto interval=i==0?100ms:10ms;
        auto batch=engine.advance(interval);
        output.push(engine.read(),batch,std::chrono::duration<double>(interval).count());
        pacer.wait(start,100);
    }
    const auto recovered=output.interruptions();
    std::cout<<"Forced drain, underruns "<<recovered.underruns-counts.underruns
             <<", recycled "<<output.completedBlocks()-recycled<<'\n';
    if(!output.device || recovered.underruns<=counts.underruns ||
       recovered.overflows!=counts.overflows || output.completedBlocks()<recycled+20)return 1;
    return 0;
}
