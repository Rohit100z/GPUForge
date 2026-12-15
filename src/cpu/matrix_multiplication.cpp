#include "gpuforge/cpu/matrix_multiplication.hpp"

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

} // namespace gpuforge::cpu
