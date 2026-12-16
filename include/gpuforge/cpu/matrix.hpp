#pragma once

#include <cstddef>
#include <vector>

namespace gpuforge::cpu {

// Row-major storage with checked element access; zero dimensions are allowed.
class Matrix {
  public:
    Matrix() = default;
    Matrix(std::size_t rows, std::size_t cols);
    Matrix(std::size_t rows, std::size_t cols, float initial_value);

    Matrix(const Matrix&) = default;
    Matrix& operator=(const Matrix& other);
    Matrix(Matrix&& other) noexcept;
    Matrix& operator=(Matrix&& other) noexcept;

    std::size_t rows() const noexcept;
    std::size_t cols() const noexcept;
    std::size_t size() const noexcept;
    bool empty() const noexcept;

    // Non-owning unchecked access; only [0, size()) is valid. Do not dereference
    // when empty or retain the pointer across assignment, move, or destruction.
    float* data() noexcept;
    const float* data() const noexcept;

    float& at(std::size_t row, std::size_t col);
    const float& at(std::size_t row, std::size_t col) const;

    float& operator()(std::size_t row, std::size_t col);
    const float& operator()(std::size_t row, std::size_t col) const;

  private:
    static std::size_t checked_element_count(std::size_t rows, std::size_t cols);
    std::size_t checked_index(std::size_t row, std::size_t col) const;

    std::size_t rows_ = 0;
    std::size_t cols_ = 0;
    std::vector<float> data_;
};

} // namespace gpuforge::cpu
