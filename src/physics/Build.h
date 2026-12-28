#pragma once
#include "physics/VR38.h"
#include <stdexcept>

namespace pw {
inline constexpr const char* names[]={"GT-R  /  VR38DETT","Corvette  /  LS7 TT","Aventador  /  V12","Chiron Super Sport  /  W16"};
inline constexpr const char* inductionNames[]={"Naturally aspirated","Twin turbo","Quad turbo","Supercharged"};
struct Build {
    int model=0, induction=1;
    double bore=95.5, stroke=88.4, rod=165.1, compression=9, inertia=.245;
    double limit=7000,idle=820,lift=9,cam=0,boost=.85, spool=.34, cooling=1;
    double pipe=1.65,diameter=70,muffler=.48, fuel=1, advance=0, valve=30;
    std::array<double,9> fuelMap{1,1,1,1,1,1,1,1,1};
    std::array<double,9> timingMap{};
    std::array<double,3> boostMap{.45,1,1};
    std::array<int,16> order{1,2,3,4,5,6};
    bool damage=false,studio=false;
    bool street() const { return studio && model==1; }
    bool svj() const { return studio && model==2; }
    const char* name() const {
        if(model==1 && !induction)return street()?"Corvette  /  LS7 Street":"Corvette  /  LS7";
        if(svj())return "Aventador SVJ  /  V12";
        return names[model];
    }
    double opens(bool intake) const {
        if(street())return intake?342+cam:156;
        return intake?360+cam:180;
    }
    double closes(bool intake) const {
        if(street())return intake?568+cam:378;
        return intake?540+cam:360;
    }
    int count() const { return model==0?6:model==1?8:model==2?12:16; }
    int banks() const { return model==3?4:2; }
    int row(int i) const { return i%banks(); }
    double bank(int i) const {
        if(model==3) return std::array{37.5,-37.5,52.5,-52.5}[row(i)];
        return (i%2?-1:1)*(model==1?-45.:30.);
    }
    double pitch() const {return model==3?204.:std::max(108.,bore+11);}
    double station(int i) const {
        return ((count()/banks()-1)*.5-i/banks())*pitch()+((banks()-1)*.5-row(i))*(model==3?51.:32.);
    }
    double swept() const {return vr::pi*bore*bore*stroke*2.5e-10;}
    double volume() const {return swept()*count()*1000;}
    double deck() const {return rod+stroke/2+34.25;}
    double phase(double crank,int i) const {
        int index=0;
        while(index<count() && order[index]!=i+1) ++index;
        return vr::wrap(crank-index*720./count());
    }
    vr::Motion motion(double a) const {
        const double r=stroke*.0005,l=rod*.001,x=r*std::sin(a*vr::rad),y=r*std::cos(a*vr::rad);
        const double h=std::sqrt(l*l-x*x), travel=r+l-y-h, area=vr::pi*bore*bore*2.5e-7;
        return {x,y,y+h,travel,swept()/(compression-1)+travel*area,area*x*(1+y/h)};
    }
    double valveLift(double a,bool intake) const {
        if(street()){
            const double t=(a-opens(intake))/(closes(intake)-opens(intake));
            return t>0 && t<1?.5*lift*(1-std::cos(2*vr::pi*t)):0.;
        }
        return lift*vr::lift(vr::wrap(a-(intake?cam:0)),intake)/vr::liftMax;
    }
    void validate() const;
};

inline Build preset(int id) {
    Build b;
    b.model=id;
    switch(id) {
    case 0: break;
    case 1:
        b.bore=104.8; b.stroke=101.6; b.rod=154; b.inertia=.39; b.compression=11;
        b.boost=.58; b.lift=11; b.valve=38; b.order={1,8,7,2,6,5,4,3}; break;
    case 2:
        b.bore=95; b.stroke=76.4; b.rod=150; b.inertia=.38; b.compression=11.8;
        b.limit=8500; b.idle=950; b.induction=0; b.boost=0;
        b.order={1,12,5,8,3,10,6,7,2,11,4,9}; break;
    case 3:
        b.bore=86; b.stroke=86; b.rod=160; b.inertia=.54; b.compression=9;
        b.induction=2; b.boost=1.55; b.limit=7100; b.spool=.49;
        b.boostMap={.90,1,1};
        b.order={1,14,9,4,7,12,15,6,13,8,3,16,11,2,5,10}; break;
    default: throw std::invalid_argument("Unknown engine");
    }
    return b;
}

// Keep version-one preset identities and maps intact for saved garages.
inline Build studioPreset(int id) {
    auto b=preset(id);
    b.studio=id!=3;
    if(id==1){
        b.induction=0;
        b.boost=0;
        b.idle=900;
        b.lift=12.8;
        b.pipe=1.94;
        b.diameter=76;
        b.muffler=.33;
    }else if(id==2){
        // Alternate banks, with adjacent cylinder IDs on a common journal.
        // This is a mechanical convention, not factory cylinder numbering.
        b.order={1,2,9,10,5,6,11,12,3,4,7,8};
        b.limit=8700;
        b.compression=11.8;
        b.lift=12;
        b.pipe=1.12;
        b.diameter=73;
        b.muffler=.28;
    }
    return b;
}

inline void Build::validate() const {
    const auto factory=preset(model);
    auto range=[](double x,double lo,double hi,const char* msg){
        if(!std::isfinite(x)||x<lo||x>hi) throw std::invalid_argument(msg);
    };
    range(induction,0,3,"Unknown induction");
    if(induction==2 && model!=3) throw std::invalid_argument("Quad layout requires W16");
    range(bore,factory.bore-2,factory.bore+3,"Bore outside block limits");
    range(stroke,factory.stroke-6,factory.stroke+7,"Stroke outside crankcase limits");
    range(rod,factory.rod-6,factory.rod+6,"Rod outside deck limits");
    range(compression,7,13,"Compression outside 7-13");
    range(inertia,.15,.9,"Invalid flywheel inertia");
    range(lift,6,13,"Invalid valve lift"); range(cam,-18,18,"Invalid cam phase");
    range(valve,24,model==1?42:32,"Valve too large for head");
    range(limit,4500,9500,"Invalid limiter"); range(idle,700,1200,"Invalid idle");
    range(boost,0,2,"Boost outside 0-2 bar"); range(spool,.1,1.2,"Invalid spool time");
    range(cooling,.25,2,"Invalid cooling");
    range(pipe,.45,3,"Invalid exhaust length"); range(diameter,40,115,"Invalid exhaust diameter");
    range(muffler,0,1,"Invalid muffler"); range(fuel,.7,1.35,"Invalid fueling");
    range(advance,-6,9,"Invalid spark offset");
    for(auto f:fuelMap) range(f,.8,1.2,"Invalid fuel map");
    for(auto a:timingMap) range(a,-5,5,"Invalid timing map");
    for(auto p:boostMap) range(p,0,1,"Invalid boost map");
    unsigned seen=0;
    for(int i=0;i<count();++i){
        range(order[i],1,count(),"Unknown cylinder in firing order");
        unsigned bit=1u<<order[i];
        if(seen&bit) throw std::invalid_argument("Repeated cylinder in firing order");
        seen|=bit;
    }
}
}
