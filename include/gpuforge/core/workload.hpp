#pragma once

#include "gpuforge/cpu/matrix.hpp"
#include <array>
#include <string_view>
#include <vector>

namespace gpuforge {
enum class Workload { matmul, add, multiply, dot, sum, transpose, grayscale, blur, sobel };
inline constexpr std::array<std::string_view, 9> workload_names{
    "matmul",    "vector-add", "vector-multiply", "dot-product", "sum",
    "transpose", "grayscale",  "box-blur",        "sobel"};
inline std::string_view workload_name(Workload w) {
    return workload_names.at(static_cast<std::size_t>(w));
}

struct Shape {
    Workload kind;
    std::size_t rows, cols;
    bool vector() const {
        return kind >= Workload::add && kind <= Workload::sum;
    }
    bool binary() const {
        return kind == Workload::add || kind == Workload::multiply || kind == Workload::dot;
    }
    bool reduction() const {
        return kind == Workload::sum || kind == Workload::dot;
    }
    std::size_t channels() const {
        return kind == Workload::grayscale ? 3 : 1;
    }
    std::size_t count() const;
    void check(const std::vector<float>& a, const std::vector<float>& b) const;
    cpu::Matrix output() const;
};

namespace cpu {
Matrix execute(Shape shape, const std::vector<float>& a, const std::vector<float>& b = {},
               std::size_t threads = 1);
}
} // namespace gpuforge
