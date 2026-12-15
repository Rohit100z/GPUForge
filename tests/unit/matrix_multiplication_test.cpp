#include "gpuforge/cpu/matrix_multiplication.hpp"

#include <gtest/gtest.h>

#include <stdexcept>

namespace {

using gpuforge::cpu::Matrix;
using gpuforge::cpu::multiply_ikj;
using gpuforge::cpu::multiply_naive;

Matrix known_lhs() {
    Matrix lhs(2, 3);
    lhs(0, 0) = 1.0F;
    lhs(0, 1) = 2.0F;
    lhs(0, 2) = 3.0F;
    lhs(1, 0) = -1.0F;
    lhs(1, 1) = 0.0F;
    lhs(1, 2) = 2.0F;
    return lhs;
}

Matrix known_rhs() {
    Matrix rhs(3, 2);
    rhs(0, 0) = 3.0F;
    rhs(0, 1) = 1.0F;
    rhs(1, 0) = 2.0F;
    rhs(1, 1) = 1.0F;
    rhs(2, 0) = 1.0F;
    return rhs;
}

void expect_known_product(const Matrix& result) {
    ASSERT_EQ(result.rows(), 2U);
    ASSERT_EQ(result.cols(), 2U);
    EXPECT_FLOAT_EQ(result(0, 0), 10.0F);
    EXPECT_FLOAT_EQ(result(0, 1), 3.0F);
    EXPECT_FLOAT_EQ(result(1, 0), -1.0F);
    EXPECT_FLOAT_EQ(result(1, 1), -1.0F);
}

TEST(MatrixMultiplicationTest, ComputesKnownRectangularProduct) {
    const Matrix lhs = known_lhs();
    const Matrix rhs = known_rhs();

    expect_known_product(multiply_naive(lhs, rhs));
}

TEST(MatrixMultiplicationTest, ComputesKnownRectangularProductWithIkjOrder) {
    const Matrix lhs = known_lhs();
    const Matrix rhs = known_rhs();

    expect_known_product(multiply_ikj(lhs, rhs));
}

TEST(MatrixMultiplicationTest, RejectsIncompatibleDimensions) {
    const Matrix lhs(2, 3);
    const Matrix rhs(2, 4);

    EXPECT_THROW(multiply_naive(lhs, rhs), std::invalid_argument);
}

TEST(MatrixMultiplicationTest, HandlesZeroInnerDimension) {
    const Matrix lhs(3, 0);
    const Matrix rhs(0, 2);

    const Matrix result = multiply_naive(lhs, rhs);

    ASSERT_EQ(result.rows(), 3U);
    ASSERT_EQ(result.cols(), 2U);
    for (std::size_t index = 0; index < result.size(); ++index) {
        EXPECT_FLOAT_EQ(result.data()[index], 0.0F);
    }
}

TEST(MatrixMultiplicationTest, HandlesZeroOutputDimensions) {
    const Matrix lhs(0, 3);
    const Matrix rhs(3, 2);

    const Matrix result = multiply_naive(lhs, rhs);

    EXPECT_EQ(result.rows(), 0U);
    EXPECT_EQ(result.cols(), 2U);
    EXPECT_TRUE(result.empty());
}

} // namespace
