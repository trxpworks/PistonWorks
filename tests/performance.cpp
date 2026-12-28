#include "diagnostics/Performance.h"
#include "core/FramePacer.h"
#include <cmath>
#include <iostream>
#include <sstream>
#include <stdexcept>

#define CHECK(x) do { if (!(x)) throw std::runtime_error(#x); } while(false)

int main() try {
    using namespace std::chrono_literals;
    const auto t = pw::FramePacer::Clock::now();
    CHECK(pw::FramePacer::deadline(t+1ms,t,16ms)==t+16ms);
    CHECK(pw::FramePacer::deadline(t+9ms,t,16ms)==t+25ms);
    CHECK(pw::FramePacer::deadline(t+2s,t,33ms)==t+2s+33ms);
    pw::Performance perf;
    perf.reset();
    for (int i=0;i<49;++i)
        CHECK(!perf.record({20,1,2,3,14},{}));
    CHECK(perf.record({40,3,2,5,30},{9,5400,17}));
    auto report = perf.latest();
    CHECK(report.frames==50 && report.seconds==1.02);
    CHECK(std::abs(report.fps-50/1.02)<1e-6);
    CHECK(report.mean.total==20.4 && report.mean.simulation==1.04);
    CHECK(report.worst==40 && report.scene.instances==17);
    CHECK(report.memory.residentMiB>0 && report.memory.privateMiB>0);
    std::ostringstream text;
    pw::csvHeader(text);
    pw::csvRow(text,1,report);
    CHECK(text.str().find("Mid,1.02000,50,")!=std::string::npos);
    for (int i=0;i<125;++i) perf.record({10},{});
    CHECK(perf.head==55 && perf.latest().frames==100 && perf.latest().worst==10);
    perf.reset();
    CHECK(perf.head==0 && perf.latest().frames==0);
    std::cout << "Performance checks passed\n";
} catch (const std::exception& e) {
    std::cerr << "Failed: " << e.what() << '\n';
    return 1;
}
