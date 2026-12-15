#include "gpuforge/core/application.hpp"

#include <iostream>

namespace gpuforge::core {

int run_application() {
    std::cout << project_name << " " << project_version << '\n';
    std::cout << "CPU-only foundation is ready.\n";
    return 0;
}

} // namespace gpuforge::core
