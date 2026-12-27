#pragma once
#include "core/Config.h"
namespace pw {
enum class Mode { interactive, probe, smoke, capture, cylinders, parts, benchmark, captureStats };
int run(Mode mode, Config config);
}
