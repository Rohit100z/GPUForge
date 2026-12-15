#pragma once

#include "gpuforge/cpu/matrix.hpp"

namespace gpuforge::cpu {

Matrix multiply_naive(const Matrix& lhs, const Matrix& rhs);
Matrix multiply_ikj(const Matrix& lhs, const Matrix& rhs);
Matrix multiply_tiled(const Matrix& lhs, const Matrix& rhs, std::size_t tile_size);

} // namespace gpuforge::cpu
