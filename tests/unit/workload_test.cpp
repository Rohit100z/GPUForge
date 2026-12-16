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
