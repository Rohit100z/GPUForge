#include "gpuforge/cpu/matrix.hpp"
#include "gpuforge/cpu/matrix_multiplication.hpp"
#include "gpuforge/gpu/opencl_backend.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <random>
#include <stdexcept>
#include <vector>

namespace {

TEST(OpenCLBackendTest, EnumeratesActualGpuOrReportsUnavailable) {
    const std::vector<gpuforge::gpu::OpenCLDeviceInfo> devices =
        gpuforge::gpu::enumerate_opencl_devices();
    if (devices.empty()) {
        GTEST_SKIP() << "No OpenCL GPU is available in this test environment";
    }

    EXPECT_FALSE(devices.front().device_name.empty());
    EXPECT_FALSE(devices.front().device_vendor.empty());
    EXPECT_FALSE(devices.front().device_version.empty());
    EXPECT_NE(devices.front().global_memory_bytes, 0U);
    EXPECT_NE(devices.front().max_work_group_size, 0U);
    ASSERT_GE(devices.front().max_work_item_sizes.size(), 2U);
}

TEST(OpenCLBackendTest, ExecutesVectorAdditionOnGpu) {
    if (!gpuforge::gpu::opencl_available()) {
        GTEST_SKIP() << "OpenCL GPU execution is unavailable";
    }

    gpuforge::gpu::OpenCLBackend backend;
    const std::vector<float> lhs{1.0F, 2.0F, 3.0F, 4.0F, 5.0F};
    const std::vector<float> rhs{5.0F, 4.0F, 3.0F, 2.0F, 1.0F};
    const gpuforge::gpu::OpenCLVectorAddResult result =
        backend.vector_add(lhs, rhs);

    ASSERT_EQ(result.values.size(), lhs.size());
    for (std::size_t index = 0; index < result.values.size(); ++index) {
        EXPECT_FLOAT_EQ(result.values[index], 6.0F);
    }
}

TEST(OpenCLBackendTest, ExecutesRectangularMatmulAndMatchesCpuReference) {
    if (!gpuforge::gpu::opencl_available()) {
        GTEST_SKIP() << "OpenCL GPU execution is unavailable";
    }

    gpuforge::cpu::Matrix lhs(7, 5);
    gpuforge::cpu::Matrix rhs(5, 3);
    std::mt19937 generator(5489U);
    std::uniform_real_distribution<float> distribution(-1.0F, 1.0F);
    for (std::size_t index = 0; index < lhs.size(); ++index) {
        lhs.data()[index] = distribution(generator);
    }
    for (std::size_t index = 0; index < rhs.size(); ++index) {
        rhs.data()[index] = distribution(generator);
    }

    gpuforge::gpu::OpenCLBackend backend;
    const auto gpu_result = backend.multiply_naive(lhs, rhs);
    const gpuforge::cpu::Matrix reference =
        gpuforge::cpu::multiply_naive(lhs, rhs);

    EXPECT_GT(gpu_result.second.kernel_ms, 0.0);
    ASSERT_EQ(gpu_result.first.rows(), reference.rows());
    ASSERT_EQ(gpu_result.first.cols(), reference.cols());
    for (std::size_t index = 0; index < reference.size(); ++index) {
        const float difference =
            std::fabs(gpu_result.first.data()[index] - reference.data()[index]);
        EXPECT_LE(difference, 1.0e-4F +
                                  1.0e-4F * std::fabs(reference.data()[index]));
    }
}

TEST(OpenCLBackendTest, ExecutesTiledMatmulAndReusesFreshBuffers) {
    if (!gpuforge::gpu::opencl_available()) {
        GTEST_SKIP() << "OpenCL GPU execution is unavailable";
    }

    gpuforge::gpu::OpenCLBackend backend;
    const auto limits = backend.tiled_kernel_limits(8);
    EXPECT_GE(limits.max_work_group_size, 64U);
    EXPECT_EQ(limits.required_local_memory_bytes, 2U * 8U * 8U * sizeof(float));
    const auto device = backend.device_info();
    ASSERT_GE(device.max_work_item_sizes.size(), 2U);
    EXPECT_THROW(
        backend.tiled_kernel_limits(device.max_work_item_sizes[0] + 1U),
        std::invalid_argument);

    gpuforge::cpu::Matrix lhs(7, 5);
    gpuforge::cpu::Matrix rhs(5, 3);
    std::mt19937 generator(5489U);
    std::uniform_real_distribution<float> distribution(-1.0F, 1.0F);
    for (std::size_t index = 0; index < lhs.size(); ++index) {
        lhs.data()[index] = distribution(generator);
    }
    for (std::size_t index = 0; index < rhs.size(); ++index) {
        rhs.data()[index] = distribution(generator);
    }

    const auto first = backend.multiply_tiled(lhs, rhs, 8);
    const auto reference = gpuforge::cpu::multiply_naive(lhs, rhs);
    ASSERT_EQ(first.first.rows(), reference.rows());
    ASSERT_EQ(first.first.cols(), reference.cols());
    EXPECT_EQ(first.second.local_work_rows, 8U);
    EXPECT_EQ(first.second.local_work_cols, 8U);
    EXPECT_EQ(first.second.global_work_rows, 8U);
    EXPECT_EQ(first.second.global_work_cols, 8U);
    EXPECT_GT(first.second.kernel_ms, 0.0);
    for (std::size_t index = 0; index < reference.size(); ++index) {
        EXPECT_NEAR(first.first.data()[index], reference.data()[index],
                    1.0e-4F + 1.0e-4F * std::fabs(reference.data()[index]));
    }
    const auto allocated_each_call = backend.multiply_tiled(lhs, rhs, 8, false);
    EXPECT_FALSE(allocated_each_call.second.buffers_reused);

    for (std::size_t index = 0; index < lhs.size(); ++index) {
        lhs.data()[index] = static_cast<float>(index + 2U);
    }
    for (std::size_t index = 0; index < rhs.size(); ++index) {
        rhs.data()[index] = static_cast<float>(index + 1U);
    }
    const auto refreshed = backend.multiply_tiled(lhs, rhs, 8);
    const auto refreshed_reference = gpuforge::cpu::multiply_naive(lhs, rhs);
    EXPECT_TRUE(refreshed.second.buffers_reused);
    for (std::size_t index = 0; index < refreshed_reference.size(); ++index) {
        EXPECT_NEAR(refreshed.first.data()[index], refreshed_reference.data()[index],
                    1.0e-4F + 1.0e-4F *
                                  std::fabs(refreshed_reference.data()[index]));
    }

    const auto grown_buffers = backend.multiply_tiled(
        gpuforge::cpu::Matrix(11, 9, 1.0F),
        gpuforge::cpu::Matrix(9, 6, 2.0F), 8);
    EXPECT_EQ(grown_buffers.first(0, 0), 18.0F);
    const auto changed_size = backend.multiply_tiled(
        gpuforge::cpu::Matrix(3, 2, 1.0F),
        gpuforge::cpu::Matrix(2, 4, 2.0F), 8);
    EXPECT_TRUE(changed_size.second.buffers_reused);
    EXPECT_EQ(changed_size.first(0, 0), 4.0F);
}

TEST(OpenCLBackendTest, HandlesInvalidAndZeroMatmulDimensions) {
    if (!gpuforge::gpu::opencl_available()) {
        GTEST_SKIP() << "OpenCL GPU execution is unavailable";
    }

    gpuforge::gpu::OpenCLBackend backend;
    EXPECT_THROW(backend.multiply_naive(
                     gpuforge::cpu::Matrix(2, 3),
                     gpuforge::cpu::Matrix(4, 2)),
                 std::invalid_argument);
    EXPECT_THROW(backend.multiply_tiled(
                     gpuforge::cpu::Matrix(2, 3),
                     gpuforge::cpu::Matrix(3, 2), 0),
                 std::invalid_argument);

    const auto zero_inner = backend.multiply_naive(
        gpuforge::cpu::Matrix(2, 0),
        gpuforge::cpu::Matrix(0, 3));
    EXPECT_EQ(zero_inner.first.rows(), 2U);
    EXPECT_EQ(zero_inner.first.cols(), 3U);
    EXPECT_EQ(zero_inner.first.size(), 6U);

    const auto zero_rows = backend.multiply_naive(
        gpuforge::cpu::Matrix(0, 3),
        gpuforge::cpu::Matrix(3, 2));
    EXPECT_TRUE(zero_rows.first.empty());
    const auto zero_inner_tiled = backend.multiply_tiled(
        gpuforge::cpu::Matrix(2, 0),
        gpuforge::cpu::Matrix(0, 3), 8);
    EXPECT_EQ(zero_inner_tiled.first.rows(), 2U);
    EXPECT_EQ(zero_inner_tiled.first.cols(), 3U);
    EXPECT_EQ(zero_inner_tiled.first(1, 2), 0.0F);
}

} // namespace
