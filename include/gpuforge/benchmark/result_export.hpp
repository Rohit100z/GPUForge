#pragma once

#include "gpuforge/benchmark/benchmark.hpp"

#include <filesystem>

namespace gpuforge::benchmark {

enum class ExportFormat {
    csv,
    json
};

void export_report(const BenchmarkReport& report, const std::filesystem::path& path,
                   ExportFormat format);

} // namespace gpuforge::benchmark
