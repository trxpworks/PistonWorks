#include "core/Config.h"
#include <sstream>
#include <stdexcept>
#include <string>

namespace pw {
Config readConfig(std::istream& input) {
    Config result;
    std::string line;
    while (std::getline(input, line)) {
        std::istringstream row(line);
        std::string key, trailing;
        if (!(row >> key) || key.starts_with('#')) continue;
        int n{};
        if (!(row >> n) || row >> trailing) throw std::runtime_error("Invalid setting: " + key);
        if (key == "width" && n >= 800 && n <= 3840) result.width = n;
        else if (key == "height" && n >= 560 && n <= 2160) result.height = n;
        else if (key == "paused" && (n == 0 || n == 1)) result.paused = n != 0;
        else throw std::runtime_error("Unknown or out-of-range setting: " + key);
    }
    if (input.bad()) throw std::runtime_error("Configuration read failed");
    return result;
}
}
