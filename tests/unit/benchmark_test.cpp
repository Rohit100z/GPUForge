#include "gpuforge/benchmark/benchmark.hpp"
#include "gpuforge/benchmark/result_export.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <string>

namespace {

gpuforge::benchmark::BenchmarkOptions small_options() {
    gpuforge::benchmark::BenchmarkOptions options;
    options.rows = 3;
    options.inner = 5;
    options.cols = 7;
    options.warmup_iterations = 0;
    options.repetitions = 1;
    options.thread_count = 2;
    options.tile_size = 4;
    options.seed = 41;
    return options;
}

std::string read_file(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(input),
                       std::istreambuf_iterator<char>());
}

std::size_t csv_field_count(const std::string& line) {
    std::size_t fields = 1;
    bool quoted = false;
    for (std::size_t index = 0; index < line.size(); ++index) {
        if (line[index] == '"') {
            if (quoted && index + 1 < line.size() && line[index + 1] == '"') {
                ++index;
            } else {
                quoted = !quoted;
            }
        } else if (line[index] == ',' && !quoted) {
            ++fields;
        }
    }
    return fields;
}

class FixedComputationTimer final : public gpuforge::benchmark::ComputationTimer {
public:
    void start() override {
        ++starts;
    }

    double stop_milliseconds() override {
        ++stops;
        return 2.0;
    }

    std::size_t starts = 0;
    std::size_t stops = 0;
};

TEST(BenchmarkStatisticsTest, SummarizesTimingSamples) {
    const auto statistics = gpuforge::benchmark::summarize({1.0, 2.0, 3.0});

    EXPECT_EQ(statistics.sample_count, 3U);
    EXPECT_DOUBLE_EQ(statistics.minimum, 1.0);
    EXPECT_DOUBLE_EQ(statistics.maximum, 3.0);
    EXPECT_DOUBLE_EQ(statistics.mean, 2.0);
    EXPECT_DOUBLE_EQ(statistics.median, 2.0);
    EXPECT_NEAR(statistics.standard_deviation, std::sqrt(2.0 / 3.0), 1.0e-12);
}

TEST(BenchmarkStatisticsTest, UsesMeanOfMiddleSamplesForEvenMedian) {
    const auto statistics = gpuforge::benchmark::summarize({4.0, 1.0, 3.0, 2.0});
    EXPECT_DOUBLE_EQ(statistics.median, 2.5);
}

TEST(BenchmarkStatisticsTest, RejectsEmptyOrNonFiniteSamples) {
    EXPECT_THROW(gpuforge::benchmark::summarize({}), std::invalid_argument);
    EXPECT_THROW(gpuforge::benchmark::summarize(
                     {1.0, std::numeric_limits<double>::infinity()}),
                 std::invalid_argument);
}

TEST(BenchmarkStatisticsTest, CalculatesGflopsFromElapsedMilliseconds) {
    EXPECT_DOUBLE_EQ(gpuforge::benchmark::calculate_gflops(100, 100, 100, 2.0), 1.0);
    EXPECT_THROW(gpuforge::benchmark::calculate_gflops(1, 1, 1, 0.0),
                 std::invalid_argument);
}

TEST(BenchmarkStatisticsTest, CalculatesSpeedupFromMeanTimes) {
    EXPECT_DOUBLE_EQ(gpuforge::benchmark::calculate_speedup(12.0, 3.0), 4.0);
    EXPECT_THROW(gpuforge::benchmark::calculate_speedup(0.0, 3.0),
                 std::invalid_argument);
}

TEST(BenchmarkInputsTest, UsesSeededDeterministicValues) {
    const auto first = gpuforge::benchmark::generate_inputs(3, 5, 7, 42);
    const auto second = gpuforge::benchmark::generate_inputs(3, 5, 7, 42);
    const auto other_seed = gpuforge::benchmark::generate_inputs(3, 5, 7, 43);

    ASSERT_EQ(first.first.size(), second.first.size());
    ASSERT_EQ(first.second.size(), second.second.size());
    for (std::size_t index = 0; index < first.first.size(); ++index) {
        EXPECT_FLOAT_EQ(first.first.data()[index], second.first.data()[index]);
    }
    for (std::size_t index = 0; index < first.second.size(); ++index) {
        EXPECT_FLOAT_EQ(first.second.data()[index], second.second.data()[index]);
    }
    EXPECT_NE(first.first.data()[0], other_seed.first.data()[0]);
}

TEST(BenchmarkRunnerTest, ValidatesAllAvailableAlgorithmsOnRectangularInputs) {
    const auto report =
        gpuforge::benchmark::run_benchmark(small_options(),
                                           gpuforge::benchmark::all_algorithms());

    ASSERT_EQ(report.results.size(), 8U);
    ASSERT_EQ(report.results.front().algorithm, gpuforge::benchmark::Algorithm::naive);
    for (const auto& result : report.results) {
        if (!result.available) {
            EXPECT_FALSE(result.performance_measured);
            EXPECT_FALSE(result.unavailable_reason.empty());
            continue;
        }
        EXPECT_TRUE(result.validation_performed);
        EXPECT_TRUE(result.validation.passed) << result.validation.message;
        EXPECT_TRUE(result.performance_measured);
        EXPECT_GT(result.computation.mean, 0.0);
        EXPECT_GT(result.end_to_end.mean, 0.0);
        EXPECT_GT(result.gflops, 0.0);
        if (result.algorithm == gpuforge::benchmark::Algorithm::opencl ||
            result.algorithm == gpuforge::benchmark::Algorithm::opencl_tiled) {
            EXPECT_FALSE(result.speedup_available);
            EXPECT_TRUE(result.opencl_kernel_speedup_available);
        } else {
            EXPECT_GT(result.speedup, 0.0);
            EXPECT_TRUE(result.speedup_available);
        }
    }
}

TEST(BenchmarkRunnerTest, IncludesNaiveBaselineForSingleOptimizedSelection) {
    const auto report = gpuforge::benchmark::run_benchmark(
        small_options(), {gpuforge::benchmark::Algorithm::tiled});

    ASSERT_EQ(report.results.size(), 2U);
    EXPECT_EQ(report.results[0].algorithm, gpuforge::benchmark::Algorithm::naive);
    EXPECT_EQ(report.results[1].algorithm, gpuforge::benchmark::Algorithm::tiled);
    EXPECT_TRUE(report.results[1].validation.passed);
}

TEST(BenchmarkRunnerTest, ValidatesTiledOpenClAgainstCpuAndNaiveGpu) {
    if (!gpuforge::gpu::opencl_available()) {
        GTEST_SKIP() << "OpenCL GPU execution is unavailable";
    }

    auto options = small_options();
    options.tile_size = 8;
    options.repetitions = 3;
    const auto report = gpuforge::benchmark::run_benchmark(
        options, {gpuforge::benchmark::Algorithm::opencl_tiled});

    ASSERT_EQ(report.results.size(), 3U);
    const auto& naive_gpu = report.results[1];
    const auto& tiled_gpu = report.results[2];
    EXPECT_EQ(naive_gpu.algorithm, gpuforge::benchmark::Algorithm::opencl);
    EXPECT_EQ(tiled_gpu.algorithm, gpuforge::benchmark::Algorithm::opencl_tiled);
    ASSERT_TRUE(tiled_gpu.validation.passed) << tiled_gpu.validation.message;
    EXPECT_TRUE(tiled_gpu.gpu_reference_validation.passed)
        << tiled_gpu.gpu_reference_validation.message;
    EXPECT_TRUE(tiled_gpu.performance_measured);
    EXPECT_EQ(tiled_gpu.gpu_tile_size, 8U);
    EXPECT_TRUE(tiled_gpu.opencl_kernel_speedup_available);
    EXPECT_TRUE(tiled_gpu.opencl_end_to_end_speedup_available);
    ASSERT_TRUE(tiled_gpu.opencl_vs_fastest_cpu_speedup_available);
    EXPECT_DOUBLE_EQ(tiled_gpu.opencl_vs_fastest_cpu_speedup,
                     report.results.front().end_to_end.median / tiled_gpu.end_to_end.median);
    EXPECT_TRUE(tiled_gpu.gpu_buffers_reused);
    EXPECT_DOUBLE_EQ(tiled_gpu.tuning_milliseconds, 0.0);
}

TEST(BenchmarkRunnerTest, SelectsSupportedOpenClTileDuringBoundedTuning) {
    if (!gpuforge::gpu::opencl_available()) {
        GTEST_SKIP() << "OpenCL GPU execution is unavailable";
    }

    auto options = small_options();
    options.tune_opencl_workgroup = true;
    const auto report = gpuforge::benchmark::run_benchmark(
        options, {gpuforge::benchmark::Algorithm::opencl_tiled});

    ASSERT_EQ(report.results.size(), 3U);
    const auto& result = report.results.back();
    ASSERT_TRUE(result.validation.passed) << result.validation.message;
    ASSERT_TRUE(result.gpu_reference_validation.passed)
        << result.gpu_reference_validation.message;
    EXPECT_TRUE(result.gpu_tile_size == 8U || result.gpu_tile_size == 16U ||
                result.gpu_tile_size == 32U);
    EXPECT_GT(result.tuning_milliseconds, 0.0);
    EXPECT_EQ(result.gpu_local_work_rows, result.gpu_tile_size);
    EXPECT_EQ(result.gpu_local_work_cols, result.gpu_tile_size);
}

TEST(BenchmarkRunnerTest, AcceptsAnInjectedComputationTimer) {
    auto options = small_options();
    options.repetitions = 3;
    FixedComputationTimer timer;
    const auto report = gpuforge::benchmark::run_benchmark(
        options, {gpuforge::benchmark::Algorithm::naive}, &timer);

    ASSERT_EQ(report.results.size(), 1U);
    EXPECT_EQ(timer.starts, 3U);
    EXPECT_EQ(timer.stops, 3U);
    EXPECT_DOUBLE_EQ(report.results.front().computation.mean, 2.0);
    EXPECT_DOUBLE_EQ(report.results.front().gflops, 0.000105);
}

TEST(BenchmarkRunnerTest, MarksDisabledOptionalBackendsUnavailable) {
    for (gpuforge::benchmark::Algorithm algorithm :
         {gpuforge::benchmark::Algorithm::openmp,
          gpuforge::benchmark::Algorithm::simd}) {
        if (gpuforge::benchmark::algorithm_available(algorithm)) {
            continue;
        }
        const auto report =
            gpuforge::benchmark::run_benchmark(small_options(), {algorithm});
        ASSERT_EQ(report.results.size(), 2U);
        const auto& result = report.results.back();
        EXPECT_FALSE(result.available);
        EXPECT_FALSE(result.performance_measured);
        EXPECT_FALSE(result.unavailable_reason.empty());
    }
}

TEST(BenchmarkRunnerTest, RejectsInvalidConfigurations) {
    auto options = small_options();
    options.rows = 0;
    EXPECT_THROW(gpuforge::benchmark::run_benchmark(
                     options, {gpuforge::benchmark::Algorithm::naive}),
                 std::invalid_argument);

    options = small_options();
    options.repetitions = 0;
    EXPECT_THROW(gpuforge::benchmark::run_benchmark(
                     options, {gpuforge::benchmark::Algorithm::naive}),
                 std::invalid_argument);

    options = small_options();
    options.tile_size = 0;
    EXPECT_THROW(gpuforge::benchmark::run_benchmark(
                     options, {gpuforge::benchmark::Algorithm::naive}),
                 std::invalid_argument);

    options = small_options();
    options.thread_count = 0;
    EXPECT_THROW(gpuforge::benchmark::run_benchmark(
                     options, {gpuforge::benchmark::Algorithm::naive}),
                 std::invalid_argument);
}

TEST(BenchmarkExportTest, WritesVersionedJsonAndCsvReports) {
    auto report = gpuforge::benchmark::run_benchmark(
        small_options(), {gpuforge::benchmark::Algorithm::naive});
    report.metadata.cpu_model = "Test \"CPU\"";
    report.results.front().speedup_available = false;
    report.results.front().speedup = 4.0;
    const std::filesystem::path base =
        std::filesystem::temp_directory_path() / "gpuforge-benchmark-export-test";
    const std::filesystem::path json_path = base.string() + ".json";
    const std::filesystem::path csv_path = base.string() + ".csv";

    gpuforge::benchmark::export_report(report, json_path,
                                       gpuforge::benchmark::ExportFormat::json);
    gpuforge::benchmark::export_report(report, csv_path,
                                       gpuforge::benchmark::ExportFormat::csv);

    const std::string json = read_file(json_path);
    const std::string csv = read_file(csv_path);
    EXPECT_NE(json.find("\"schema_version\": 3"), std::string::npos);
    EXPECT_NE(json.find("\"cpu_model\": \"Test \\\"CPU\\\"\""), std::string::npos);
    EXPECT_NE(json.find("\"validation\": {\"status\":\"passed\""), std::string::npos);
    EXPECT_NE(json.find("\"speedup\":null"), std::string::npos);
    EXPECT_NE(csv.find("schema_version,timestamp_utc,gpuforge_version"), std::string::npos);
    EXPECT_NE(csv.find("\"Test \"\"CPU\"\"\""), std::string::npos);
    EXPECT_NE(csv.find(",\"passed\","), std::string::npos);
    const std::size_t header_end = csv.find('\n');
    ASSERT_NE(header_end, std::string::npos);
    const std::size_t row_end = csv.find('\n', header_end + 1);
    ASSERT_NE(row_end, std::string::npos);
    EXPECT_EQ(csv_field_count(csv.substr(0, header_end)),
              csv_field_count(csv.substr(header_end + 1,
                                         row_end - header_end - 1)));

    std::filesystem::remove(json_path);
    std::filesystem::remove(csv_path);
}

} // namespace
