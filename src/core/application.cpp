#include "gpuforge/core/application.hpp"

#include <iostream>
#include <string_view>

namespace gpuforge::core {

namespace {

void print_application_info() {
    std::cout << project_name << " " << project_version << '\n';
    std::cout << "High-performance heterogeneous computing suite\n";
}

void print_help() {
    std::cout << "Usage: gpuforge [OPTION]\n\n";
    std::cout << "Options:\n";
    std::cout << "  -h, --help      Display this help message\n";
    std::cout << "  -v, --version   Display the version\n";
}

} // namespace

int run_application(int argc, char* argv[]) {
    if (argc <= 1) {
        print_application_info();
        return 0;
    }

    if (argc > 2) {
        std::cerr << "Error: unexpected extra arguments.\n";
        std::cerr << "Run 'gpuforge --help' for usage.\n";
        return 2;
    }

    const std::string_view argument = argv[1];

    if (argument == "-h" || argument == "--help") {
        print_help();
        return 0;
    }

    if (argument == "-v" || argument == "--version") {
        std::cout << project_name << " " << project_version << '\n';
        return 0;
    }

    std::cerr << "Error: unknown argument '" << argument << "'.\n";
    std::cerr << "Run 'gpuforge --help' for usage.\n";
    return 2;
}

} // namespace gpuforge::core
