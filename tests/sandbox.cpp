#include "audio/Synth.h"
#include "garage/Garage.h"
#include "physics/Bench.h"
#include <fstream>
#include <iostream>
using namespace pw;
using namespace std::chrono_literals;
#define CHECK(x) do{if(!(x))throw std::runtime_error(#x);}while(false)
int main() try {
    for(int i=0;i<4;++i) {
        auto b=preset(i);
        Simulation engine(b);
        engine.advance({},Command::ignition);
        engine.advance({},Command::starter);
        Synth synth;
        int peak=0;
        for(int j=0;j<600;++j) {
            double start=engine.read().tick*.001;
            if(j==300)engine.advance({},Action{Command::throttle,1});
            auto events=engine.advance(10ms);
            if(j==299){
                std::cout<<names[i]<<" idle "<<engine.read().rpm<<std::endl;
                CHECK(engine.read().rpm>500 && engine.read().rpm<1700);
            }
            short samples[960];
            synth.render(samples,480,engine.read(),events,start,{});
            for(auto x:samples)peak=std::max(peak,std::abs(int(x)));
            CHECK(std::isfinite(engine.read().rpm));
        }
        std::cout<<"Peak audio "<<peak<<" rpm "<<engine.read().rpm<<std::endl;
        CHECK(peak>1000 && peak<30000);
        CHECK(engine.read().rpm>b.limit*.88);
        Dyno d;
        d.start(b);
        while(d.running)d.step();
        CHECK(d.power.size()>=12);
        float power=*std::max_element(d.power.begin(),d.power.end());
        std::cout<<"Peak hp "<<power<<std::endl;
        for(size_t k=0;k<d.rpm.size();++k){
            CHECK(std::abs(d.torque[k]*d.rpm[k]*vr::pi/30-d.power[k]*745.7)<.25);
            CHECK(d.fuel[k]>0 && std::isfinite(d.fuel[k]));
        }
        // Manufacturer anchors with a 5% regression band. The LS7 turbo
        // conversion has no factory rating, so compare its NA baseline.
        auto at=[&](int rpm){return d.torque.at((rpm-1000)/250);};
        if(i==0){
            CHECK(std::abs(power-545)<27);
            for(int r=3250;r<=5750;r+=250)CHECK(std::abs(at(r)-628)<31);
        }else if(i==1){
            Dyno na;
            auto stock=b;
            stock.induction=0;
            na.start(stock);
            while(na.running)na.step();
            auto hp=*std::max_element(na.power.begin(),na.power.end());
            auto nm=*std::max_element(na.torque.begin(),na.torque.end());
            std::cout<<"LS7 NA "<<hp<<" hp "<<nm<<" Nm\n";
            CHECK(std::abs(hp-505)<25 && std::abs(nm-637)<32);
            CHECK(power>hp && power<2*hp);
        }else if(i==2){
            CHECK(std::abs(at(5500)-690)<34 && std::abs(d.power.back()*.7457-515)<26);
        }else {
            for(int r=2000;r<=7000;r+=250)CHECK(std::abs(at(r)-1600)<80);
            CHECK(std::abs(power*.7457-1176)<59);
        }
        Vehicle car;
        Simulation road(b);
        road.advance({},Command::ignition);
        road.advance({},Command::starter);
        for(int j=0;j<30000;++j) car.step(road,j>2000?1:0,0);
        std::cout<<"100 km/h "<<car.km100<<" quarter "<<car.quarter<<" gear "<<car.gear<<std::endl;
        CHECK(car.km100 && car.quarter && car.gear>1);
        const auto file=fs::current_path()/"roundtrip-test.piston";
        saveBuild(file,b);
        const auto recovered=loadBuild(file);
        CHECK(recovered.model==i && recovered.order==b.order);
        std::ofstream(file)<<"{\"version\":54}";
        bool rejected=false;
        try {loadBuild(file);} catch(const std::exception&){rejected=true;}
        CHECK(rejected);
        fs::remove(file);
        b.order[0]=b.order[1];
        rejected=false;
        try{b.validate();}catch(const std::exception&){rejected=true;}
        CHECK(rejected);
    }
    Build stress;
    stress.damage=true;
    stress.cooling=.25;
    stress.boost=2;
    stress.compression=13;
    stress.advance=9;
    Simulation s(stress);
    s.advance({},Command::ignition);
    s.advance({},Command::starter);
    s.advance({},Action{Command::throttle,1});
    s.holdSpeed(6000);
    for(int i=0;i<150;++i)s.advance(100ms);
    CHECK(s.read().failure);
    std::cout<<"All sandbox checks passed\n";
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
