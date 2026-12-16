#include "gpuforge/benchmark/benchmark.hpp"

#include "gpuforge/cpu/matrix_multiplication.hpp"
#include "gpuforge/gpu/opencl_backend.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <optional>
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
    case Algorithm::opencl_tiled: {
        gpuforge::gpu::OpenCLBackend backend;
        if (!backend.available()) {
            throw std::runtime_error("OpenCL GPU backend is unavailable");
        }
        return backend.multiply_tiled(lhs, rhs, options.tile_size).first;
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

bool is_opencl_algorithm(Algorithm algorithm) {
    return algorithm == Algorithm::opencl ||
           algorithm == Algorithm::opencl_tiled;
}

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

    if (is_opencl_algorithm(algorithm)) {
        gpuforge::gpu::OpenCLBackend backend;
        result.gpu_device = backend.device_info();
        result.initialization_milliseconds =
            initialization_milliseconds + backend.initialization_milliseconds();

        auto execute = [&](const cpu::Matrix& input_lhs,
                           const cpu::Matrix& input_rhs,
                           std::size_t tile_size) {
            if (algorithm == Algorithm::opencl) {
                return backend.multiply_naive(
                    input_lhs, input_rhs, options.reuse_opencl_buffers);
            }
            return backend.multiply_tiled(
                input_lhs, input_rhs, tile_size, options.reuse_opencl_buffers);
        };

        auto gpu_reference = backend.multiply_naive(
            lhs, rhs, options.reuse_opencl_buffers);
        result.initialization_milliseconds +=
            gpu_reference.second.program_build_ms;
        result.gpu_program_build_milliseconds +=
            gpu_reference.second.program_build_ms;
        consume_result(gpu_reference.first);
        if (algorithm == Algorithm::opencl) {
            result.validation =
                validate_matrices(reference, gpu_reference.first, options.tolerances);
            result.validation_performed = true;
            if (!result.validation.passed) {
                return result;
            }

            for (std::size_t iteration = 0; iteration < options.warmup_iterations;
                 ++iteration) {
                auto warmup = execute(lhs, rhs, 0);
                consume_result(warmup.first);
            }

            std::vector<double> h2d_samples;
            std::vector<double> kernel_samples;
            std::vector<double> d2h_samples;
            std::vector<double> operation_end_to_end_samples;
            std::vector<double> end_to_end_samples;
            h2d_samples.reserve(options.repetitions);
            kernel_samples.reserve(options.repetitions);
            d2h_samples.reserve(options.repetitions);
            operation_end_to_end_samples.reserve(options.repetitions);
            end_to_end_samples.reserve(options.repetitions);
            for (std::size_t repetition = 0; repetition < options.repetitions;
                 ++repetition) {
                auto measured = execute(lhs, rhs, 0);
                consume_result(measured.first);
                h2d_samples.push_back(measured.second.host_to_device_ms);
                kernel_samples.push_back(measured.second.kernel_ms);
                d2h_samples.push_back(measured.second.device_to_host_ms);
                operation_end_to_end_samples.push_back(measured.second.end_to_end_ms);

                const Clock::time_point end_to_end_start = Clock::now();
                auto inputs = generate_inputs(
                    options.rows, options.inner, options.cols, options.seed);
                auto end_to_end = execute(inputs.first, inputs.second, 0);
                end_to_end_samples.push_back(
                    elapsed_milliseconds(end_to_end_start, Clock::now()));
                consume_result(end_to_end.first);
                result.gpu_buffers_reused = end_to_end.second.buffers_reused;
                result.gpu_global_work_rows = end_to_end.second.global_work_rows;
                result.gpu_global_work_cols = end_to_end.second.global_work_cols;
            }

            result.opencl_host_to_device = summarize(h2d_samples);
            result.opencl_kernel = summarize(kernel_samples);
            result.opencl_device_to_host = summarize(d2h_samples);
            result.opencl_operation_end_to_end =
                summarize(operation_end_to_end_samples);
            result.computation = result.opencl_kernel;
            result.end_to_end = summarize(end_to_end_samples);
            result.gflops = calculate_gflops(options.rows, options.inner, options.cols,
                                             result.computation.mean);
            result.performance_measured = true;
            return result;
        }

        const std::vector<std::size_t> candidates =
            options.tune_opencl_workgroup
                ? std::vector<std::size_t>{8, 16, 32}
                : std::vector<std::size_t>{options.tile_size};
        struct CandidateResult {
            std::size_t tile_size = 0;
            gpu::OpenCLKernelLimits limits;
            ValidationResult cpu_validation;
            ValidationResult gpu_validation;
            std::vector<double> h2d;
            std::vector<double> kernel;
            std::vector<double> d2h;
            std::vector<double> operation_end_to_end;
            std::vector<double> end_to_end;
            bool buffers_reused = false;
        };
        std::vector<CandidateResult> measured_candidates;
        measured_candidates.reserve(candidates.size());
        const Clock::time_point tuning_start = Clock::now();
        for (std::size_t tile_size : candidates) {
            CandidateResult candidate;
            candidate.tile_size = tile_size;
            try {
                candidate.limits = backend.tiled_kernel_limits(tile_size);
            } catch (const std::invalid_argument&) {
                if (options.tune_opencl_workgroup) {
                    continue;
                }
                throw;
            }
            result.initialization_milliseconds +=
                candidate.limits.program_build_milliseconds;
            result.gpu_program_build_milliseconds +=
                candidate.limits.program_build_milliseconds;

            auto validation = execute(lhs, rhs, tile_size);
            consume_result(validation.first);
            result.validation =
                validate_matrices(reference, validation.first, options.tolerances);
            result.validation_performed = true;
            result.gpu_reference_validation =
                validate_matrices(gpu_reference.first, validation.first,
                                  options.tolerances);
            if (!result.validation.passed ||
                !result.gpu_reference_validation.passed) {
                const bool cpu_validation_failed = !result.validation.passed;
                if (cpu_validation_failed) {
                    result.validation.message =
                        "CPU reference validation failed: " +
                        result.validation.message;
                } else {
                    result.validation.passed = false;
                    result.validation.message =
                        "Naive OpenCL reference validation failed: " +
                        result.gpu_reference_validation.message;
                }
                result.gpu_tile_size = tile_size;
                return result;
            }

            candidate.cpu_validation = result.validation;
            candidate.gpu_validation = result.gpu_reference_validation;
            for (std::size_t iteration = 0; iteration < options.warmup_iterations;
                 ++iteration) {
                auto warmup = execute(lhs, rhs, tile_size);
                consume_result(warmup.first);
            }
            candidate.h2d.reserve(options.repetitions);
            candidate.kernel.reserve(options.repetitions);
            candidate.d2h.reserve(options.repetitions);
            candidate.operation_end_to_end.reserve(options.repetitions);
            candidate.end_to_end.reserve(options.repetitions);
            for (std::size_t repetition = 0; repetition < options.repetitions;
                 ++repetition) {
                auto timed = execute(lhs, rhs, tile_size);
                consume_result(timed.first);
                candidate.h2d.push_back(timed.second.host_to_device_ms);
                candidate.kernel.push_back(timed.second.kernel_ms);
                candidate.d2h.push_back(timed.second.device_to_host_ms);
                candidate.operation_end_to_end.push_back(
                    timed.second.end_to_end_ms);

                const Clock::time_point end_to_end_start = Clock::now();
                auto inputs = generate_inputs(
                    options.rows, options.inner, options.cols, options.seed);
                auto end_to_end = execute(inputs.first, inputs.second, tile_size);
                candidate.end_to_end.push_back(
                    elapsed_milliseconds(end_to_end_start, Clock::now()));
                consume_result(end_to_end.first);
                candidate.buffers_reused = end_to_end.second.buffers_reused;
            }
            measured_candidates.push_back(std::move(candidate));
        }
        if (options.tune_opencl_workgroup) {
            result.tuning_milliseconds =
                elapsed_milliseconds(tuning_start, Clock::now());
        }
        if (measured_candidates.empty()) {
            throw std::invalid_argument(
                "No supported OpenCL tile configuration was found among 8, 16, and 32");
        }

        const auto selected = std::min_element(
            measured_candidates.begin(), measured_candidates.end(),
            [](const CandidateResult& left, const CandidateResult& right) {
                return summarize(left.kernel).median < summarize(right.kernel).median;
            });
        result.validation = selected->cpu_validation;
        result.gpu_reference_validation = selected->gpu_validation;
        result.gpu_tile_size = selected->tile_size;
        result.gpu_kernel_limits = selected->limits;
        result.gpu_global_work_rows =
            ((options.rows + selected->tile_size - 1) / selected->tile_size) *
            selected->tile_size;
        result.gpu_global_work_cols =
            ((options.cols + selected->tile_size - 1) / selected->tile_size) *
            selected->tile_size;
        result.gpu_local_work_rows = selected->tile_size;
        result.gpu_local_work_cols = selected->tile_size;
        result.gpu_buffers_reused = selected->buffers_reused;
        result.opencl_host_to_device = summarize(selected->h2d);
        result.opencl_kernel = summarize(selected->kernel);
        result.opencl_device_to_host = summarize(selected->d2h);
        result.opencl_operation_end_to_end =
            summarize(selected->operation_end_to_end);
        result.computation = result.opencl_kernel;
        result.end_to_end = summarize(selected->end_to_end);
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
    case Algorithm::opencl_tiled:
        return "opencl_tiled";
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
    case Algorithm::opencl_tiled:
        return "opencl_tiled";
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
    case Algorithm::opencl_tiled:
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
    case Algorithm::opencl_tiled:
        return "OpenCL GPU is unavailable; CPU execution was not substituted";
    default:
        return "Algorithm is unavailable";
    }
}

std::vector<Algorithm> all_algorithms() {
    return {Algorithm::naive, Algorithm::ikj, Algorithm::tiled,
            Algorithm::parallel, Algorithm::openmp, Algorithm::simd,
            Algorithm::opencl, Algorithm::opencl_tiled};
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
    if (options.workload != Workload::matmul)
        throw std::invalid_argument("Use run_workload for non-matmul benchmarks");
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
        if (algorithm == Algorithm::opencl_tiled &&
            std::find(requested.begin(), requested.end(), Algorithm::opencl) ==
                requested.end()) {
            requested.push_back(Algorithm::opencl);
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
    const auto naive_gpu = std::find_if(
        report.results.begin(), report.results.end(),
        [](const BenchmarkResult& result) {
            return result.algorithm == Algorithm::opencl;
        });
    double fastest_cpu_end_to_end = 0.0;
    for (const BenchmarkResult& result : report.results) {
        if (result.algorithm == Algorithm::opencl ||
            result.algorithm == Algorithm::opencl_tiled ||
            !result.performance_measured || !result.validation.passed) {
            continue;
        }
        if (fastest_cpu_end_to_end == 0.0 ||
            result.end_to_end.median < fastest_cpu_end_to_end) {
            fastest_cpu_end_to_end = result.end_to_end.median;
        }
    }
    if (baseline.performance_measured && baseline.validation.passed) {
        for (BenchmarkResult& result : report.results) {
            if (result.performance_measured && result.validation.passed) {
                if (!is_opencl_algorithm(result.algorithm)) {
                    result.speedup =
                        calculate_speedup(baseline.computation.mean,
                                          result.computation.mean);
                    result.speedup_available = true;
                }
            }
        }
    }
    if (naive_gpu != report.results.end() &&
        naive_gpu->performance_measured && naive_gpu->validation.passed) {
        for (BenchmarkResult& result : report.results) {
            if (!is_opencl_algorithm(result.algorithm) ||
                !result.performance_measured || !result.validation.passed) {
                continue;
            }
            result.opencl_kernel_speedup = calculate_speedup(
                naive_gpu->opencl_kernel.median, result.opencl_kernel.median);
            result.opencl_kernel_speedup_available = true;
            result.opencl_end_to_end_speedup = calculate_speedup(
                naive_gpu->end_to_end.median, result.end_to_end.median);
            result.opencl_end_to_end_speedup_available = true;
            if (baseline.performance_measured && baseline.validation.passed) {
                result.opencl_vs_naive_cpu_speedup = calculate_speedup(
                    baseline.end_to_end.median, result.end_to_end.median);
                result.opencl_vs_naive_cpu_speedup_available = true;
            }
            if (fastest_cpu_end_to_end > 0.0) {
                result.opencl_vs_fastest_cpu_speedup = calculate_speedup(
                    fastest_cpu_end_to_end, result.end_to_end.median);
                result.opencl_vs_fastest_cpu_speedup_available = true;
            }
        }
    }
    return report;
}

namespace {
struct Inputs {
    std::vector<float> a, b;
};
Inputs generate_workload(Shape shape, std::uint32_t seed) {
    std::mt19937 random(seed);
    Inputs data;
    auto fill = [&](std::vector<float>& values, std::size_t count) {
        values.resize(count);
        for (auto& value : values) {
            // Signed binary fractions keep tree reductions reproducible across devices.
            if (shape.reduction())
                value = (static_cast<int>(random() % 33) - 16) / 16.f;
            else if (shape.kind >= Workload::grayscale)
                value = static_cast<float>(random() >> 24) / 255.f;
            else
                value = next_input_value(random);
        }
    };
    fill(data.a, shape.count() * shape.channels());
    if (shape.binary())
        fill(data.b, shape.count());
    return data;
}

void workload_rates(Shape shape, BenchmarkResult& result) {
    const auto n = static_cast<double>(shape.count());
    const double seconds = result.computation.mean / 1000;
    const double words =
        n * (shape.channels() + static_cast<int>(shape.binary())) + (shape.reduction() ? 1 : n);
    result.million_items_per_second = n / (seconds * 1e6);
    result.effective_gb_per_second = words * sizeof(float) / (seconds * 1e9);
    double operations = 0;
    switch (shape.kind) {
    case Workload::add:
    case Workload::multiply:
        operations = n;
        break;
    case Workload::sum:
        operations = n - 1;
        break;
    case Workload::dot:
        operations = 2 * n - 1;
        break;
    case Workload::grayscale:
        operations = 5 * n;
        break;
    case Workload::blur:
        operations = 9 * n;
        break;
    default:
        result.has_flops = false;
        return;
    }
    result.gflops = operations / (seconds * 1e9);
}
} // namespace

BenchmarkReport run_workload(BenchmarkOptions options, bool include_opencl) {
    Shape shape{options.workload, options.rows, options.cols};
    shape.count();
    options.inner = 1;
    options.reuse_opencl_buffers = false;
    validate_options(options);
    if (options.tune_opencl_workgroup)
        throw std::invalid_argument("Tuning requires matmul");
    BenchmarkReport report{collect_metadata(), options, {}};
    const auto start = Clock::now();
    const auto data = generate_workload(shape, options.seed);
    const double initialization = elapsed_milliseconds(start, Clock::now());
    const auto reference = cpu::execute(shape, data.a, data.b);
    std::vector<Algorithm> algorithms{Algorithm::naive};
    if (options.thread_count > 1)
        algorithms.push_back(Algorithm::parallel);
    if (include_opencl)
        algorithms.push_back(Algorithm::opencl);
    double best_cpu = 0;
    for (auto algorithm : algorithms) {
        report.results.emplace_back();
        auto& result = report.results.back();
        result.algorithm = algorithm;
        const bool device = algorithm == Algorithm::opencl;
        result.available = !device || gpu::opencl_available();
        if (!result.available) {
            result.unavailable_reason = algorithm_unavailable_reason(algorithm);
            continue;
        }
        const auto threads = algorithm == Algorithm::parallel ? options.thread_count : 1;
        std::optional<gpu::OpenCLBackend> backend;
        if (device)
            backend.emplace();
        auto execute = [&](const Inputs& input) {
            if (device) {
                return backend->execute(shape, input.a, input.b);
            }
            return std::make_pair(cpu::execute(shape, input.a, input.b, threads),
                                  gpu::OpenCLTiming{});
        };
        auto checked = execute(data);
        result.validation = validate_matrices(reference, checked.first, options.tolerances);
        result.validation_performed = true;
        if (!result.validation.passed)
            continue;
        result.initialization_milliseconds = initialization;
        if (device) {
            const auto& info = checked.second;
            result.gpu_device = backend->device_info();
            result.gpu_program_build_milliseconds = info.program_build_ms;
            result.initialization_milliseconds +=
                backend->initialization_milliseconds() + info.program_build_ms;
            result.gpu_kernel_limits = info.kernel_limits;
            result.gpu_global_work_rows = info.global_work_rows;
            result.gpu_global_work_cols = info.global_work_cols;
            result.gpu_local_work_rows = info.local_work_rows;
            result.gpu_local_work_cols = info.local_work_cols;
        }
        for (std::size_t i = 0; i < options.warmup_iterations; ++i)
            consume_result(execute(data).first);
        std::vector<double> computation, total, writes, reads, operation;
        for (std::size_t i = 0; i < options.repetitions; ++i) {
            const auto begin = Clock::now();
            auto measured = execute(data);
            const auto duration = elapsed_milliseconds(begin, Clock::now());
            consume_result(measured.first);
            computation.push_back(device ? measured.second.kernel_ms : duration);
            if (device) {
                writes.push_back(measured.second.host_to_device_ms);
                reads.push_back(measured.second.device_to_host_ms);
                operation.push_back(measured.second.end_to_end_ms);
            }
            const auto before_input = Clock::now();
            const auto fresh = generate_workload(shape, options.seed);
            auto full = execute(fresh);
            total.push_back(elapsed_milliseconds(before_input, Clock::now()));
            consume_result(full.first);
        }
        result.computation = summarize(computation);
        result.end_to_end = summarize(total);
        if (result.computation.mean <= 0 || result.end_to_end.median <= 0)
            throw std::runtime_error("Timer resolution insufficient for workload");
        result.performance_measured = true;
        workload_rates(shape, result);
        if (!device) {
            if (!best_cpu || result.end_to_end.median < best_cpu)
                best_cpu = result.end_to_end.median;
        } else {
            result.opencl_kernel = result.computation;
            result.opencl_host_to_device = summarize(writes);
            result.opencl_device_to_host = summarize(reads);
            result.opencl_operation_end_to_end = summarize(operation);
            if (best_cpu > 0) {
                result.opencl_vs_fastest_cpu_speedup =
                    calculate_speedup(best_cpu, result.end_to_end.median);
                result.opencl_vs_fastest_cpu_speedup_available = true;
            }
            if (report.results.front().performance_measured) {
                result.opencl_vs_naive_cpu_speedup = calculate_speedup(
                    report.results.front().end_to_end.median, result.end_to_end.median);
                result.opencl_vs_naive_cpu_speedup_available = true;
            }
        }
    }
    return report;
}

} // namespace gpuforge::benchmark
