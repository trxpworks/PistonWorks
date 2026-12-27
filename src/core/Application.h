#pragma once
#include "core/Config.h"
namespace pw {
enum class Mode { interactive, probe, smoke, capture, benchmark, captureStats };
int run(Mode mode, Config config);
}
