#pragma once
#include <istream>

namespace pw {
struct Config {
    int width = 1080;
    int height = 720;
    bool paused = false;
};
Config readConfig(std::istream& input);
}
