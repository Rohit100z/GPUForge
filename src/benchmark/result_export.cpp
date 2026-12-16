#include "gpuforge/benchmark/result_export.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <string>

namespace gpuforge::benchmark {
namespace {

bool is_opencl_algorithm(Algorithm algorithm) {
    return algorithm == Algorithm::opencl ||
           algorithm == Algorithm::opencl_tiled;
}

void prepare_output_path(const std::filesystem::path& path) {
    if (path.empty()) {
        throw std::invalid_argument("Benchmark output path must not be empty");
    }
    const std::filesystem::path parent = path.parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent);
    }
}

std::ofstream open_output(const std::filesystem::path& path) {
    prepare_output_path(path);
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) {
        throw std::runtime_error("Unable to open benchmark output file: " + path.string());
    }
    output << std::setprecision(17);
    return output;
}

void write_json_string(std::ostream& output, const std::string& value) {
    output << '"';
    for (unsigned char character : value) {
        switch (character) {
        case '"':
            output << "\\\"";
            break;
        case '\\':
            output << "\\\\";
            break;
        case '\b':
            output << "\\b";
            break;
        case '\f':
            output << "\\f";
            break;
        case '\n':
            output << "\\n";
            break;
        case '\r':
            output << "\\r";
            break;
        case '\t':
            output << "\\t";
            break;
        default:
            if (character < 0x20U) {
                constexpr char hex[] = "0123456789abcdef";
                output << "\\u00" << hex[character >> 4U] << hex[character & 0x0FU];
            } else {
                output << static_cast<char>(character);
            }
            break;
        }
    }
    output << '"';
}

void write_json_number(std::ostream& output, double value) {
    if (std::isfinite(value)) {
        output << value;
    } else {
        output << "null";
    }
}

void write_json_statistics(std::ostream& output, const SummaryStatistics& statistics) {
    output << "{\"sample_count\":" << statistics.sample_count
           << ",\"minimum_ms\":";
    write_json_number(output, statistics.minimum);
    output << ",\"maximum_ms\":";
    write_json_number(output, statistics.maximum);
    output << ",\"mean_ms\":";
    write_json_number(output, statistics.mean);
    output << ",\"median_ms\":";
    write_json_number(output, statistics.median);
    output << ",\"standard_deviation_ms\":";
    write_json_number(output, statistics.standard_deviation);
    output << '}';
}

void write_json_validation_values(std::ostream& output,
                                  const ValidationResult& validation,
                                  bool validation_performed) {
    output << "{\"status\":";
    write_json_string(output, validation_performed
                                  ? (validation.passed ? "passed" : "failed")
                                  : "not_run");
    output << ",\"dimensions_match\":";
    output << (validation_performed && validation.dimensions_match ? "true" : "false");
    output << ",\"contains_non_finite\":";
    output << (validation.contains_non_finite ? "true" : "false");
    output << ",\"elements_compared\":" << validation.elements_compared
           << ",\"maximum_absolute_error\":";
    if (validation_performed) {
        write_json_number(output, validation.maximum_absolute_error);
    } else {
        output << "null";
    }
    output << ",\"mean_absolute_error\":";
    if (validation_performed) {
        write_json_number(output, validation.mean_absolute_error);
    } else {
        output << "null";
    }
    output << ",\"mean_squared_error\":";
    if (validation_performed) {
        write_json_number(output, validation.mean_squared_error);
    } else {
        output << "null";
    }
    output << ",\"root_mean_squared_error\":";
    if (validation_performed) {
        write_json_number(output, validation.root_mean_squared_error);
    } else {
        output << "null";
    }
    output << ",\"maximum_relative_error\":";
    if (validation_performed) {
        write_json_number(output, validation.maximum_relative_error);
    } else {
        output << "null";
    }
    output << ",\"message\":";
    write_json_string(output, validation.message);
    output << '}';
}

void write_json_validation(std::ostream& output, const BenchmarkResult& result) {
    write_json_validation_values(output, result.validation,
                                 result.validation_performed);
}

void write_json_gpu_configuration(std::ostream& output,
                                  const BenchmarkResult& result) {
    if (!is_opencl_algorithm(result.algorithm) || !result.available) {
        output << "null";
        return;
    }
    const gpu::OpenCLDeviceInfo& device = result.gpu_device;
    const gpu::OpenCLKernelLimits& limits = result.gpu_kernel_limits;
    output << "{\"device_name\":";
    write_json_string(output, device.device_name);
    output << ",\"device_vendor\":";
    write_json_string(output, device.device_vendor);
    output << ",\"device_version\":";
    write_json_string(output, device.device_version);
    output << ",\"driver_version\":";
    write_json_string(output, device.driver_version);
    output << ",\"global_memory_bytes\":" << device.global_memory_bytes
           << ",\"maximum_allocation_bytes\":" << device.max_alloc_bytes
           << ",\"local_memory_bytes\":" << device.local_memory_bytes
           << ",\"device_max_work_group_size\":"
           << device.max_work_group_size
           << ",\"device_max_work_item_sizes\":[";
    for (std::size_t index = 0; index < device.max_work_item_sizes.size(); ++index) {
        if (index != 0) {
            output << ',';
        }
        output << device.max_work_item_sizes[index];
    }
    output << "],\"tile_size\":" << result.gpu_tile_size
           << ",\"global_work_size\":[" << result.gpu_global_work_rows << ','
           << result.gpu_global_work_cols << ']'
           << ",\"local_work_size\":[" << result.gpu_local_work_rows << ','
           << result.gpu_local_work_cols << ']'
           << ",\"kernel_max_work_group_size\":"
           << limits.max_work_group_size
           << ",\"kernel_preferred_work_group_size_multiple\":"
           << limits.preferred_work_group_size_multiple
           << ",\"kernel_local_memory_bytes\":"
           << limits.local_memory_bytes
           << ",\"required_local_memory_bytes\":"
           << limits.required_local_memory_bytes
           << ",\"buffers_reused\":"
           << (result.gpu_buffers_reused ? "true" : "false")
           << ",\"program_build_ms\":";
    write_json_number(output, result.gpu_program_build_milliseconds);
    output << ",\"tuning_ms\":";
    write_json_number(output, result.tuning_milliseconds);
    output << ",\"kernel_speedup\":";
    if (result.opencl_kernel_speedup_available) {
        write_json_number(output, result.opencl_kernel_speedup);
    } else {
        output << "null";
    }
    output << ",\"end_to_end_speedup_vs_naive_gpu\":";
    if (result.opencl_end_to_end_speedup_available) {
        write_json_number(output, result.opencl_end_to_end_speedup);
    } else {
        output << "null";
    }
    output << ",\"end_to_end_speedup_vs_naive_cpu\":";
    if (result.opencl_vs_naive_cpu_speedup_available) {
        write_json_number(output, result.opencl_vs_naive_cpu_speedup);
    } else {
        output << "null";
    }
    output << ",\"end_to_end_speedup_vs_fastest_cpu\":";
    if (result.opencl_vs_fastest_cpu_speedup_available) {
        write_json_number(output, result.opencl_vs_fastest_cpu_speedup);
    } else {
        output << "null";
    }
    output << '}';
}

std::string csv_escape(const std::string& value) {
    std::string escaped = "\"";
    for (char character : value) {
        if (character == '"') {
            escaped += "\"\"";
        } else {
            escaped += character;
        }
    }
    escaped += '"';
    return escaped;
}

void write_csv_field(std::ostream& output, const std::string& value) {
    output << csv_escape(value);
}

void write_csv_optional_number(std::ostream& output, bool available, double value) {
    if (available && std::isfinite(value)) {
        output << value;
    }
}

void write_json(const BenchmarkReport& report, const std::filesystem::path& path) {
    std::ofstream output = open_output(path);
    const BenchmarkMetadata& metadata = report.metadata;
    const BenchmarkOptions& options = report.options;
    const bool includes_opencl = std::any_of(
        report.results.begin(), report.results.end(),
        [](const BenchmarkResult& result) {
            return is_opencl_algorithm(result.algorithm);
        });

    output << "{\n  \"schema_version\": " << (options.workload == Workload::matmul ? 3 : 4) << ",\n  \"metadata\": {\n"
           << "    \"timestamp_utc\": ";
    write_json_string(output, metadata.timestamp_utc);
    output << ",\n    \"gpuforge_version\": ";
    write_json_string(output, metadata.gpuforge_version);
    output << ",\n    \"git_commit\": ";
    write_json_string(output, metadata.git_commit);
    output << ",\n    \"operating_system\": ";
    write_json_string(output, metadata.operating_system);
    output << ",\n    \"cpu_model\": ";
    write_json_string(output, metadata.cpu_model);
    output << ",\n    \"logical_cpu_count\": ";
    if (metadata.logical_cpu_count == 0) {
        output << "null";
    } else {
        output << metadata.logical_cpu_count;
    }
    output << ",\n    \"compiler\": ";
    write_json_string(output, metadata.compiler);
    output << ",\n    \"compiler_version\": ";
    write_json_string(output, metadata.compiler_version);
    output << ",\n    \"build_configuration\": ";
    write_json_string(output, metadata.build_configuration);
    output << "\n  },\n  \"configuration\": {\n"
           << "    \"workload\": \"" << workload_name(options.workload) << "\",\n"
           << "    \"backend\": ";
    write_json_string(output, includes_opencl ? "mixed" : "cpu");
    output << ",\n"
           << "    \"rows\": " << options.rows << ",\n"
           << "    \"inner\": " << options.inner << ",\n"
           << "    \"cols\": " << options.cols << ",\n"
           << "    \"thread_count\": " << options.thread_count << ",\n"
           << "    \"tile_size\": " << options.tile_size << ",\n"
           << "    \"warmup_iterations\": " << options.warmup_iterations << ",\n"
           << "    \"repetitions\": " << options.repetitions << ",\n"
           << "    \"seed\": " << options.seed << ",\n"
           << "    \"tune_opencl_workgroup\": "
           << (options.tune_opencl_workgroup ? "true" : "false") << ",\n"
           << "    \"reuse_opencl_buffers\": "
           << (options.reuse_opencl_buffers ? "true" : "false") << ",\n"
           << "    \"absolute_tolerance\": ";
    write_json_number(output, options.tolerances.absolute);
    output << ",\n    \"relative_tolerance\": ";
    write_json_number(output, options.tolerances.relative);
    output << "\n  },\n  \"results\": [";

    for (std::size_t index = 0; index < report.results.size(); ++index) {
        const BenchmarkResult& result = report.results[index];
        output << (index == 0 ? "\n" : ",\n")
               << "    {\"algorithm\": ";
        write_json_string(output, algorithm_name(result.algorithm));
        output << ", \"execution_mode\": ";
        write_json_string(output, algorithm_execution_mode(result.algorithm));
        output << ", \"available\": " << (result.available ? "true" : "false")
               << ", \"unavailable_reason\": ";
        if (result.unavailable_reason.empty()) {
            output << "null";
        } else {
            write_json_string(output, result.unavailable_reason);
        }
        output << ", \"validation\": ";
        write_json_validation(output, result);
        output << ", \"gpu_reference_validation\": ";
        if (result.algorithm == Algorithm::opencl_tiled) {
            write_json_validation_values(output, result.gpu_reference_validation,
                                         result.validation_performed);
        } else {
            output << "null";
        }
        output << ", \"gpu_configuration\": ";
        write_json_gpu_configuration(output, result);
        output << ", \"timing\": ";
        if (result.performance_measured) {
            output << "{\"initialization_ms\":";
            write_json_number(output, result.initialization_milliseconds);
            output << ",\"computation\":";
            write_json_statistics(output, result.computation);
            output << ",\"end_to_end\":";
            write_json_statistics(output, result.end_to_end);
            if (is_opencl_algorithm(result.algorithm)) {
                output << ",\"opencl_host_to_device\":";
                write_json_statistics(output, result.opencl_host_to_device);
                output << ",\"opencl_kernel\":";
                write_json_statistics(output, result.opencl_kernel);
                output << ",\"opencl_device_to_host\":";
                write_json_statistics(output, result.opencl_device_to_host);
            }
            if (is_opencl_algorithm(result.algorithm)) {
                output << ",\"opencl_operation_end_to_end\":";
                write_json_statistics(output, result.opencl_operation_end_to_end);
            }
            output << '}';
        } else {
            output << "null";
        }
        const bool valid = result.performance_measured && result.validation.passed;
        if (options.workload != Workload::matmul) {
            output << ", \"million_items_per_second\":";
            if (valid) write_json_number(output, result.million_items_per_second);
            else output << "null";
            output << ", \"effective_gb_per_second\":";
            if (valid) write_json_number(output, result.effective_gb_per_second);
            else output << "null";
        }
        output << ", \"gflops\":";
        if (valid && result.has_flops) {
            write_json_number(output, result.gflops);
        } else {
            output << "null";
        }
        output << ", \"speedup\":";
        if (result.speedup_available) {
            write_json_number(output, result.speedup);
        } else {
            output << "null";
        }
        output << ", \"gpu_kernel_speedup\":";
        if (result.opencl_kernel_speedup_available) {
            write_json_number(output, result.opencl_kernel_speedup);
        } else {
            output << "null";
        }
        output << ", \"gpu_end_to_end_speedup\":";
        if (result.opencl_end_to_end_speedup_available) {
            write_json_number(output, result.opencl_end_to_end_speedup);
        } else {
            output << "null";
        }
        output << '}';
    }
    if (!report.results.empty()) {
        output << '\n';
    }
    output << "  ]\n}\n";
    if (!output) {
        throw std::runtime_error("Failed while writing benchmark JSON: " + path.string());
    }
}

void write_csv(const BenchmarkReport& report, const std::filesystem::path& path) {
    std::ofstream output = open_output(path);
    output
        << "schema_version,timestamp_utc,gpuforge_version,git_commit,operating_system,"
           "cpu_model,logical_cpu_count,compiler,compiler_version,build_configuration,"
           "workload,backend,algorithm,execution_mode,available,unavailable_reason,"
           "rows,inner,cols,thread_count,tile_size,warmup_iterations,repetitions,seed,"
           "absolute_tolerance,relative_tolerance,initialization_ms,"
           "computation_sample_count,computation_minimum_ms,computation_maximum_ms,"
           "computation_mean_ms,computation_median_ms,computation_standard_deviation_ms,"
           "end_to_end_mean_ms,opencl_host_to_device_mean_ms,opencl_kernel_mean_ms,"
           "opencl_device_to_host_mean_ms,gflops,speedup,validation_status,dimensions_match,"
           "contains_non_finite,elements_compared,maximum_absolute_error,"
           "mean_absolute_error,mean_squared_error,root_mean_squared_error,"
           "maximum_relative_error,validation_message,"
           "gpu_reference_validation_status,opencl_operation_end_to_end_mean_ms,"
           "tune_opencl_workgroup,reuse_opencl_buffers,gpu_device_name,gpu_device_vendor,"
           "gpu_device_version,gpu_driver_version,gpu_global_memory_bytes,"
           "gpu_max_allocation_bytes,gpu_device_local_memory_bytes,"
           "gpu_device_max_work_group_size,gpu_max_work_item_sizes,gpu_tile_size,"
           "gpu_global_work_rows,gpu_global_work_cols,gpu_local_work_rows,"
           "gpu_local_work_cols,gpu_kernel_max_work_group_size,"
           "gpu_kernel_preferred_work_group_size_multiple,gpu_kernel_local_memory_bytes,"
           "gpu_required_local_memory_bytes,gpu_program_build_ms,tuning_ms,"
           "gpu_buffers_reused,gpu_kernel_speedup,gpu_end_to_end_speedup,"
           "gpu_end_to_end_speedup_vs_naive_cpu,gpu_end_to_end_speedup_vs_fastest_cpu";
    if (report.options.workload != Workload::matmul)
        output << ",million_items_per_second,effective_gb_per_second,end_to_end_median_ms";
    output << '\n';
    for (const BenchmarkResult& result : report.results) {
        const BenchmarkMetadata& metadata = report.metadata;
        const BenchmarkOptions& options = report.options;
        const ValidationResult& validation = result.validation;
        output << (options.workload == Workload::matmul ? "3," : "4,");
        write_csv_field(output, metadata.timestamp_utc);
        output << ',';
        write_csv_field(output, metadata.gpuforge_version);
        output << ',';
        write_csv_field(output, metadata.git_commit);
        output << ',';
        write_csv_field(output, metadata.operating_system);
        output << ',';
        write_csv_field(output, metadata.cpu_model);
        output << ',';
        if (metadata.logical_cpu_count != 0) {
            output << metadata.logical_cpu_count;
        }
        output << ',';
        write_csv_field(output, metadata.compiler);
        output << ',';
        write_csv_field(output, metadata.compiler_version);
        output << ',';
        write_csv_field(output, metadata.build_configuration);
        output << ',' << workload_name(options.workload) << ','
               << (is_opencl_algorithm(result.algorithm) ? "opencl" : "cpu") << ',';
        write_csv_field(output, algorithm_name(result.algorithm));
        output << ',';
        write_csv_field(output, algorithm_execution_mode(result.algorithm));
        output << ',' << (result.available ? "true" : "false") << ',';
        write_csv_field(output, result.unavailable_reason);
        output << ',' << options.rows << ',' << options.inner << ',' << options.cols
               << ',' << options.thread_count << ',' << options.tile_size << ','
               << options.warmup_iterations << ',' << options.repetitions << ','
               << options.seed << ',' << options.tolerances.absolute << ','
               << options.tolerances.relative << ',';
        write_csv_optional_number(output, result.performance_measured,
                                  result.initialization_milliseconds);
        output << ',';
        if (result.performance_measured) {
            output << result.computation.sample_count << ','
                   << result.computation.minimum << ',' << result.computation.maximum
                   << ',' << result.computation.mean << ',' << result.computation.median
                   << ',' << result.computation.standard_deviation << ','
                   << result.end_to_end.mean << ',';
            if (is_opencl_algorithm(result.algorithm)) {
                output << result.opencl_host_to_device.mean << ','
                       << result.opencl_kernel.mean << ','
                       << result.opencl_device_to_host.mean << ',';
            } else {
                output << ",,,";
            }
            write_csv_optional_number(output, result.has_flops, result.gflops);
            output << ',';
            write_csv_optional_number(output, result.speedup_available, result.speedup);
        } else {
            output << ",,,,,,,,,,,";
        }
        output << ',';
        write_csv_field(output, result.validation_performed
                                    ? (validation.passed ? "passed" : "failed")
                                    : "not_run");
        output << ','
               << (result.validation_performed && validation.dimensions_match ? "true"
                                                                              : "false")
               << ',' << (validation.contains_non_finite ? "true" : "false") << ','
               << validation.elements_compared << ',';
        if (result.validation_performed) {
            write_csv_optional_number(output, true, validation.maximum_absolute_error);
            output << ',';
            write_csv_optional_number(output, true, validation.mean_absolute_error);
            output << ',';
            write_csv_optional_number(output, true, validation.mean_squared_error);
            output << ',';
            write_csv_optional_number(output, true, validation.root_mean_squared_error);
            output << ',';
            write_csv_optional_number(output, true, validation.maximum_relative_error);
        } else {
            output << ",,,,";
        }
        output << ',';
        write_csv_field(output, validation.message);
        output << ',';
        if (result.algorithm == Algorithm::opencl_tiled &&
            result.validation_performed) {
            write_csv_field(output, result.gpu_reference_validation.passed
                                        ? "passed"
                                        : "failed");
        }
        output << ',';
        write_csv_optional_number(
            output, result.performance_measured &&
                        is_opencl_algorithm(result.algorithm),
            result.opencl_operation_end_to_end.mean);
        output << ',' << (options.tune_opencl_workgroup ? "true" : "false")
               << ',' << (options.reuse_opencl_buffers ? "true" : "false") << ',';
        const gpu::OpenCLDeviceInfo& device = result.gpu_device;
        const gpu::OpenCLKernelLimits& limits = result.gpu_kernel_limits;
        const bool gpu_config_available =
            is_opencl_algorithm(result.algorithm) && result.available;
        write_csv_field(output, device.device_name);
        output << ',';
        write_csv_field(output, device.device_vendor);
        output << ',';
        write_csv_field(output, device.device_version);
        output << ',';
        write_csv_field(output, device.driver_version);
        output << ',';
        if (gpu_config_available) {
            output << device.global_memory_bytes << ','
                   << device.max_alloc_bytes << ','
                   << device.local_memory_bytes << ','
                   << device.max_work_group_size << ',';
        } else {
            output << ",,,,";
        }
        std::string work_item_sizes;
        if (gpu_config_available) {
            work_item_sizes = "[";
            for (std::size_t index = 0;
                 index < device.max_work_item_sizes.size(); ++index) {
                if (index != 0) {
                    work_item_sizes += ',';
                }
                work_item_sizes += std::to_string(device.max_work_item_sizes[index]);
            }
            work_item_sizes += ']';
        }
        write_csv_field(output, work_item_sizes);
        output << ',';
        if (gpu_config_available && result.gpu_tile_size != 0) {
            output << result.gpu_tile_size;
        }
        output << ',';
        if (gpu_config_available) {
            output << result.gpu_global_work_rows << ','
                   << result.gpu_global_work_cols << ','
                   << result.gpu_local_work_rows << ','
                   << result.gpu_local_work_cols << ','
                   << limits.max_work_group_size << ','
                   << limits.preferred_work_group_size_multiple << ','
                   << limits.local_memory_bytes << ','
                   << limits.required_local_memory_bytes << ',';
            write_csv_optional_number(output, true,
                                      result.gpu_program_build_milliseconds);
            output << ',';
            write_csv_optional_number(output, true, result.tuning_milliseconds);
            output << ',' << (result.gpu_buffers_reused ? "true" : "false") << ',';
        } else {
            output << ",,,,,,,,,,,";
        }
        write_csv_optional_number(output, result.opencl_kernel_speedup_available,
                                  result.opencl_kernel_speedup);
        output << ',';
        write_csv_optional_number(output,
                                  result.opencl_end_to_end_speedup_available,
                                  result.opencl_end_to_end_speedup);
        output << ',';
        write_csv_optional_number(output,
                                  result.opencl_vs_naive_cpu_speedup_available,
                                  result.opencl_vs_naive_cpu_speedup);
        output << ',';
        write_csv_optional_number(output,
                                  result.opencl_vs_fastest_cpu_speedup_available,
                                  result.opencl_vs_fastest_cpu_speedup);
        if (options.workload != Workload::matmul) {
            if (result.performance_measured && validation.passed)
                output << ',' << result.million_items_per_second << ','
                       << result.effective_gb_per_second << ',' << result.end_to_end.median;
            else output << ",,,";
        }
        output << '\n';
    }
    if (!output) {
        throw std::runtime_error("Failed while writing benchmark CSV: " + path.string());
    }
}

} // namespace

void export_report(const BenchmarkReport& report, const std::filesystem::path& path,
                   ExportFormat format) {
    if (format == ExportFormat::json) {
        write_json(report, path);
    } else {
        write_csv(report, path);
    }
}

} // namespace gpuforge::benchmark
