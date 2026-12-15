#include "gpuforge/core/application.hpp"

#include <iostream>

int main(int argc, char* argv[]) {
    return gpuforge::core::run_application(argc, argv, std::cout, std::cerr);
}
