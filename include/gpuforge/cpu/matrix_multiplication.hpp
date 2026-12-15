#pragma once

#include "gpuforge/cpu/matrix.hpp"

namespace gpuforge::cpu {

Matrix multiply_naive(const Matrix& lhs, const Matrix& rhs);
Matrix multiply_ikj(const Matrix& lhs, const Matrix& rhs);
Matrix multiply_tiled(const Matrix& lhs, const Matrix& rhs, std::size_t tile_size);
Matrix multiply_parallel(const Matrix& lhs, const Matrix& rhs, std::size_t thread_count);
Matrix multiply_openmp(const Matrix& lhs, const Matrix& rhs,
                       std::size_t thread_count = 0);
Matrix multiply_simd(const Matrix& lhs, const Matrix& rhs);
bool openmp_available() noexcept;
bool simd_available() noexcept;

} // namespace gpuforge::cpu
