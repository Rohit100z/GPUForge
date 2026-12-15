#include "gpuforge/benchmark/numerical_validation.hpp"

#include <gtest/gtest.h>

#include <limits>
#include <stdexcept>

namespace {

TEST(NumericalValidationTest, ReportsZeroErrorForIdenticalMatrices) {
    const gpuforge::cpu::Matrix reference(2, 2, 1.25F);
    const auto result = gpuforge::benchmark::validate_matrices(reference, reference);

    EXPECT_TRUE(result.passed);
    EXPECT_TRUE(result.dimensions_match);
    EXPECT_FALSE(result.contains_non_finite);
    EXPECT_EQ(result.elements_compared, 4U);
    EXPECT_DOUBLE_EQ(result.maximum_absolute_error, 0.0);
    EXPECT_DOUBLE_EQ(result.mean_absolute_error, 0.0);
    EXPECT_DOUBLE_EQ(result.mean_squared_error, 0.0);
    EXPECT_DOUBLE_EQ(result.root_mean_squared_error, 0.0);
    EXPECT_DOUBLE_EQ(result.maximum_relative_error, 0.0);
}

TEST(NumericalValidationTest, ComputesAbsoluteAndRelativeErrorMetrics) {
    gpuforge::cpu::Matrix reference(1, 2);
    gpuforge::cpu::Matrix actual(1, 2);
    reference.data()[0] = 2.0F;
    reference.data()[1] = 4.0F;
    actual.data()[0] = 2.1F;
    actual.data()[1] = 3.9F;
    const auto result = gpuforge::benchmark::validate_matrices(
        reference, actual, {0.2, 0.0});

    EXPECT_TRUE(result.passed);
    EXPECT_NEAR(result.maximum_absolute_error, 0.1, 1.0e-6);
    EXPECT_NEAR(result.mean_absolute_error, 0.1, 1.0e-6);
    EXPECT_NEAR(result.mean_squared_error, 0.01, 1.0e-6);
    EXPECT_NEAR(result.root_mean_squared_error, 0.1, 1.0e-6);
    EXPECT_NEAR(result.maximum_relative_error, 0.05, 1.0e-6);
}

TEST(NumericalValidationTest, FailsWhenConfiguredToleranceIsExceeded) {
    const gpuforge::cpu::Matrix reference(1, 1, 1.0F);
    const gpuforge::cpu::Matrix actual(1, 1, 1.1F);
    const auto result = gpuforge::benchmark::validate_matrices(
        reference, actual, {1.0e-5, 1.0e-5});

    EXPECT_FALSE(result.passed);
    EXPECT_EQ(result.message, "Numerical tolerances exceeded");
}

TEST(NumericalValidationTest, ReportsDimensionMismatch) {
    const gpuforge::cpu::Matrix reference(1, 2);
    const gpuforge::cpu::Matrix actual(2, 1);
    const auto result = gpuforge::benchmark::validate_matrices(reference, actual);

    EXPECT_FALSE(result.passed);
    EXPECT_FALSE(result.dimensions_match);
    EXPECT_EQ(result.message, "Matrix dimensions do not match");
    EXPECT_EQ(result.elements_compared, 0U);
}

TEST(NumericalValidationTest, DetectsNanAndInfinity) {
    const gpuforge::cpu::Matrix reference(1, 2);
    gpuforge::cpu::Matrix actual(1, 2);
    actual.data()[0] = std::numeric_limits<float>::quiet_NaN();
    actual.data()[1] = std::numeric_limits<float>::infinity();
    const auto result = gpuforge::benchmark::validate_matrices(reference, actual);

    EXPECT_FALSE(result.passed);
    EXPECT_TRUE(result.contains_non_finite);
    EXPECT_EQ(result.message, "Matrix contains NaN or infinity");
}

TEST(NumericalValidationTest, RejectsInvalidTolerances) {
    const gpuforge::cpu::Matrix matrix(1, 1);
    EXPECT_THROW(gpuforge::benchmark::validate_matrices(matrix, matrix, {-1.0, 0.0}),
                 std::invalid_argument);
}

} // namespace
