#pragma once

#include <cstddef>
#include <vector>

namespace gpuforge::benchmark {

class ComputationTimer {
  public:
    virtual ~ComputationTimer() = default;
    virtual void start() = 0;
    // Device-event timers should synchronize the measured work before returning.
    virtual double stop_milliseconds() = 0;
};

struct SummaryStatistics {
    std::size_t sample_count = 0;
    double minimum = 0.0;
    double maximum = 0.0;
    double mean = 0.0;
    double median = 0.0;
    double standard_deviation = 0.0;
};

SummaryStatistics summarize(const std::vector<double>& samples);
double calculate_gflops(std::size_t rows, std::size_t inner, std::size_t cols,
                        double elapsed_milliseconds);
double calculate_speedup(double baseline_milliseconds, double candidate_milliseconds);

} // namespace gpuforge::benchmark
