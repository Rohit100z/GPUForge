#include "gpuforge/cpu/matrix_multiplication.hpp"

#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <limits>
#include <random>
#include <stdexcept>

namespace {

using gpuforge::cpu::Matrix;
using gpuforge::cpu::multiply_ikj;
using gpuforge::cpu::multiply_naive;
using gpuforge::cpu::multiply_openmp;
using gpuforge::cpu::multiply_simd;
using gpuforge::cpu::openmp_available;
using gpuforge::cpu::multiply_parallel;
using gpuforge::cpu::multiply_tiled;
using gpuforge::cpu::simd_available;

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

void expect_approximately_equal(const Matrix& actual, const Matrix& reference,
                                const char* algorithm) {
    ASSERT_EQ(actual.rows(), reference.rows());
    ASSERT_EQ(actual.cols(), reference.cols());
    for (std::size_t index = 0; index < actual.size(); ++index) {
        const float difference = std::fabs(actual.data()[index] - reference.data()[index]);
        const float tolerance =
            1.0e-4F + 1.0e-4F * std::fabs(reference.data()[index]);
        EXPECT_LE(difference, tolerance)
            << algorithm << " differs at linear index " << index;
    }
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

TEST(MatrixMultiplicationTest, HandlesNonDivisibleTileDimensions) {
    Matrix lhs(3, 5);
    Matrix rhs(5, 2);

    for (std::size_t row = 0; row < lhs.rows(); ++row) {
        for (std::size_t col = 0; col < lhs.cols(); ++col) {
            lhs(row, col) = static_cast<float>(row + col + 1);
        }
    }
    for (std::size_t row = 0; row < rhs.rows(); ++row) {
        for (std::size_t col = 0; col < rhs.cols(); ++col) {
            rhs(row, col) = static_cast<float>(static_cast<int>(row * 2 + col) - 3);
        }
    }

    const Matrix reference = multiply_naive(lhs, rhs);
    for (const std::size_t tile_size : {2U, 4U, 8U}) {
        const Matrix tiled = multiply_tiled(lhs, rhs, tile_size);

        ASSERT_EQ(tiled.rows(), reference.rows());
        ASSERT_EQ(tiled.cols(), reference.cols());
        for (std::size_t index = 0; index < tiled.size(); ++index) {
            EXPECT_FLOAT_EQ(tiled.data()[index], reference.data()[index]);
        }
    }
}

TEST(MatrixMultiplicationTest, RejectsZeroTileSize) {
    const Matrix lhs(2, 2);
    const Matrix rhs(2, 2);

    EXPECT_THROW(multiply_tiled(lhs, rhs, 0), std::invalid_argument);
}

TEST(MatrixMultiplicationTest, ParallelMultiplicationDistributesUnevenRows) {
    Matrix lhs(7, 5);
    Matrix rhs(5, 3);

    for (std::size_t row = 0; row < lhs.rows(); ++row) {
        for (std::size_t col = 0; col < lhs.cols(); ++col) {
            lhs(row, col) = static_cast<float>(static_cast<int>(row * 3 + col) - 7);
        }
    }
    for (std::size_t row = 0; row < rhs.rows(); ++row) {
        for (std::size_t col = 0; col < rhs.cols(); ++col) {
            rhs(row, col) = static_cast<float>(static_cast<int>(row + col * 2) - 2);
        }
    }

    const Matrix reference = multiply_naive(lhs, rhs);
    const Matrix parallel = multiply_parallel(lhs, rhs, 3);

    ASSERT_EQ(parallel.rows(), reference.rows());
    ASSERT_EQ(parallel.cols(), reference.cols());
    for (std::size_t index = 0; index < parallel.size(); ++index) {
        EXPECT_FLOAT_EQ(parallel.data()[index], reference.data()[index]);
    }
}

TEST(MatrixMultiplicationTest, CapsParallelWorkersAtOutputRows) {
    const Matrix lhs = known_lhs();
    const Matrix rhs = known_rhs();

    expect_known_product(multiply_parallel(lhs, rhs, 20));
}

TEST(MatrixMultiplicationTest, OpenMpVariantMatchesKnownProduct) {
    const Matrix lhs = known_lhs();
    const Matrix rhs = known_rhs();

    expect_known_product(multiply_openmp(lhs, rhs));
    expect_known_product(multiply_openmp(lhs, rhs, 2));
}

TEST(MatrixMultiplicationTest, RejectsOpenMpThreadCountOutsideIntegerRange) {
    const Matrix lhs(1, 1);
    const Matrix rhs(1, 1);

    EXPECT_THROW(multiply_openmp(lhs, rhs,
                                 static_cast<std::size_t>(
                                     std::numeric_limits<int>::max()) + 1U),
                 std::invalid_argument);
}

TEST(MatrixMultiplicationTest, ReportsOpenMpCapabilityAccurately) {
#if defined(GPUFORGE_HAS_OPENMP)
    EXPECT_TRUE(openmp_available());
#else
    EXPECT_FALSE(openmp_available());
#endif
}

TEST(MatrixMultiplicationTest, SimdVariantMatchesKnownProductAndScalarTail) {
    Matrix lhs(2, 3);
    Matrix rhs(3, 5);
    for (std::size_t row = 0; row < lhs.rows(); ++row) {
        for (std::size_t col = 0; col < lhs.cols(); ++col) {
            lhs(row, col) = static_cast<float>(static_cast<int>(row * 2 + col) - 1);
        }
    }
    for (std::size_t row = 0; row < rhs.rows(); ++row) {
        for (std::size_t col = 0; col < rhs.cols(); ++col) {
            rhs(row, col) = static_cast<float>(static_cast<int>(row + col) - 2);
        }
    }

    const Matrix reference = multiply_naive(lhs, rhs);
    const Matrix simd = multiply_simd(lhs, rhs);

    ASSERT_EQ(simd.rows(), reference.rows());
    ASSERT_EQ(simd.cols(), reference.cols());
    for (std::size_t index = 0; index < simd.size(); ++index) {
        EXPECT_FLOAT_EQ(simd.data()[index], reference.data()[index]);
    }
}

TEST(MatrixMultiplicationTest, ReportsSimdCapabilityAccurately) {
#if defined(GPUFORGE_HAS_SIMD)
    EXPECT_TRUE(simd_available());
#else
    EXPECT_FALSE(simd_available());
#endif
}

TEST(MatrixMultiplicationTest, DeterministicRandomInputsMatchNaiveReference) {
    constexpr std::array<std::array<std::size_t, 3>, 6> dimensions{{
        {{5, 7, 3}},
        {{4, 4, 4}},
        {{7, 3, 5}},
        {{0, 3, 2}},
        {{3, 0, 4}},
        {{3, 4, 0}},
    }};
    std::mt19937 generator(0x475055U);
    std::uniform_real_distribution<float> values(-2.0F, 2.0F);

    for (const auto& shape : dimensions) {
        const std::size_t rows = shape[0];
        const std::size_t inner_size = shape[1];
        const std::size_t cols = shape[2];
        Matrix lhs(rows, inner_size);
        Matrix rhs(inner_size, cols);
        for (std::size_t index = 0; index < lhs.size(); ++index) {
            lhs.data()[index] = values(generator);
        }
        for (std::size_t index = 0; index < rhs.size(); ++index) {
            rhs.data()[index] = values(generator);
        }

        const Matrix reference = multiply_naive(lhs, rhs);
        expect_approximately_equal(multiply_ikj(lhs, rhs), reference, "i-k-j");
        expect_approximately_equal(multiply_tiled(lhs, rhs, 3), reference, "tiled");
        expect_approximately_equal(multiply_parallel(lhs, rhs, 4), reference, "std::thread");
        expect_approximately_equal(multiply_openmp(lhs, rhs), reference, "OpenMP");
        expect_approximately_equal(multiply_simd(lhs, rhs), reference, "SSE2");
    }
}

TEST(MatrixMultiplicationTest, RejectsZeroThreadCount) {
    const Matrix lhs(2, 2);
    const Matrix rhs(2, 2);

    EXPECT_THROW(multiply_parallel(lhs, rhs, 0), std::invalid_argument);
}

TEST(MatrixMultiplicationTest, RejectsIncompatibleDimensions) {
    const Matrix lhs(2, 3);
    const Matrix rhs(2, 4);

    EXPECT_THROW(multiply_naive(lhs, rhs), std::invalid_argument);
    EXPECT_THROW(multiply_ikj(lhs, rhs), std::invalid_argument);
    EXPECT_THROW(multiply_tiled(lhs, rhs, 2), std::invalid_argument);
    EXPECT_THROW(multiply_parallel(lhs, rhs, 2), std::invalid_argument);
    EXPECT_THROW(multiply_openmp(lhs, rhs), std::invalid_argument);
    EXPECT_THROW(multiply_simd(lhs, rhs), std::invalid_argument);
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
