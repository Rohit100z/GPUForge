#pragma once

namespace gpuforge::core {

constexpr const char* project_name = "GPUForge";

#ifndef GPUFORGE_VERSION
#error "GPUFORGE_VERSION must be provided by CMake"
#endif

constexpr const char* project_version = GPUFORGE_VERSION;

int run_application(int argc, char* argv[]);

} // namespace gpuforge::core
