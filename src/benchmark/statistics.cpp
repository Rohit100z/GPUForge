#include "gpuforge/benchmark/statistics.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>

namespace gpuforge::benchmark {

SummaryStatistics summarize(const std::vector<double>& samples) {
    if (samples.empty()) {
        throw std::invalid_argument("At least one timing sample is required");
    }
    for (double sample : samples) {
        if (!std::isfinite(sample) || sample < 0.0) {
            throw std::invalid_argument("Timing samples must be finite and non-negative");
        }
    }

    SummaryStatistics result;
    result.sample_count = samples.size();
    result.minimum = *std::min_element(samples.begin(), samples.end());
    result.maximum = *std::max_element(samples.begin(), samples.end());
    result.mean = std::accumulate(samples.begin(), samples.end(), 0.0) /
                  static_cast<double>(samples.size());

    std::vector<double> ordered = samples;
    std::sort(ordered.begin(), ordered.end());
    const std::size_t middle = ordered.size() / 2;
    result.median = ordered.size() % 2 == 0
                        ? (ordered[middle - 1] + ordered[middle]) / 2.0
                        : ordered[middle];

    double squared_deviation_sum = 0.0;
    for (double sample : samples) {
        const double difference = sample - result.mean;
        squared_deviation_sum += difference * difference;
    }
    result.standard_deviation =
        std::sqrt(squared_deviation_sum / static_cast<double>(samples.size()));
    return result;
}

double calculate_gflops(std::size_t rows, std::size_t inner, std::size_t cols,
                        double elapsed_milliseconds) {
    if (!std::isfinite(elapsed_milliseconds) || elapsed_milliseconds <= 0.0) {
        throw std::invalid_argument("Elapsed time must be finite and greater than zero");
    }

    const long double operations = 2.0L * static_cast<long double>(rows) *
                                  static_cast<long double>(inner) *
                                  static_cast<long double>(cols);
    const long double seconds =
        static_cast<long double>(elapsed_milliseconds) / 1000.0L;
    return static_cast<double>(operations / seconds / 1.0e9L);
}

double calculate_speedup(double baseline_milliseconds,
                         double candidate_milliseconds) {
    if (!std::isfinite(baseline_milliseconds) || baseline_milliseconds <= 0.0 ||
        !std::isfinite(candidate_milliseconds) || candidate_milliseconds <= 0.0) {
        throw std::invalid_argument("Speedup timings must be finite and greater than zero");
    }
    return baseline_milliseconds / candidate_milliseconds;
}

} // namespace gpuforge::benchmark
