#include "gpuforge/benchmark/numerical_validation.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace gpuforge::benchmark {

ValidationResult validate_matrices(const cpu::Matrix& reference,
                                   const cpu::Matrix& actual,
                                   const NumericalTolerances& tolerances) {
    if (!std::isfinite(tolerances.absolute) || tolerances.absolute < 0.0 ||
        !std::isfinite(tolerances.relative) || tolerances.relative < 0.0) {
        throw std::invalid_argument("Numerical tolerances must be finite and non-negative");
    }

    ValidationResult result;
    result.dimensions_match =
        reference.rows() == actual.rows() && reference.cols() == actual.cols();
    if (!result.dimensions_match) {
        result.message = "Matrix dimensions do not match";
        return result;
    }

    result.elements_compared = reference.size();
    if (reference.empty()) {
        result.passed = true;
        result.message = "Matrices are empty and have matching dimensions";
        return result;
    }

    double absolute_error_sum = 0.0;
    double squared_error_sum = 0.0;
    result.passed = true;
    for (std::size_t index = 0; index < reference.size(); ++index) {
        const double expected = static_cast<double>(reference.data()[index]);
        const double observed = static_cast<double>(actual.data()[index]);
        if (!std::isfinite(expected) || !std::isfinite(observed)) {
            result.contains_non_finite = true;
            result.passed = false;
            continue;
        }

        const double absolute_error = std::abs(observed - expected);
        const double relative_denominator =
            std::max(std::abs(expected), tolerances.absolute);
        const double relative_error =
            relative_denominator == 0.0
                ? (absolute_error == 0.0 ? 0.0
                                          : std::numeric_limits<double>::infinity())
                : absolute_error / relative_denominator;

        result.maximum_absolute_error =
            std::max(result.maximum_absolute_error, absolute_error);
        result.maximum_relative_error =
            std::max(result.maximum_relative_error, relative_error);
        absolute_error_sum += absolute_error;
        squared_error_sum += absolute_error * absolute_error;

        const double allowed_error =
            tolerances.absolute + tolerances.relative * std::abs(expected);
        if (absolute_error > allowed_error) {
            result.passed = false;
        }
    }

    if (result.contains_non_finite) {
        result.maximum_absolute_error = std::numeric_limits<double>::infinity();
        result.mean_absolute_error = std::numeric_limits<double>::infinity();
        result.mean_squared_error = std::numeric_limits<double>::infinity();
        result.root_mean_squared_error = std::numeric_limits<double>::infinity();
        result.maximum_relative_error = std::numeric_limits<double>::infinity();
        result.message = "Matrix contains NaN or infinity";
        return result;
    }

    const double element_count = static_cast<double>(result.elements_compared);
    result.mean_absolute_error = absolute_error_sum / element_count;
    result.mean_squared_error = squared_error_sum / element_count;
    result.root_mean_squared_error = std::sqrt(result.mean_squared_error);
    result.message = result.passed ? "Validation passed" : "Numerical tolerances exceeded";
    return result;
}

} // namespace gpuforge::benchmark
