#include "core/Application.h"
#include <fstream>
#include <iostream>
#include <string_view>

static_assert(__cplusplus >= 202002L);

int main(int argc, char** argv) try {
    using namespace pw;
    const std::string_view option = argc > 1 ? argv[1] : "";
    if (argc == 2 && option == "--benchmark") return run(Mode::benchmark, {});
    std::cout << "PistonWorks 0.1.0-dev (Phase 4)\n";
    if (argc == 1) return run(Mode::interactive, {});
    if (argc == 2) {
        if (option == "--version") return 0;
        if (option == "--probe") return run(Mode::probe, {800, 560});
        if (option == "--smoke") return run(Mode::smoke, {});
        if (option == "--capture") return run(Mode::capture, {});
        if (option == "--capture-stats") return run(Mode::captureStats, {});
    }
    if (argc == 3 && (option == "--config" || option == "--capture")) {
        std::ifstream file(argv[2]);
        if (!file) throw std::runtime_error("Cannot open configuration");
        return run(option == "--capture" ? Mode::capture : Mode::interactive, readConfig(file));
    }
    std::cerr << "Usage: PistonWorks [--version|--probe|--smoke|--capture [FILE]|--capture-stats|--benchmark|--config FILE]\n";
    return 2;
} catch (const std::exception& e) {
    std::cerr << "[error] " << e.what() << '\n';
    return 1;
}
