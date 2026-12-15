#pragma once

#include "gpuforge/benchmark/metadata.hpp"
#include "gpuforge/benchmark/numerical_validation.hpp"
#include "gpuforge/benchmark/statistics.hpp"
#include "gpuforge/cpu/matrix.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace gpuforge::benchmark {

enum class Algorithm {
    naive,
    ikj,
    tiled,
    parallel,
    openmp,
    simd,
    opencl
};

struct BenchmarkOptions {
    std::size_t rows = 512;
    std::size_t inner = 512;
    std::size_t cols = 512;
    std::size_t warmup_iterations = 1;
    std::size_t repetitions = 3;
    std::size_t thread_count = 1;
    std::size_t tile_size = 32;
    std::uint32_t seed = 5489U;
    NumericalTolerances tolerances;
};

struct BenchmarkResult {
    Algorithm algorithm = Algorithm::naive;
    bool available = false;
    bool validation_performed = false;
    bool performance_measured = false;
    bool speedup_available = false;
    std::string unavailable_reason;
    ValidationResult validation;
    double initialization_milliseconds = 0.0;
    SummaryStatistics computation;
    SummaryStatistics end_to_end;
    double gflops = 0.0;
    double speedup = 0.0;
    SummaryStatistics opencl_host_to_device;
    SummaryStatistics opencl_kernel;
    SummaryStatistics opencl_device_to_host;
};

struct BenchmarkReport {
    BenchmarkMetadata metadata;
    BenchmarkOptions options;
    std::vector<BenchmarkResult> results;
};

const char* algorithm_name(Algorithm algorithm) noexcept;
const char* algorithm_execution_mode(Algorithm algorithm) noexcept;
bool algorithm_available(Algorithm algorithm) noexcept;
const char* algorithm_unavailable_reason(Algorithm algorithm) noexcept;
std::vector<Algorithm> all_algorithms();
std::pair<cpu::Matrix, cpu::Matrix> generate_inputs(std::size_t rows,
                                                    std::size_t inner,
                                                    std::size_t cols,
                                                    std::uint32_t seed);
BenchmarkReport run_benchmark(const BenchmarkOptions& options,
                              const std::vector<Algorithm>& algorithms,
                              ComputationTimer* computation_timer = nullptr);

} // namespace gpuforge::benchmark
