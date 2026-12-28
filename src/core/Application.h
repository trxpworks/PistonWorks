#pragma once
#include "core/Config.h"
namespace pw {
enum class Mode { interactive, workbench, probe, smoke, capture, cylinders, parts, benchmark, captureStats, lab };
int run(Mode mode, Config config, int model=0);
}
