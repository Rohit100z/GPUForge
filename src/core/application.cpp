#include "gpuforge/core/application.hpp"

#include <iostream>
#include <string_view>

namespace gpuforge::core {

namespace {

void print_application_info(std::ostream& output) {
    output << project_name << " " << project_version << '\n';
    output << "High-performance heterogeneous computing suite\n";
}

void print_help(std::ostream& output) {
    output << "Usage: gpuforge [OPTION]\n\n";
    output << "Options:\n";
    output << "  -h, --help      Display this help message\n";
    output << "  -v, --version   Display the version\n";
}

} // namespace

int run_application(int argc, char* argv[], std::ostream& output, std::ostream& error) {
    if (argc <= 1) {
        print_application_info(output);
        return 0;
    }

    if (argc > 2) {
        error << "Error: unexpected extra arguments.\n";
        error << "Run 'gpuforge --help' for usage.\n";
        return 2;
    }

    const std::string_view argument = argv[1];

    if (argument == "-h" || argument == "--help") {
        print_help(output);
        return 0;
    }

    if (argument == "-v" || argument == "--version") {
        output << project_name << " " << project_version << '\n';
        return 0;
    }

    error << "Error: unknown argument '" << argument << "'.\n";
    error << "Run 'gpuforge --help' for usage.\n";
    return 2;
}

} // namespace gpuforge::core
