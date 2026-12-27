#pragma once
#include <array>
#include <cstdint>
#include <iosfwd>

namespace pw {
struct DrawStats {
    unsigned calls{}, triangles{}, instances{};
};
struct Frame {
    double total{}, simulation{}, ui{}, render{}, present{}; // wall milliseconds
};
struct Usage {
    double cpuSeconds{}, residentMiB{}, privateMiB{};
    unsigned processors{};
};
Usage processUsage();

struct Report {
    Frame mean{};
    unsigned frames{};
    double seconds{}, fps{}, worst{}, cpuPercent{};
    Usage memory{};
    DrawStats scene{};
};
class Performance {
public:
    void reset();
    bool record(Frame frame, DrawStats scene);
    const Report& latest() const { return report; }
    static constexpr int capacity = 120;
    std::array<float,capacity> history{};
    int head{};
private:
    Usage baseline{};
    Report report{};
    Frame sum{};
    double worst{};
    unsigned count{};
};

void csvHeader(std::ostream& out);
void csvRow(std::ostream& out, int detail, const Report& r);
}
