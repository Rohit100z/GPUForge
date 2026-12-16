#pragma once

#include <cstddef>
#include <string>

namespace gpuforge::benchmark {

struct BenchmarkMetadata {
    std::string timestamp_utc;
    std::string gpuforge_version;
    std::string git_commit;
    std::string operating_system;
    std::string cpu_model;
    std::size_t logical_cpu_count = 0;
    std::string compiler;
    std::string compiler_version;
    std::string build_configuration;
};

BenchmarkMetadata collect_metadata();

} // namespace gpuforge::benchmark
