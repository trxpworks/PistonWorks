#include "audio/Synth.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
#include <iomanip>
#include <cstdint>

using namespace pw;
using namespace std::chrono_literals;
namespace fs=std::filesystem;

namespace {
constexpr int rate=Synth::rate, seconds=12;
constexpr int frames=rate*seconds;
constexpr const char* filenames[]{"GT-R-V6","LS7-Twin-Turbo-V8","Aventador-V12","Chiron-W16"};
using Buffer=std::vector<short>;

void wav(const fs::path& file,const Buffer& pcm) {
    static_assert(sizeof(short)==2);
    std::ofstream out(file,std::ios::binary);
    out.exceptions(std::ios::badbit|std::ios::failbit);
    auto word=[&](unsigned value,int bytes=4) {
        for(int i=0;i<bytes;++i) out.put(static_cast<char>((value>>(8*i))&255));
    };
    const auto size=static_cast<unsigned>(pcm.size()*2);
    out.write("RIFF",4);word(36+size);out.write("WAVEfmt ",8);
    word(16);word(1,2);word(2,2);word(rate);word(rate*4);word(4,2);word(16,2);
    out.write("data",4);word(size);
    out.write(reinterpret_cast<const char*>(pcm.data()),size);
    out.close();
    if(fs::file_size(file)!=44+size) throw std::runtime_error("Incomplete WAV");
}
double db(double x){return 20*std::log10(std::max(1.e-8,x/32768.));}

// Compare the first two firing harmonics during a second of settled idle
// before the pedal moves. Integrate a band so normal speed ripple is allowed.
double idleBand(const Buffer& pcm,int low,int high) {
    double energy=0;
    for(int hz=low;hz<=high;++hz){
        const double coefficient=2*std::cos(2*vr::pi*hz/rate);
        double prev=0,older=0;
        for(int i=2*rate;i<3*rate;++i) {
            const double sample=(pcm[2*i]+pcm[2*i+1])*.5;
            const double next=sample+coefficient*prev-older;
            older=prev;
            prev=next;
        }
        energy+=prev*prev+older*older-coefficient*prev*older;
    }
    return energy;
}

constexpr const char* studioNames[]{"GT-R","LS7-Street","SVJ"};
void drive(const fs::path& folder,int id) {
    Simulation engine(studioPreset(id));
    Synth synth;
    Buffer pcm(frames*2);
    engine.advance({},Command::ignition);
    engine.advance({},Command::starter);
    int changes=0;
    bool downshifted=false;
    for(int ms=0;ms<seconds*1000;ms+=5) {
        const auto& s=engine.read();
        if(ms==1600)engine.advance({},Command::upshift);
        if(ms==1850)engine.advance({},Action{Command::throttle,1});
        if(ms<6000 && !s.shifting && ((s.gear==1 && s.kmh>50) || (s.gear==2 && s.kmh>86))){
            std::cout<<studioNames[id]<<" shift from "<<s.gear<<" at "<<ms<<" ms, "<<s.rpm<<" rpm\n";
            engine.advance({},Command::upshift);
            ++changes;
        }
        if(ms==6000)engine.advance({},Action{Command::throttle,0});
        if(ms==6450)engine.advance({},Action{Command::brake,1});
        if(ms==7850){
            engine.advance({},Action{Command::brake,0});
            if(s.gear!=3)throw std::runtime_error("Expected third gear before downshift");
            std::cout<<studioNames[id]<<" downshift at "<<ms<<" ms, "<<s.kmh<<" km/h, "<<s.rpm<<" rpm\n";
            engine.advance({},Command::downshift);
        }
        if(ms==8450){
            downshifted=s.gear==2 && !s.shifting && s.rpm>480;
            std::cout<<studioNames[id]<<" after downshift "<<s.rpm<<" rpm\n";
        }
        if(ms==9500)engine.advance({},Command::neutral);
        Mix mix;
        if(ms>=11700)mix.volume*=static_cast<float>((12000-ms)/300.);
        auto batch=engine.advance(5ms);
        synth.render(pcm.data()+ms*96,240,s,batch,ms*.001,mix);
    }
    int peak=0;
    for(int x:pcm)peak=std::max(peak,std::abs(x));
    if(changes!=2 || !downshifted || peak<1000 || peak>=32767 || engine.read().gear!=0)
        throw std::runtime_error("Live shift preview failed");
    std::cout<<studioNames[id]<<" drive peak "<<db(peak)<<" dBFS\n";
    if(!folder.empty())wav(folder/(std::string(studioNames[id])+"-drive.wav"),pcm);
}

void render(int id,const fs::path& folder,bool freeRev,bool baseline=false,bool studio=false) {
    auto b=studio?studioPreset(id):preset(id);
    if(baseline){b.induction=0;b.boost=0;}
    Simulation engine(b);
    Synth synth;
    Buffer pcm(frames*2);
    double idle=0,top=0,first=0;
    double idleEnergy=0,second=0;
    std::chrono::steady_clock::duration synthesis{};
    size_t pops=0;
    for(int ms=0;ms<seconds*1000;ms+=5) {
        if(ms==200) {
            engine.advance({},Command::ignition);
            engine.advance({},Command::starter);
        }
        if(ms==2500){
            idle=engine.read().rpm;
            if(idle<500 || idle>1300)throw std::runtime_error("Engine failed to idle");
        }
        if(freeRev) {
            // Two pedal blips. Only combustion, inertia and drag determine rpm.
            const auto blip=[&](int onset,int width) {
                return std::clamp(std::min((ms-onset)/50.,(onset+width-ms)/40.),0.,1.);
            };
            const double pedal=.85*blip(3200,230)+.94*blip(5550,400);
            engine.advance({},Action{Command::throttle,pedal});
        } else if(ms>=2500 && ms<8500){
            // A speed-controlled dyno for consistent A/B comparisons.
            const auto rise=std::clamp((ms-2500)/1500.,0.,1.);
            const auto pull=std::clamp((ms-5000)/3500.,0.,1.);
            engine.holdSpeed(std::lerp(std::lerp(idle,3000.,rise),b.limit-200,pull));
            engine.advance({},Action{Command::throttle,std::min(1.,.55*rise+3*pull)});
        }
        if(!freeRev && ms==8500){
            engine.holdSpeed(0);
            engine.advance({},Action{Command::throttle,0});
        }
        if(ms==10500)engine.advance({},Command::ignition);
        const auto e=engine.advance(5ms);
        const auto& s=engine.read();
        if(ms>=3200 && ms<5000)first=std::max(first,s.rpm);
        if(ms>=5550)second=std::max(second,s.rpm);
        if(ms>=4000 && ms<5000)pops+=e.exhaustCount;
        top=std::max(top,s.rpm);
        Mix mix;
        if(ms>=11700)mix.volume*=static_cast<float>((12000-ms)/300.);
        const auto begin=std::chrono::steady_clock::now();
        synth.render(pcm.data()+ms*96,240,s,e,ms*.001,mix);
        synthesis+=std::chrono::steady_clock::now()-begin;
    }
    const int expected=25*b.count();
    if(!freeRev && std::abs(static_cast<int>(pops)-expected)>1)throw std::runtime_error("Incorrect firing cadence");
    int peak=0, jump=0;
    double sum=0,cc=0,ss=0;
    for(int j=0;j<frames;++j){
        for(int k=0;k<2;++k) {
            const int x=pcm[2*j+k];
            peak=std::max(peak,std::abs(x));
            if(j)jump=std::max(jump,std::abs(x-pcm[2*j+k-2]));
            sum+=double(x)*x;
            if(j>=rate && j<2*rate)idleEnergy+=double(x)*x;
        }
        if(j>=rate*4 && j<rate*5){
            const double mono=(pcm[2*j]+pcm[2*j+1])*.5;
            const double phase=2*vr::pi*expected*j/rate;
            cc+=mono*std::cos(phase);
            ss+=mono*std::sin(phase);
        }
    }
    const double line=db(2*std::hypot(cc,ss)/rate);
    const double idleDb=db(std::sqrt(idleEnergy/(2*rate)));
    const double msPerSecond=std::chrono::duration<double,std::milli>(synthesis).count()/seconds;
    std::cout<<std::fixed<<std::setprecision(1)<<(studio?studioNames[id]:filenames[id])<<" idle "<<idle;
    if(freeRev)std::cout<<", first blip "<<first<<", second "<<second<<" rpm";
    else std::cout<<", peak "<<top<<" rpm, "<<pops<<" exhaust events at 3000 rpm, "
                  <<expected<<" Hz line "<<line<<" dBFS";
    std::cout<<", peak "<<db(peak)<<" dBFS, RMS "<<db(std::sqrt(sum/pcm.size()))
             <<" dBFS, idle "<<idleDb<<" dBFS, max sample step "<<jump
             <<", synthesis "<<msPerSecond<<" ms/s\n";
    if(freeRev && (first<idle+600 || second<first+500))throw std::runtime_error("No throttle response");
    if(id==0 && freeRev){
        const double balance=10*std::log10(idleBand(pcm,36,46)/idleBand(pcm,73,91));
        std::cout<<"GT-R idle first vs second harmonic "<<balance<<" dB\n";
        if(!std::isfinite(balance) || balance> -7 || balance< -20)
            throw std::runtime_error("GT-R idle pulse balance outside preview range");
    }
    if(idleDb< -45 || idleDb> -22)throw std::runtime_error("Idle outside mix range");
    if(peak>=32767 || peak<1000 || (!freeRev && line< -60) || std::abs(pcm.back())>100)
        throw std::runtime_error("Audio range check failed");
    if(!folder.empty())wav(folder/(std::string(baseline?"LS7-baseline":studio?studioNames[id]:filenames[id])+(freeRev?"-rev.wav":".wav")),pcm);
}
}
int main(int argc,char** argv) try {
    if(argc>2)throw std::runtime_error("Usage: sound_check [new output folder]");
    const fs::path folder=argc==2?argv[1]:"";
    if(!folder.empty() && !fs::create_directories(folder))
        throw std::runtime_error("Choose a new directory for the WAV files");
    for(int i=0;i<4;++i){
        render(i,folder,false);
        render(i,folder,true);
    }
    for(int id:{1,0,2}){
        render(id,folder,true,false,true);
        render(id,folder,false,false,true);
        drive(folder,id);
    }
    if(!folder.empty())render(1,folder,true,true);
    return 0;
} catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
