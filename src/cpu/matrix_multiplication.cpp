#include "gpuforge/cpu/matrix_multiplication.hpp"

#include <algorithm>
#include <stdexcept>

namespace gpuforge::cpu {
namespace {

void validate_compatible_dimensions(const Matrix& lhs, const Matrix& rhs) {
    if (lhs.cols() != rhs.rows()) {
        throw std::invalid_argument("Matrix dimensions are incompatible for multiplication");
    }
}

} // namespace

Matrix multiply_naive(const Matrix& lhs, const Matrix& rhs) {
    validate_compatible_dimensions(lhs, rhs);

    Matrix result(lhs.rows(), rhs.cols());
    const std::size_t inner_size = lhs.cols();
    const std::size_t result_cols = rhs.cols();

    if (inner_size == 0 || result.empty()) {
        return result;
    }

    const float* lhs_data = lhs.data();
    const float* rhs_data = rhs.data();
    float* result_data = result.data();

    for (std::size_t row = 0; row < lhs.rows(); ++row) {
        for (std::size_t col = 0; col < result_cols; ++col) {
            float sum = 0.0F;
            for (std::size_t inner = 0; inner < inner_size; ++inner) {
                sum += lhs_data[row * inner_size + inner] *
                       rhs_data[inner * result_cols + col];
            }
            result_data[row * result_cols + col] = sum;
        }
    }

    return result;
}

Matrix multiply_ikj(const Matrix& lhs, const Matrix& rhs) {
    validate_compatible_dimensions(lhs, rhs);

    Matrix result(lhs.rows(), rhs.cols());
    const std::size_t inner_size = lhs.cols();
    const std::size_t result_cols = rhs.cols();

    if (inner_size == 0 || result.empty()) {
        return result;
    }

    const float* lhs_data = lhs.data();
    const float* rhs_data = rhs.data();
    float* result_data = result.data();

    for (std::size_t row = 0; row < lhs.rows(); ++row) {
        const std::size_t result_row_offset = row * result_cols;
        for (std::size_t inner = 0; inner < inner_size; ++inner) {
            const float lhs_value = lhs_data[row * inner_size + inner];
            const std::size_t rhs_row_offset = inner * result_cols;
            for (std::size_t col = 0; col < result_cols; ++col) {
                result_data[result_row_offset + col] +=
                    lhs_value * rhs_data[rhs_row_offset + col];
            }
        }
    }

    return result;
}

Matrix multiply_tiled(const Matrix& lhs, const Matrix& rhs, std::size_t tile_size) {
    if (tile_size == 0) {
        throw std::invalid_argument("Matrix multiplication tile size must be greater than zero");
    }

    validate_compatible_dimensions(lhs, rhs);

    Matrix result(lhs.rows(), rhs.cols());
    const std::size_t inner_size = lhs.cols();
    const std::size_t result_cols = rhs.cols();

    if (inner_size == 0 || result.empty()) {
        return result;
    }

    const float* lhs_data = lhs.data();
    const float* rhs_data = rhs.data();
    float* result_data = result.data();

    for (std::size_t row_begin = 0; row_begin < lhs.rows();) {
        const std::size_t row_end =
            row_begin + std::min(tile_size, lhs.rows() - row_begin);
        for (std::size_t inner_begin = 0; inner_begin < inner_size;) {
            const std::size_t inner_end =
                inner_begin + std::min(tile_size, inner_size - inner_begin);
            for (std::size_t col_begin = 0; col_begin < result_cols;) {
                const std::size_t col_end =
                    col_begin + std::min(tile_size, result_cols - col_begin);

                for (std::size_t row = row_begin; row < row_end; ++row) {
                    const std::size_t result_row_offset = row * result_cols;
                    for (std::size_t inner = inner_begin; inner < inner_end; ++inner) {
                        const float lhs_value = lhs_data[row * inner_size + inner];
                        const std::size_t rhs_row_offset = inner * result_cols;
                        for (std::size_t col = col_begin; col < col_end; ++col) {
                            result_data[result_row_offset + col] +=
                                lhs_value * rhs_data[rhs_row_offset + col];
                        }
                    }
                }

                col_begin = col_end;
            }

            inner_begin = inner_end;
        }

        row_begin = row_end;
    }

    return result;
}

} // namespace gpuforge::cpu
