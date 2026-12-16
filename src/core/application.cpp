#include "gpuforge/core/application.hpp"

#include "gpuforge/benchmark/benchmark.hpp"
#include "gpuforge/benchmark/metadata.hpp"
#include "gpuforge/benchmark/result_export.hpp"
#include "gpuforge/cpu/matrix_multiplication.hpp"
#include "gpuforge/gpu/opencl_backend.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits>
#include <new>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace gpuforge::core {

namespace {

using gpuforge::benchmark::Algorithm;
using gpuforge::benchmark::BenchmarkOptions;
using gpuforge::benchmark::BenchmarkReport;
using gpuforge::benchmark::ExportFormat;

void print_application_info(std::ostream& output) {
    output << project_name << " " << project_version << '\n';
    output << "High-performance heterogeneous computing suite\n";
}

void print_help(std::ostream& output) {
    output << "Usage: gpuforge [COMMAND] [OPTIONS]\n\n";
    output << "Commands:\n";
    output << "  info                         Show build and hardware information\n";
    output << "  list-workloads               List available workloads\n";
    output << "  list-backends                List available CPU backends\n";
    output << "  benchmark --workload NAME    Benchmark a listed workload (default: matmul)\n\n";
    output << "Benchmark options:\n";
    output << "  --backend cpu|opencl         Select the CPU or OpenCL backend\n";
    output << "  --size N                     Vector length or square side\n";
    output << "  --rows M --inner K --cols N  Omit --inner for transpose and images\n";
    output << "  --algorithm NAME             naive, ikj, tiled, parallel, openmp, simd, opencl, opencl-tiled, all\n";
    output << "  --warmups N                  Warmup iterations (default: 1)\n";
    output << "  --repetitions N              Measured iterations (default: 3)\n";
    output << "  --threads N                  Worker threads (default: 1)\n";
    output << "  --tile-size N                CPU/GPU square tile size (default: 32)\n";
    output << "  --tune-workgroup             Measure supported OpenCL tiles 8, 16, and 32\n";
    output << "  --reuse-buffers on|off       Reuse OpenCL input/output buffers (default: on)\n";
    output << "  --seed N                     Deterministic input seed\n";
    output << "  --output PATH                Export report using the selected format\n";
    output << "  --format json|csv|both       Report format (default: json)\n";
    output << "  --abs-tolerance VALUE        Absolute validation tolerance\n";
    output << "  --rel-tolerance VALUE        Relative validation tolerance\n\n";
    output << "Options:\n";
    output << "  -h, --help                   Display this help message\n";
    output << "  -v, --version                Display the version\n";
}

void print_info(std::ostream& output) {
    const gpuforge::benchmark::BenchmarkMetadata metadata =
        gpuforge::benchmark::collect_metadata();
    output << project_name << " " << project_version << '\n';
    output << "Operating system: " << metadata.operating_system << '\n';
    output << "CPU: " << metadata.cpu_model << '\n';
    output << "Logical CPU count: ";
    if (metadata.logical_cpu_count == 0) {
        output << "unavailable\n";
    } else {
        output << metadata.logical_cpu_count << '\n';
    }
    output << "Compiler: " << metadata.compiler << " " << metadata.compiler_version << '\n';
    output << "Build configuration: " << metadata.build_configuration << '\n';
    output << "Git commit: " << metadata.git_commit << '\n';
    if (gpuforge::gpu::opencl_available()) {
        const std::vector<gpuforge::gpu::OpenCLDeviceInfo> devices =
            gpuforge::gpu::enumerate_opencl_devices();
        if (!devices.empty()) {
            const gpuforge::gpu::OpenCLDeviceInfo& device = devices.front();
            output << "OpenCL platform: " << device.platform_name << '\n';
            output << "OpenCL device: " << device.device_name << '\n';
            output << "OpenCL driver: " << device.driver_version << '\n';
            output << "OpenCL compute units: " << device.compute_units << '\n';
        }
    } else {
        output << "OpenCL GPU: unavailable\n";
    }
}

void print_workloads(std::ostream& output) {
    output << "matmul  Dense float32 matrix multiplication\n";
    for (auto name : workload_names)
        if (name != "matmul") output << name << '\n';
}

void print_backends(std::ostream& output) {
    output << "cpu: available\n";
    output << "openmp: "
           << (gpuforge::cpu::openmp_available()
                   ? "available (OpenMP implementation)"
                   : "unavailable (portable fallback is not reported as OpenMP)")
           << '\n';
    output << "simd: "
           << (gpuforge::cpu::simd_available()
                   ? "available (SSE2 implementation)"
                   : "unavailable (portable fallback is not reported as SIMD)")
           << '\n';
    output << "opencl: "
           << (gpuforge::gpu::opencl_available()
                   ? "available (OpenCL GPU implementation)"
                   : "unavailable (no GPU runtime/device)")
           << '\n';
}

template <typename Integer>
bool parse_unsigned(std::string_view text, Integer& value) {
    static_assert(std::numeric_limits<Integer>::is_integer &&
                  !std::numeric_limits<Integer>::is_signed);
    if (text.empty()) {
        return false;
    }
    unsigned long long parsed = 0;
    const char* const first = text.data();
    const char* const last = first + text.size();
    const auto conversion = std::from_chars(first, last, parsed);
    if (conversion.ec != std::errc{} || conversion.ptr != last ||
        parsed > static_cast<unsigned long long>(std::numeric_limits<Integer>::max())) {
        return false;
    }
    value = static_cast<Integer>(parsed);
    return true;
}

bool parse_double(std::string_view text, double& value) {
    if (text.empty()) {
        return false;
    }
    const std::string owned(text);
    char* end = nullptr;
    const double parsed = std::strtod(owned.c_str(), &end);
    if (end != owned.c_str() + owned.size() || !std::isfinite(parsed)) {
        return false;
    }
    value = parsed;
    return true;
}

bool parse_algorithm(std::string_view value, Algorithm& algorithm, bool& all) {
    all = false;
    if (value == "all") {
        all = true;
    } else if (value == "naive") {
        algorithm = Algorithm::naive;
    } else if (value == "ikj") {
        algorithm = Algorithm::ikj;
    } else if (value == "tiled") {
        algorithm = Algorithm::tiled;
    } else if (value == "parallel") {
        algorithm = Algorithm::parallel;
    } else if (value == "openmp") {
        algorithm = Algorithm::openmp;
    } else if (value == "simd") {
        algorithm = Algorithm::simd;
    } else if (value == "opencl") {
        algorithm = Algorithm::opencl;
    } else if (value == "opencl-tiled") {
        algorithm = Algorithm::opencl_tiled;
    } else {
        return false;
    }
    return true;
}

const char* validation_status(const gpuforge::benchmark::BenchmarkResult& result) {
    if (!result.validation_performed) {
        return "not_run";
    }
    return result.validation.passed ? "passed" : "failed";
}

void print_report(const BenchmarkReport& report, std::ostream& output) {
    const BenchmarkOptions& options = report.options;
    output << std::fixed << std::setprecision(3);
    if (options.workload != Workload::matmul) {
        output << workload_name(options.workload) << ' ' << options.rows << 'x' << options.cols
               << "\nalgorithm,status,compute_median_ms,total_median_ms,Mitems/s,GB/s,GFLOPS,max_abs_error\n";
        output << std::setprecision(6);
        for (const auto& r : report.results) {
            output << benchmark::algorithm_name(r.algorithm) << ',' << validation_status(r);
            if (r.performance_measured) {
                output << ',' << r.computation.median << ',' << r.end_to_end.median << ','
                       << r.million_items_per_second << ',' << r.effective_gb_per_second << ',';
                if (r.has_flops) output << r.gflops;
                output << ',' << r.validation.maximum_absolute_error;
            }
            output << '\n';
        }
        return;
    }
    output << "matmul " << options.rows << 'x' << options.inner << " * "
           << options.inner << 'x' << options.cols << "; warmups="
           << options.warmup_iterations << "; repetitions=" << options.repetitions
           << "; threads=" << options.thread_count << "; tile_size="
           << options.tile_size << "; seed=" << options.seed << '\n';
    output << "algorithm,status,mean_ms,median_ms,gflops,cpu_speedup,max_abs_error,"
              "gpu_tile,kernel_ms,gpu_kernel_speedup,gpu_end_to_end_speedup,"
              "cpu_naive_end_to_end_speedup,cpu_fastest_end_to_end_speedup\n";
    for (const gpuforge::benchmark::BenchmarkResult& result : report.results) {
        output << gpuforge::benchmark::algorithm_name(result.algorithm) << ',';
        if (!result.available) {
            output << "unavailable: " << result.unavailable_reason
                   << ",,,,,,,,,,,\n";
            continue;
        }
        if (!result.performance_measured) {
            output << "validation_failed,,,,,,,,,,,\n";
            continue;
        }
        output << validation_status(result) << ',' << result.computation.mean << ','
               << result.computation.median << ',' << result.gflops << ',';
        if (result.speedup_available) {
            output << result.speedup;
        }
        output << ',' << result.validation.maximum_absolute_error << ',';
        const bool opencl_algorithm =
            result.algorithm == Algorithm::opencl ||
            result.algorithm == Algorithm::opencl_tiled;
        if (opencl_algorithm) {
            if (result.gpu_tile_size != 0) {
                output << result.gpu_tile_size;
            }
            output << ',' << result.opencl_kernel.mean << ',';
            if (result.opencl_kernel_speedup_available) {
                output << result.opencl_kernel_speedup;
            }
            output << ',';
            if (result.opencl_end_to_end_speedup_available) {
                output << result.opencl_end_to_end_speedup;
            }
            output << ',';
            if (result.opencl_vs_naive_cpu_speedup_available) {
                output << result.opencl_vs_naive_cpu_speedup;
            }
            output << ',';
            if (result.opencl_vs_fastest_cpu_speedup_available) {
                output << result.opencl_vs_fastest_cpu_speedup;
            }
        } else {
            output << ",,,,,";
        }
        output << '\n';
    }
}

enum class RequestedFormat {
    json,
    csv,
    both
};

std::filesystem::path formatted_path(std::filesystem::path base,
                                     const char* extension) {
    if (base.has_extension()) {
        base.replace_extension();
    }
    base += extension;
    return base;
}

int run_benchmark_command(int argc, char* argv[], std::ostream& output,
                          std::ostream& error) {
    BenchmarkOptions options;
    std::size_t square_size = 512;
    std::size_t rows = 0;
    std::size_t inner = 0;
    std::size_t cols = 0;
    bool size_was_set = false;
    bool rows_was_set = false;
    bool inner_was_set = false;
    bool cols_was_set = false;
    bool format_was_set = false;
    bool algorithm_all = false;
    bool backend_opencl = false;
    Algorithm selected_algorithm = Algorithm::naive;
    RequestedFormat format = RequestedFormat::json;
    std::filesystem::path output_base;
    bool output_was_set = false;
    std::set<std::string> seen_options;

    for (int index = 2; index < argc; ++index) {
        const std::string_view option(argv[index]);
        if (option.empty() || option.front() != '-') {
            error << "Error: unexpected benchmark argument '" << option << "'.\n";
            return 2;
        }
        if (!seen_options.emplace(option).second) {
            error << "Error: duplicate benchmark option '" << option << "'.\n";
            return 2;
        }
        if (option == "--tune-workgroup") {
            options.tune_opencl_workgroup = true;
            continue;
        }
        if (index + 1 >= argc || argv[index + 1] == nullptr) {
            error << "Error: missing value for '" << option << "'.\n";
            return 2;
        }
        const std::string_view value(argv[++index]);

        if (option == "--workload") {
            const auto found = std::find(workload_names.begin(), workload_names.end(), value);
            if (found == workload_names.end()) {
                error << "Error: unsupported workload '" << value << "'.\n";
                return 2;
            }
            options.workload = static_cast<Workload>(found - workload_names.begin());
        } else if (option == "--backend") {
            if (value == "opencl") {
                backend_opencl = true;
            } else if (value != "cpu") {
                error << "Error: unsupported backend '" << value << "'.\n";
                return 2;
            }
        } else if (option == "--size") {
            if (!parse_unsigned(value, square_size) || square_size == 0) {
                error << "Error: --size must be a positive integer.\n";
                return 2;
            }
            size_was_set = true;
        } else if (option == "--rows") {
            if (!parse_unsigned(value, rows) || rows == 0) {
                error << "Error: --rows must be a positive integer.\n";
                return 2;
            }
            rows_was_set = true;
        } else if (option == "--inner") {
            if (!parse_unsigned(value, inner) || inner == 0) {
                error << "Error: --inner must be a positive integer.\n";
                return 2;
            }
            inner_was_set = true;
        } else if (option == "--cols") {
            if (!parse_unsigned(value, cols) || cols == 0) {
                error << "Error: --cols must be a positive integer.\n";
                return 2;
            }
            cols_was_set = true;
        } else if (option == "--algorithm") {
            if (!parse_algorithm(value, selected_algorithm, algorithm_all)) {
                error << "Error: unsupported algorithm '" << value << "'.\n";
                return 2;
            }
        } else if (option == "--warmups") {
            if (!parse_unsigned(value, options.warmup_iterations)) {
                error << "Error: --warmups must be a non-negative integer.\n";
                return 2;
            }
        } else if (option == "--repetitions") {
            if (!parse_unsigned(value, options.repetitions) || options.repetitions == 0) {
                error << "Error: --repetitions must be a positive integer.\n";
                return 2;
            }
        } else if (option == "--threads") {
            if (!parse_unsigned(value, options.thread_count) || options.thread_count == 0) {
                error << "Error: --threads must be a positive integer.\n";
                return 2;
            }
        } else if (option == "--tile-size") {
            if (!parse_unsigned(value, options.tile_size) || options.tile_size == 0) {
                error << "Error: --tile-size must be a positive integer.\n";
                return 2;
            }
        } else if (option == "--reuse-buffers") {
            if (value == "on") {
                options.reuse_opencl_buffers = true;
            } else if (value == "off") {
                options.reuse_opencl_buffers = false;
            } else {
                error << "Error: --reuse-buffers must be on or off.\n";
                return 2;
            }
        } else if (option == "--seed") {
            if (!parse_unsigned(value, options.seed)) {
                error << "Error: --seed must be an unsigned 32-bit integer.\n";
                return 2;
            }
        } else if (option == "--abs-tolerance") {
            if (!parse_double(value, options.tolerances.absolute) ||
                options.tolerances.absolute < 0.0) {
                error << "Error: --abs-tolerance must be a non-negative finite number.\n";
                return 2;
            }
        } else if (option == "--rel-tolerance") {
            if (!parse_double(value, options.tolerances.relative) ||
                options.tolerances.relative < 0.0) {
                error << "Error: --rel-tolerance must be a non-negative finite number.\n";
                return 2;
            }
        } else if (option == "--output") {
            output_base = std::filesystem::path(value);
            if (output_base.empty()) {
                error << "Error: --output path must not be empty.\n";
                return 2;
            }
            output_was_set = true;
        } else if (option == "--format") {
            format_was_set = true;
            if (value == "json") {
                format = RequestedFormat::json;
            } else if (value == "csv") {
                format = RequestedFormat::csv;
            } else if (value == "both") {
                format = RequestedFormat::both;
            } else {
                error << "Error: --format must be json, csv, or both.\n";
                return 2;
            }
        } else {
            error << "Error: unknown benchmark option '" << option << "'.\n";
            return 2;
        }
    }

    if (size_was_set && (rows_was_set || inner_was_set || cols_was_set)) {
        error << "Error: use either --size or all three rectangular dimensions.\n";
        return 2;
    }
    const bool additional = options.workload != Workload::matmul;
    if (additional) {
        const Shape shape{options.workload, 1, 1};
        if (inner_was_set || rows_was_set != cols_was_set || (shape.vector() && rows_was_set)) {
            error << "Error: use --size N for vectors or --rows M --cols N for images and transpose.\n";
            return 2;
        }
        if (seen_options.count("--tile-size") || seen_options.count("--reuse-buffers") ||
            seen_options.count("--algorithm") || options.tune_opencl_workgroup) {
            error << "Error: algorithm, tile, tuning and buffer options require matmul.\n";
            return 2;
        }
        options.rows = shape.vector() ? 1 : (rows_was_set ? rows : square_size);
        options.cols = cols_was_set ? cols : square_size;
    } else if (rows_was_set || inner_was_set || cols_was_set) {
        if (!rows_was_set || !inner_was_set || !cols_was_set) {
            error << "Error: --rows, --inner, and --cols must be provided together.\n";
            return 2;
        }
        options.rows = rows;
        options.inner = inner;
        options.cols = cols;
    } else {
        options.rows = square_size;
        options.inner = square_size;
        options.cols = square_size;
    }
    if (format_was_set && !output_was_set) {
        error << "Error: --format requires --output.\n";
        return 2;
    }
    if (options.tune_opencl_workgroup && !backend_opencl && !algorithm_all &&
        selected_algorithm != Algorithm::opencl_tiled &&
        selected_algorithm != Algorithm::opencl) {
        error << "Error: --tune-workgroup requires an OpenCL algorithm.\n";
        return 2;
    }

    std::vector<Algorithm> algorithms;
    if (backend_opencl) {
        if (algorithm_all) {
            algorithms = {Algorithm::opencl, Algorithm::opencl_tiled};
        } else if (selected_algorithm == Algorithm::opencl_tiled ||
                   selected_algorithm == Algorithm::tiled) {
            algorithms = {Algorithm::opencl_tiled};
        } else if (options.tune_opencl_workgroup) {
            algorithms = {Algorithm::opencl_tiled};
        } else if (selected_algorithm == Algorithm::opencl ||
                   selected_algorithm == Algorithm::naive) {
            algorithms = {Algorithm::opencl};
        } else {
            error << "Error: --backend opencl supports only --algorithm opencl or naive.\n";
            return 2;
        }
    } else {
        algorithms =
            algorithm_all ? gpuforge::benchmark::all_algorithms()
                          : std::vector<Algorithm>{selected_algorithm};
        if (selected_algorithm == Algorithm::opencl) {
            algorithms = {Algorithm::opencl};
        }
    }
    BenchmarkReport report;
    try {
        report = additional ? benchmark::run_workload(options, backend_opencl)
                            : benchmark::run_benchmark(options, algorithms);
        print_report(report, output);
        if (output_was_set) {
            if (format == RequestedFormat::json || format == RequestedFormat::both) {
                const std::filesystem::path path = formatted_path(output_base, ".json");
                gpuforge::benchmark::export_report(report, path, ExportFormat::json);
                output << "Wrote " << path.string() << '\n';
            }
            if (format == RequestedFormat::csv || format == RequestedFormat::both) {
                const std::filesystem::path path = formatted_path(output_base, ".csv");
                gpuforge::benchmark::export_report(report, path, ExportFormat::csv);
                output << "Wrote " << path.string() << '\n';
            }
        }
    } catch (const std::invalid_argument& exception) {
        error << "Error: " << exception.what() << '\n';
        return 2;
    } catch (const std::length_error& exception) {
        error << "Error: " << exception.what() << '\n';
        return 2;
    } catch (const std::bad_alloc&) {
        error << "Error: insufficient memory for the requested benchmark.\n";
        return 3;
    } catch (const std::filesystem::filesystem_error& exception) {
        error << "Error: " << exception.what() << '\n';
        return 3;
    } catch (const std::runtime_error& exception) {
        error << "Error: " << exception.what() << '\n';
        return 3;
    } catch (const std::exception& exception) {
        error << "Error: " << exception.what() << '\n';
        return 3;
    }

    for (const gpuforge::benchmark::BenchmarkResult& result : report.results) {
        if (result.validation_performed && !result.validation.passed) {
            error << "Error: numerical validation failed for "
                  << gpuforge::benchmark::algorithm_name(result.algorithm) << ": "
                  << result.validation.message << '\n';
            return 3;
        }
    }
    if (!algorithm_all && !report.results.back().available) {
        error << "Error: "
              << gpuforge::benchmark::algorithm_unavailable_reason(
                     report.results.back().algorithm)
              << '\n';
        return 3;
    }
    return 0;
}

} // namespace

int run_application(int argc, char* argv[], std::ostream& output, std::ostream& error) {
    if (argc <= 1) {
        print_application_info(output);
        return 0;
    }

    const std::string_view argument = argv[1];

    if (argument == "benchmark") {
        return run_benchmark_command(argc, argv, output, error);
    }

    if (argc > 2) {
        error << "Error: unexpected extra arguments.\n";
        error << "Run 'gpuforge --help' for usage.\n";
        return 2;
    }

    if (argument == "-h" || argument == "--help") {
        print_help(output);
        return 0;
    }

    if (argument == "-v" || argument == "--version") {
        output << project_name << " " << project_version << '\n';
        return 0;
    }

    if (argument == "info") {
        print_info(output);
        return 0;
    }
    if (argument == "list-workloads") {
        print_workloads(output);
        return 0;
    }
    if (argument == "list-backends") {
        print_backends(output);
        return 0;
    }

    error << "Error: unknown argument '" << argument << "'.\n";
    error << "Run 'gpuforge --help' for usage.\n";
    return 2;
}

} // namespace gpuforge::core
