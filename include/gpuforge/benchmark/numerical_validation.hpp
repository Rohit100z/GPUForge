#pragma once

#include "gpuforge/cpu/matrix.hpp"

#include <cstddef>
#include <string>

namespace gpuforge::benchmark {

struct NumericalTolerances {
    double absolute = 1.0e-5;
    double relative = 1.0e-4;
};

struct ValidationResult {
    bool dimensions_match = false;
    bool contains_non_finite = false;
    bool passed = false;
    std::size_t elements_compared = 0;
    double maximum_absolute_error = 0.0;
    double mean_absolute_error = 0.0;
    double mean_squared_error = 0.0;
    double root_mean_squared_error = 0.0;
    double maximum_relative_error = 0.0;
    std::string message;
};

ValidationResult validate_matrices(const cpu::Matrix& reference,
                                   const cpu::Matrix& actual,
                                   const NumericalTolerances& tolerances = {});

} // namespace gpuforge::benchmark
