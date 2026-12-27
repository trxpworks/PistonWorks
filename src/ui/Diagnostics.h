#pragma once
#include "diagnostics/Performance.h"
namespace pw {
struct Diagnostics {
    bool visible = false;
    bool limit = false;
    void draw(const Performance& perf);
};
}
