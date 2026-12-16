#include "gpuforge/core/workload.hpp"
#include <algorithm>
#include <cmath>
#include <future>
#include <stdexcept>
namespace gpuforge {
std::size_t Shape::count() const {
    if (kind <= Workload::matmul || kind > Workload::sobel || !rows || !cols ||
        (vector() && rows != 1))
        throw std::invalid_argument("Invalid workload dimensions");
    if (rows > std::vector<float>().max_size() / channels() / cols)
        throw std::length_error("Workload dimensions exceed addressable storage");
    return rows * cols;
}
void Shape::check(const std::vector<float>& a, const std::vector<float>& b) const {
    if (a.size() != count() * channels() || b.size() != (binary() ? count() : 0))
        throw std::invalid_argument("Input size does not match workload dimensions");
}
cpu::Matrix Shape::output() const {
    if (reduction())
        return cpu::Matrix(1, 1);
    return kind == Workload::transpose ? cpu::Matrix(cols, rows) : cpu::Matrix(rows, cols);
}
namespace cpu {
namespace {
float filter(Shape shape, const float* a, std::size_t i) {
    const auto x = i % shape.cols, y = i / shape.cols;
    const auto l = x ? x - 1 : x, r = std::min(x + 1, shape.cols - 1);
    const auto top = a + (y ? y - 1 : y) * shape.cols;
    const auto mid = a + y * shape.cols;
    const auto bot = a + std::min(y + 1, shape.rows - 1) * shape.cols;
    if (shape.kind == Workload::blur)
        return (top[l] + top[x] + top[r] + mid[l] + mid[x] + mid[r] + bot[l] + bot[x] + bot[r]) /
               9.f;
    const float gx = top[r] - top[l] + 2 * (mid[r] - mid[l]) + bot[r] - bot[l];
    const float gy = bot[l] - top[l] + 2 * (bot[x] - top[x]) + bot[r] - top[r];
    return std::sqrt(gx * gx + gy * gy);
}
} // namespace
Matrix execute(Shape shape, const std::vector<float>& a, const std::vector<float>& b,
               std::size_t threads) {
    shape.check(a, b);
    if (!threads)
        throw std::invalid_argument("Thread count must be positive");
    const auto n = shape.count();
    threads = std::min(threads, n);
    auto result = shape.output();
    auto* out = result.data();
    auto range = [&](std::size_t worker) {
        const auto begin = worker * (n / threads) + std::min(worker, n % threads);
        const auto end = begin + n / threads + (worker < n % threads);
        double part = 0;
        for (auto i = begin; i < end; ++i) {
            switch (shape.kind) {
            case Workload::add:
                out[i] = a[i] + b[i];
                break;
            case Workload::multiply:
                out[i] = a[i] * b[i];
                break;
            case Workload::sum:
                part += a[i];
                break;
            case Workload::dot:
                part += static_cast<double>(a[i]) * b[i];
                break;
            case Workload::transpose:
                out[i % shape.cols * shape.rows + i / shape.cols] = a[i];
                break;
            case Workload::grayscale:
                out[i] = .299f * a[3 * i] + .587f * a[3 * i + 1] + .114f * a[3 * i + 2];
                break;
            case Workload::blur:
            case Workload::sobel:
                out[i] = filter(shape, a.data(), i);
                break;
            case Workload::matmul:
                throw std::logic_error("Use the matrix multiplication API");
            }
        }
        return part;
    };
    std::vector<std::future<double>> partials;
    for (std::size_t worker = 1; worker < threads; ++worker)
        partials.push_back(std::async(std::launch::async, range, worker));
    double sum = range(0);
    for (auto& partial : partials)
        sum += partial.get();
    if (shape.reduction())
        out[0] = static_cast<float>(sum);
    return result;
}
} // namespace cpu
} // namespace gpuforge
