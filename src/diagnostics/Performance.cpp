#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include "diagnostics/Performance.h"
#include <algorithm>
#include <iomanip>
#include <ostream>
#include <stdexcept>

namespace pw {
Usage processUsage() {
    PROCESS_MEMORY_COUNTERS_EX mem{};
    mem.cb = sizeof(mem);
    FILETIME created{}, exited{}, kernel{}, user{};
    auto process = GetCurrentProcess();
    if (!GetProcessTimes(process,&created,&exited,&kernel,&user) ||
        !GetProcessMemoryInfo(process,reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&mem),mem.cb))
        throw std::runtime_error("Windows process counters unavailable");
    auto ticks = [](FILETIME t) {
        return (std::uint64_t{t.dwHighDateTime} << 32) | t.dwLowDateTime;
    };
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    constexpr double mib = 1024.*1024.;
    return {static_cast<double>(ticks(kernel)+ticks(user))*1e-7,
            static_cast<double>(mem.WorkingSetSize)/mib,
            static_cast<double>(mem.PrivateUsage)/mib,info.dwNumberOfProcessors};
}

void Performance::reset() {
    *this = {};
    baseline = processUsage();
}

bool Performance::record(Frame f, DrawStats scene) {
    history[head] = static_cast<float>(f.total);
    head = (head+1)%capacity;
    ++count;
    sum.total += f.total;
    sum.simulation += f.simulation;
    sum.ui += f.ui;
    sum.render += f.render;
    sum.present += f.present;
    worst = std::max(worst,f.total);
    if (sum.total < 1000.) return false;
    const auto usage = processUsage();
    const double seconds = sum.total/1000.;
    const double cpu = (usage.cpuSeconds-baseline.cpuSeconds)*100./(seconds*usage.processors);
    report = {{sum.total/count,sum.simulation/count,sum.ui/count,sum.render/count,sum.present/count},
              count,seconds,count/seconds,worst,cpu,usage,scene};
    baseline = usage;
    count = 0;
    sum = {};
    worst = 0;
    return true;
}

void csvHeader(std::ostream& out) {
    out << "detail,seconds,frames,fps,mean_ms,worst_ms,sim_ms,ui_ms,render_ms,present_ms,"
           "cpu_percent,resident_MiB,private_MiB,draw_calls,triangles,instances\n";
}
void csvRow(std::ostream& out, int detail, const Report& r) {
    const char* levels[] = {"Low","Mid","High"};
    out << std::fixed << std::setprecision(5) << levels[detail] << ',' << r.seconds << ','
        << r.frames << ',' << r.fps << ',' << r.mean.total << ',' << r.worst << ','
        << r.mean.simulation << ',' << r.mean.ui << ',' << r.mean.render << ',' << r.mean.present << ','
        << r.cpuPercent << ',' << r.memory.residentMiB << ',' << r.memory.privateMiB << ','
        << r.scene.calls << ',' << r.scene.triangles << ',' << r.scene.instances << std::endl;
}
}
