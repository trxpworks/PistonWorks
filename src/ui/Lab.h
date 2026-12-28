#pragma once
#include "physics/Bench.h"
#include "audio/Synth.h"
#include "rendering/View.h"
#include <string>
namespace pw {
class Lab {
    friend struct LabTest;
    Build draft{};
    Dyno dyno,previous;
    RoadTest test;
    bool advanced=false;
    float pedal=1,brake=0;
    bool complete=false,overlay=true,problem=false;
    std::string status;
    void message(const std::string& value,bool error=false){status=value;problem=error;}
    char filename[49]="My build";
    std::string selected;
    int tab=0;
    void tuning();
    void garage();
    void dynoPanel(const Build&);
    void vehiclePanel(const Build&);
public:
    bool draw(Simulation&,Audio*,View&);
};
}
