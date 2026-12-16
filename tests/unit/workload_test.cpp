#include "gpuforge/benchmark/benchmark.hpp"
#include "gpuforge/benchmark/numerical_validation.hpp"
#include "gpuforge/core/workload.hpp"
#include "gpuforge/gpu/opencl_backend.hpp"
#include <gtest/gtest.h>
#include <stdexcept>
namespace {
using namespace gpuforge;
void expect_values(const cpu::Matrix& result, const std::vector<float>& expected) {
    ASSERT_EQ(result.size(), expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i)
        EXPECT_NEAR(result.data()[i], expected[i], 1e-5f);
}
TEST(WorkloadCpu, VectorsAndReductions) {
    const std::vector<float> a = {-1, 2, 0}, b = {3, 4, 5};
    for (auto threads : {1u, 2u, 5u}) {
        expect_values(cpu::execute({Workload::add, 1, 3}, a, b, threads), {2, 6, 5});
        expect_values(cpu::execute({Workload::multiply, 1, 3}, a, b, threads), {-3, 8, 0});
        expect_values(cpu::execute({Workload::dot, 1, 3}, a, b, threads), {5});
        expect_values(cpu::execute({Workload::sum, 1, 3}, a, {}, threads), {1});
    }
}
TEST(WorkloadCpu, ImagesAndTranspose) {
    auto m = cpu::execute({Workload::transpose, 2, 3}, {1, 2, 3, 4, 5, 6}, {}, 4);
    EXPECT_EQ(m.rows(), 3u);
    EXPECT_EQ(m.cols(), 2u);
    expect_values(m, {1, 4, 2, 5, 3, 6});
    expect_values(cpu::execute({Workload::grayscale, 1, 3}, {1, 0, 0, 0, 1, 0, 0, 0, 1}),
                  {.299f, .587f, .114f});
    expect_values(cpu::execute({Workload::blur, 1, 2}, {0, 1}), {1.f / 3, 2.f / 3});
    expect_values(cpu::execute({Workload::sobel, 1, 3}, {0, 1, 1}), {4, 4, 0});
    expect_values(cpu::execute({Workload::sobel, 3, 1}, {1, 0, 0}), {4, 4, 0});
    expect_values(cpu::execute({Workload::sobel, 1, 1}, {1}), {0});
}
TEST(WorkloadCpu, RejectsInvalidLayout) {
    EXPECT_THROW(cpu::execute({Workload::dot, 1, 2}, {1, 2}, {1}), std::invalid_argument);
    EXPECT_THROW(cpu::execute({Workload::grayscale, 1, 1}, {1}), std::invalid_argument);
    EXPECT_THROW(cpu::execute({Workload::blur, 0, 1}, {}), std::invalid_argument);
    EXPECT_THROW(cpu::execute({Workload::sum, 1, 1}, {1}, {}, 0), std::invalid_argument);
    EXPECT_THROW(cpu::execute({Workload::transpose, 2, static_cast<std::size_t>(-1)}, {}),
                 std::length_error);
}
} // namespace

TEST(WorkloadGpu, MatchesReferencesIncludingPaddedAndMultiPassReductions) {
    using namespace gpuforge;
    gpu::OpenCLBackend backend;
    if (!backend.available())
        GTEST_SKIP() << "No OpenCL GPU";
    for (auto kind : {Workload::add, Workload::multiply, Workload::dot, Workload::sum,
                      Workload::transpose, Workload::grayscale, Workload::blur, Workload::sobel}) {
        for (auto n : {1u, 17u, 257u, 65539u}) {
            Shape shape{kind, 1, n};
            if (!shape.vector() && n != 1)
                shape.rows = 3;
            std::vector<float> a(shape.count() * shape.channels()), b(shape.binary() ? n : 0);
            for (std::size_t i = 0; i < a.size(); ++i)
                a[i] = static_cast<float>(int(i % 13) - 6) / 8;
            for (std::size_t i = 0; i < b.size(); ++i)
                b[i] = static_cast<float>(i % 7) / 8;
            auto gpu = backend.execute(shape, a, b);
            auto check = benchmark::validate_matrices(cpu::execute(shape, a, b), gpu.first, {});
            ASSERT_TRUE(check.passed) << workload_name(kind) << " " << n << " " << check.message;
            EXPECT_GE(gpu.second.kernel_ms, 0);
        }
    }
}

TEST(WorkloadBenchmark, RatesUseWorkloadSpecificCounts) {
    using namespace gpuforge;
    benchmark::BenchmarkOptions o;
    o.rows = 1;
    o.cols = 4097;
    o.thread_count = 3;
    o.repetitions = 2;
    for (auto w : {Workload::add, Workload::multiply, Workload::sum, Workload::dot,
                   Workload::transpose, Workload::grayscale, Workload::blur, Workload::sobel}) {
        o.workload = w;
        auto report = benchmark::run_workload(o, false);
        ASSERT_EQ(report.results.size(), 2u);
        for (const auto& r : report.results) {
            EXPECT_TRUE(r.validation.passed);
            EXPECT_EQ(r.computation.sample_count, 2u);
            EXPECT_NEAR(r.computation.mean * r.million_items_per_second * 1000, 4097, 1e-6);
            EXPECT_EQ(r.has_flops, w != Workload::transpose && w != Workload::sobel);
            if (w == Workload::dot) {
                EXPECT_NEAR(r.computation.mean * r.gflops * 1e6, 8193, 1e-6);
                EXPECT_NEAR(r.computation.mean * r.effective_gb_per_second * 1e6, 8195 * 4, 1e-6);
            }
        }
    }
}
