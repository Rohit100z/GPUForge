#pragma once

#include "gpuforge/cpu/matrix.hpp"

namespace gpuforge::cpu {

Matrix multiply_naive(const Matrix& lhs, const Matrix& rhs);
Matrix multiply_ikj(const Matrix& lhs, const Matrix& rhs);

} // namespace gpuforge::cpu
