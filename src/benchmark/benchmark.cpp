#include "gpuforge/benchmark/benchmark.hpp"

#include "gpuforge/cpu/matrix_multiplication.hpp"
#include "gpuforge/gpu/opencl_backend.hpp"

#include <atomic>
#include <chrono>
#include <cmath>
#include <random>
#include <stdexcept>

namespace gpuforge::benchmark {
namespace {

using Clock = std::chrono::steady_clock;

std::atomic<float> benchmark_sink{0.0F};

cpu::Matrix multiply(Algorithm algorithm, const cpu::Matrix& lhs,
                     const cpu::Matrix& rhs, const BenchmarkOptions& options) {
    switch (algorithm) {
    case Algorithm::naive:
        return cpu::multiply_naive(lhs, rhs);
    case Algorithm::ikj:
        return cpu::multiply_ikj(lhs, rhs);
    case Algorithm::tiled:
        return cpu::multiply_tiled(lhs, rhs, options.tile_size);
    case Algorithm::parallel:
        return cpu::multiply_parallel(lhs, rhs, options.thread_count);
    case Algorithm::openmp:
        return cpu::multiply_openmp(lhs, rhs, options.thread_count);
    case Algorithm::simd:
        return cpu::multiply_simd(lhs, rhs);
    case Algorithm::opencl: {
        gpuforge::gpu::OpenCLBackend backend;
        if (!backend.available()) {
            throw std::runtime_error("OpenCL GPU backend is unavailable");
        }
        return backend.multiply_naive(lhs, rhs).first;
    }
    }
    throw std::invalid_argument("Unknown matrix multiplication algorithm");
}

void consume_result(const cpu::Matrix& matrix) {
    double checksum = 0.0;
    for (std::size_t index = 0; index < matrix.size(); ++index) {
        checksum += static_cast<double>(matrix.data()[index]);
    }
    benchmark_sink.store(static_cast<float>(checksum), std::memory_order_relaxed);
}

double elapsed_milliseconds(Clock::time_point start, Clock::time_point finish) {
    return std::chrono::duration<double, std::milli>(finish - start).count();
}

class SteadyClockComputationTimer final : public ComputationTimer {
public:
    void start() override {
        start_ = Clock::now();
    }

    double stop_milliseconds() override {
        return elapsed_milliseconds(start_, Clock::now());
    }

private:
    Clock::time_point start_{};
};

float next_input_value(std::mt19937& generator) {
    constexpr float scale = 1.0F / 16777215.0F;
    const std::uint32_t sample = generator() >> 8U;
    return static_cast<float>(sample) * scale * 2.0F - 1.0F;
}

void validate_options(const BenchmarkOptions& options) {
    if (options.rows == 0 || options.inner == 0 || options.cols == 0) {
        throw std::invalid_argument("Benchmark matrix dimensions must be greater than zero");
    }
    if (options.repetitions == 0) {
        throw std::invalid_argument("Benchmark repetitions must be greater than zero");
    }
    if (options.thread_count == 0) {
        throw std::invalid_argument("Benchmark thread count must be greater than zero");
    }
    if (options.tile_size == 0) {
        throw std::invalid_argument("Benchmark tile size must be greater than zero");
    }
    if (!std::isfinite(options.tolerances.absolute) ||
        options.tolerances.absolute < 0.0 ||
        !std::isfinite(options.tolerances.relative) ||
        options.tolerances.relative < 0.0) {
        throw std::invalid_argument("Benchmark tolerances must be finite and non-negative");
    }
}

BenchmarkResult measure_algorithm(Algorithm algorithm, const BenchmarkOptions& options,
                                  const cpu::Matrix& lhs, const cpu::Matrix& rhs,
                                  const cpu::Matrix& reference,
                                  double initialization_milliseconds,
                                  ComputationTimer& computation_timer) {
    BenchmarkResult result;
    result.algorithm = algorithm;
    result.available = algorithm_available(algorithm);
    if (!result.available) {
        result.unavailable_reason = algorithm_unavailable_reason(algorithm);
        return result;
    }

    if (algorithm == Algorithm::opencl) {
        gpuforge::gpu::OpenCLBackend backend;
        auto validation_result = backend.multiply_naive(lhs, rhs);
        consume_result(validation_result.first);
        result.validation =
            validate_matrices(reference, validation_result.first, options.tolerances);
        result.validation_performed = true;
        result.initialization_milliseconds = initialization_milliseconds;
        if (!result.validation.passed) {
            return result;
        }

        for (std::size_t iteration = 0; iteration < options.warmup_iterations;
             ++iteration) {
            auto warmup = backend.multiply_naive(lhs, rhs);
            consume_result(warmup.first);
        }

        std::vector<double> h2d_samples;
        std::vector<double> kernel_samples;
        std::vector<double> d2h_samples;
        std::vector<double> end_to_end_samples;
        h2d_samples.reserve(options.repetitions);
        kernel_samples.reserve(options.repetitions);
        d2h_samples.reserve(options.repetitions);
        end_to_end_samples.reserve(options.repetitions);
        for (std::size_t repetition = 0; repetition < options.repetitions;
             ++repetition) {
            auto measured = backend.multiply_naive(lhs, rhs);
            consume_result(measured.first);
            h2d_samples.push_back(measured.second.host_to_device_ms);
            kernel_samples.push_back(measured.second.kernel_ms);
            d2h_samples.push_back(measured.second.device_to_host_ms);
            end_to_end_samples.push_back(measured.second.end_to_end_ms);
        }

        result.opencl_host_to_device = summarize(h2d_samples);
        result.opencl_kernel = summarize(kernel_samples);
        result.opencl_device_to_host = summarize(d2h_samples);
        result.computation = summarize(kernel_samples);
        result.end_to_end = summarize(end_to_end_samples);
        result.gflops = calculate_gflops(options.rows, options.inner, options.cols,
                                         result.computation.mean);
        result.performance_measured = true;
        return result;
    }

    cpu::Matrix validation_output = multiply(algorithm, lhs, rhs, options);
    consume_result(validation_output);
    result.validation =
        validate_matrices(reference, validation_output, options.tolerances);
    result.validation_performed = true;
    result.initialization_milliseconds = initialization_milliseconds;
    if (!result.validation.passed) {
        return result;
    }

    for (std::size_t iteration = 0; iteration < options.warmup_iterations; ++iteration) {
        cpu::Matrix output = multiply(algorithm, lhs, rhs, options);
        consume_result(output);
    }

    std::vector<double> computation_samples;
    computation_samples.reserve(options.repetitions);
    for (std::size_t repetition = 0; repetition < options.repetitions; ++repetition) {
        computation_timer.start();
        cpu::Matrix output = multiply(algorithm, lhs, rhs, options);
        computation_samples.push_back(computation_timer.stop_milliseconds());
        consume_result(output);
    }

    std::vector<double> end_to_end_samples;
    end_to_end_samples.reserve(options.repetitions);
    for (std::size_t repetition = 0; repetition < options.repetitions; ++repetition) {
        const Clock::time_point start = Clock::now();
        auto inputs = generate_inputs(options.rows, options.inner, options.cols, options.seed);
        cpu::Matrix output = multiply(algorithm, inputs.first, inputs.second, options);
        const Clock::time_point finish = Clock::now();
        end_to_end_samples.push_back(elapsed_milliseconds(start, finish));
        consume_result(output);
    }

    result.computation = summarize(computation_samples);
    result.end_to_end = summarize(end_to_end_samples);
    result.gflops = calculate_gflops(options.rows, options.inner, options.cols,
                                     result.computation.mean);
    result.performance_measured = true;
    return result;
}

} // namespace

const char* algorithm_name(Algorithm algorithm) noexcept {
    switch (algorithm) {
    case Algorithm::naive:
        return "naive";
    case Algorithm::ikj:
        return "ikj";
    case Algorithm::tiled:
        return "tiled";
    case Algorithm::parallel:
        return "parallel";
    case Algorithm::openmp:
        return "openmp";
    case Algorithm::simd:
        return "simd";
    case Algorithm::opencl:
        return "opencl";
    }
    return "unknown";
}

const char* algorithm_execution_mode(Algorithm algorithm) noexcept {
    switch (algorithm) {
    case Algorithm::naive:
        return "scalar";
    case Algorithm::ikj:
        return "scalar";
    case Algorithm::tiled:
        return "scalar_tiled";
    case Algorithm::parallel:
        return "std_thread";
    case Algorithm::openmp:
        return "openmp";
    case Algorithm::simd:
        return "sse2";
    case Algorithm::opencl:
        return "opencl";
    }
    return "unknown";
}

bool algorithm_available(Algorithm algorithm) noexcept {
    switch (algorithm) {
    case Algorithm::naive:
    case Algorithm::ikj:
    case Algorithm::tiled:
    case Algorithm::parallel:
        return true;
    case Algorithm::openmp:
        return cpu::openmp_available();
    case Algorithm::simd:
        return cpu::simd_available();
    case Algorithm::opencl:
        return gpuforge::gpu::opencl_available();
    }
    return false;
}

const char* algorithm_unavailable_reason(Algorithm algorithm) noexcept {
    switch (algorithm) {
    case Algorithm::openmp:
        return "OpenMP is not enabled; the portable fallback is excluded from OpenMP measurements";
    case Algorithm::simd:
        return "SSE2 is not enabled; the portable fallback is excluded from SIMD measurements";
    case Algorithm::opencl:
        return "OpenCL GPU is unavailable; CPU execution was not substituted";
    default:
        return "Algorithm is unavailable";
    }
}

std::vector<Algorithm> all_algorithms() {
    return {Algorithm::naive, Algorithm::ikj, Algorithm::tiled,
            Algorithm::parallel, Algorithm::openmp, Algorithm::simd,
            Algorithm::opencl};
}

std::pair<cpu::Matrix, cpu::Matrix> generate_inputs(std::size_t rows,
                                                    std::size_t inner,
                                                    std::size_t cols,
                                                    std::uint32_t seed) {
    cpu::Matrix lhs(rows, inner);
    cpu::Matrix rhs(inner, cols);
    std::mt19937 generator(seed);
    for (std::size_t index = 0; index < lhs.size(); ++index) {
        lhs.data()[index] = next_input_value(generator);
    }
    for (std::size_t index = 0; index < rhs.size(); ++index) {
        rhs.data()[index] = next_input_value(generator);
    }
    return {std::move(lhs), std::move(rhs)};
}

BenchmarkReport run_benchmark(const BenchmarkOptions& options,
                              const std::vector<Algorithm>& algorithms,
                              ComputationTimer* computation_timer) {
    validate_options(options);
    if (algorithms.empty()) {
        throw std::invalid_argument("At least one matrix multiplication algorithm is required");
    }

    const Clock::time_point initialization_start = Clock::now();
    auto inputs = generate_inputs(options.rows, options.inner, options.cols, options.seed);
    const Clock::time_point initialization_finish = Clock::now();
    const double initialization_time =
        elapsed_milliseconds(initialization_start, initialization_finish);

    cpu::Matrix reference = cpu::multiply_naive(inputs.first, inputs.second);
    consume_result(reference);

    std::vector<Algorithm> requested{Algorithm::naive};
    for (Algorithm algorithm : algorithms) {
        if (algorithm == Algorithm::naive) {
            continue;
        }
        bool already_requested = false;
        for (Algorithm existing : requested) {
            if (existing == algorithm) {
                already_requested = true;
                break;
            }
        }
        if (!already_requested) {
            requested.push_back(algorithm);
        }
    }

    BenchmarkReport report;
    SteadyClockComputationTimer steady_clock_timer;
    ComputationTimer& timer =
        computation_timer == nullptr ? static_cast<ComputationTimer&>(steady_clock_timer)
                                     : *computation_timer;
    report.metadata = collect_metadata();
    report.options = options;
    report.results.reserve(requested.size());
    for (Algorithm algorithm : requested) {
        report.results.push_back(measure_algorithm(
            algorithm, options, inputs.first, inputs.second, reference,
            initialization_time, timer));
    }

    const BenchmarkResult& baseline = report.results.front();
    if (baseline.performance_measured && baseline.validation.passed) {
        for (BenchmarkResult& result : report.results) {
            if (result.performance_measured && result.validation.passed) {
                result.speedup =
                    calculate_speedup(baseline.computation.mean, result.computation.mean);
                result.speedup_available = true;
            }
        }
    }
    return report;
}

} // namespace gpuforge::benchmark
