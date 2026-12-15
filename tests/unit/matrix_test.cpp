#include "gpuforge/cpu/matrix.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace {

using gpuforge::cpu::Matrix;

TEST(MatrixTest, ConstructsSquareMatrix) {
    const Matrix matrix(3, 3);

    EXPECT_EQ(matrix.rows(), 3U);
    EXPECT_EQ(matrix.cols(), 3U);
    EXPECT_EQ(matrix.size(), 9U);
    EXPECT_FALSE(matrix.empty());
}

TEST(MatrixTest, ConstructsRectangularMatrix) {
    const Matrix matrix(2, 4, 1.5F);

    EXPECT_EQ(matrix.rows(), 2U);
    EXPECT_EQ(matrix.cols(), 4U);
    EXPECT_EQ(matrix.size(), 8U);
    EXPECT_FLOAT_EQ(matrix.at(1, 3), 1.5F);
}

TEST(MatrixTest, DefaultElementsAreZeroInitialized) {
    const Matrix matrix(2, 3);

    for (std::size_t index = 0; index < matrix.size(); ++index) {
        EXPECT_FLOAT_EQ(matrix.data()[index], 0.0F);
    }
}

TEST(MatrixTest, ReadsAndWritesElements) {
    Matrix matrix(2, 3);

    matrix.at(1, 2) = 4.25F;

    EXPECT_FLOAT_EQ(matrix.at(1, 2), 4.25F);
    EXPECT_FLOAT_EQ(matrix(1, 2), 4.25F);
}

TEST(MatrixTest, ConstElementAccessIsReadOnly) {
    static_assert(
        std::is_same<decltype(std::declval<const Matrix&>().at(0, 0)), const float&>::value,
        "const Matrix::at must return a const reference");

    Matrix matrix(1, 1, 2.0F);
    const Matrix& const_matrix = matrix;

    EXPECT_FLOAT_EQ(const_matrix.at(0, 0), 2.0F);
    EXPECT_FLOAT_EQ(const_matrix(0, 0), 2.0F);
}

TEST(MatrixTest, UsesRowMajorIndexing) {
    Matrix matrix(2, 3);
    float value = 1.0F;

    for (std::size_t row = 0; row < matrix.rows(); ++row) {
        for (std::size_t col = 0; col < matrix.cols(); ++col) {
            matrix(row, col) = value;
            value += 1.0F;
        }
    }

    for (std::size_t index = 0; index < matrix.size(); ++index) {
        EXPECT_FLOAT_EQ(matrix.data()[index], static_cast<float>(index + 1));
    }
}

TEST(MatrixTest, StoresElementsContiguously) {
    Matrix matrix(2, 3);
    matrix(0, 0) = 1.0F;
    matrix(0, 1) = 2.0F;
    matrix(0, 2) = 3.0F;
    matrix(1, 0) = 4.0F;

    EXPECT_EQ(&matrix(0, 0), matrix.data());
    EXPECT_EQ(&matrix(0, 1), matrix.data() + 1);
    EXPECT_EQ(&matrix(0, 2), matrix.data() + 2);
    EXPECT_EQ(&matrix(1, 0), matrix.data() + 3);
}

TEST(MatrixTest, ThrowsForInvalidIndices) {
    Matrix matrix(2, 3);

    EXPECT_THROW(matrix.at(2, 0), std::out_of_range);
    EXPECT_THROW(matrix.at(0, 3), std::out_of_range);
    EXPECT_THROW(matrix(0, 3), std::out_of_range);
}

TEST(MatrixTest, SupportsZeroDimensions) {
    const Matrix default_matrix;
    const Matrix zero_rows(0, 4);
    const Matrix zero_cols(3, 0);

    EXPECT_EQ(default_matrix.rows(), 0U);
    EXPECT_EQ(default_matrix.cols(), 0U);
    EXPECT_TRUE(default_matrix.empty());

    EXPECT_EQ(zero_rows.rows(), 0U);
    EXPECT_EQ(zero_rows.cols(), 4U);
    EXPECT_EQ(zero_rows.size(), 0U);
    EXPECT_TRUE(zero_rows.empty());

    EXPECT_EQ(zero_cols.rows(), 3U);
    EXPECT_EQ(zero_cols.cols(), 0U);
    EXPECT_EQ(zero_cols.size(), 0U);
    EXPECT_TRUE(zero_cols.empty());
    EXPECT_THROW(zero_cols.at(0, 0), std::out_of_range);
}

TEST(MatrixTest, RejectsDimensionMultiplicationOverflow) {
    const std::size_t maximum = std::numeric_limits<std::size_t>::max();

    EXPECT_THROW((Matrix(maximum, 2)), std::length_error);
}

TEST(MatrixTest, CopiesElementsIndependently) {
    Matrix original(2, 2, 1.0F);
    Matrix copied(original);
    Matrix assigned(1, 1);

    copied(0, 0) = 9.0F;
    assigned = original;
    assigned(1, 1) = 7.0F;

    EXPECT_FLOAT_EQ(original(0, 0), 1.0F);
    EXPECT_FLOAT_EQ(original(1, 1), 1.0F);
    EXPECT_FLOAT_EQ(copied(0, 0), 9.0F);
    EXPECT_FLOAT_EQ(assigned(1, 1), 7.0F);
}

TEST(MatrixTest, MovesPreserveDestinationAndResetSource) {
    Matrix source(2, 2, 3.0F);
    Matrix moved(std::move(source));

    EXPECT_EQ(moved.rows(), 2U);
    EXPECT_EQ(moved.cols(), 2U);
    EXPECT_EQ(moved.size(), 4U);
    EXPECT_FLOAT_EQ(moved(1, 1), 3.0F);
    EXPECT_EQ(source.rows(), 0U);
    EXPECT_EQ(source.cols(), 0U);
    EXPECT_TRUE(source.empty());

    Matrix assignment_source(1, 3, 5.0F);
    Matrix destination(2, 1, 8.0F);
    destination = std::move(assignment_source);

    EXPECT_EQ(destination.rows(), 1U);
    EXPECT_EQ(destination.cols(), 3U);
    EXPECT_EQ(destination.size(), 3U);
    EXPECT_FLOAT_EQ(destination(0, 2), 5.0F);
    EXPECT_EQ(assignment_source.rows(), 0U);
    EXPECT_EQ(assignment_source.cols(), 0U);
    EXPECT_TRUE(assignment_source.empty());
}

} // namespace
