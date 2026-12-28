#include "core/Application.h"
#include <fstream>
#include <iostream>
#include <string_view>

static_assert(__cplusplus >= 202002L);

int main(int argc, char** argv) try {
    using namespace pw;
    const std::string_view option = argc > 1 ? argv[1] : "";
    if (argc == 2 && option == "--benchmark") return run(Mode::benchmark, {});
    if(argc==3 && (option=="--benchmark"||option=="--preview") &&
       std::string_view(argv[2]).size()==1 && argv[2][0]>='0' && argv[2][0]<='3')
        return run(option=="--benchmark"?Mode::benchmark:Mode::capture,{},argv[2][0]-'0');
    std::cout << "PistonWorks 0.5.0 (Windows preview)\n";
    if (argc == 1) return run(Mode::interactive, {});
    if (argc == 2) {
        if (option == "--workbench") return run(Mode::workbench,{});
        if (option == "--version") return 0;
        if (option == "--probe") return run(Mode::probe, {800, 560});
        if (option == "--smoke") return run(Mode::smoke, {});
        if (option == "--capture") return run(Mode::capture, {});
        if (option == "--capture-lab") return run(Mode::lab, {});
        if (option == "--capture-cylinders") return run(Mode::cylinders, {});
        if (option == "--capture-parts") return run(Mode::parts, {});
        if (option == "--capture-stats") return run(Mode::captureStats, {});
    }
    if (argc == 3 && (option == "--config" || option == "--capture" ||
                      option == "--capture-parts" || option == "--capture-cylinders")) {
        std::ifstream file(argv[2]);
        if (!file) throw std::runtime_error("Cannot open configuration");
        const auto mode = option == "--config" ? Mode::interactive : option == "--capture-parts" ?
                          Mode::parts : option == "--capture-cylinders" ? Mode::cylinders : Mode::capture;
        return run(mode, readConfig(file));
    }
    std::cerr << "Usage: PistonWorks [--version|--probe|--smoke|--capture [FILE]|--capture-stats|--capture-parts [FILE]|--capture-cylinders [FILE]|--benchmark|--config FILE]\n";
    return 2;
} catch (const std::exception& e) {
    std::cerr << "[error] " << e.what() << '\n';
    return 1;
}
