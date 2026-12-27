#include "core/Config.h"
#include "audio/PulseMonitor.h"
#include <sstream>
#include <iostream>
#include <stdexcept>
#include <vector>

using namespace pw;
using namespace std::chrono_literals;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(#test); } while(false)

int main() try {
    for (const int fps : {15, 30, 60, 144}) {
        Simulation sim;
        PulseMonitor monitor;
        std::vector<std::uint64_t> times;
        for (int frame = 0; frame < fps; ++frame) {
            const auto events = sim.advance(1'000'000'000ns * (frame+1) / fps -
                                            1'000'000'000ns * frame / fps);
            monitor.consume(events);
            if (events.count) times.push_back(events.pulses[0].tick);
        }
        CHECK(sim.snapshot().tick == 1000);
        CHECK((times == std::vector<std::uint64_t>{250, 500, 750, 1000}));
        CHECK(monitor.received == 4 && monitor.lastTick == 1000);
        monitor.consume(sim.advance(0ns, Command::reset));
        CHECK(monitor.received == 0 && sim.snapshot().tick == 0);
    }
    Simulation s;
    s.advance(10s);
    CHECK(s.snapshot().tick == 100);
    s.advance(100ms);
    s.advance(49ms, Command::toggle);
    s.advance(1s);
    CHECK(s.snapshot().tick == 249 && s.snapshot().paused);
    CHECK(s.advance(0ns, Command::step).pulses[0].tick == 250);
    s.advance(0ns, Command::quarter);
    s.advance(1s, Command::toggle);
    for (int i = 0; i < 4; ++i) s.advance(1ms);
    CHECK(s.snapshot().tick == 251);
    s.advance(0ns, Command::half);
    s.advance(10ms);
    CHECK(s.snapshot().tick == 256);
    std::istringstream valid("# test\nwidth 920\nheight 630\npaused 1");
    auto config = readConfig(valid);
    CHECK(config.width == 920 && config.height == 630 && config.paused);
    for (auto bad : {"width -1", "height abc", "paused 2", "width 900x", "other 0"}) {
        std::istringstream input(bad);
        try { readConfig(input); return 1; } catch (const std::runtime_error&) {}
    }
    std::cout << "Runtime checks passed\n";
} catch (const std::exception& e) {
    std::cerr << "Failed: " << e.what() << '\n';
    return 1;
}
