#include "gpuforge/cpu/matrix.hpp"

#include <limits>
#include <stdexcept>
#include <utility>

namespace gpuforge::cpu {

Matrix::Matrix(std::size_t rows, std::size_t cols)
    : Matrix(rows, cols, 0.0F) {}

Matrix::Matrix(std::size_t rows, std::size_t cols, float initial_value)
    : rows_(rows),
      cols_(cols),
      data_(checked_element_count(rows, cols), initial_value) {}

Matrix& Matrix::operator=(const Matrix& other) {
    if (this != &other) {
        Matrix copy(other);
        *this = std::move(copy);
    }

    return *this;
}

Matrix::Matrix(Matrix&& other) noexcept
    : rows_(other.rows_),
      cols_(other.cols_),
      data_(std::move(other.data_)) {
    other.rows_ = 0;
    other.cols_ = 0;
    other.data_.clear();
}

Matrix& Matrix::operator=(Matrix&& other) noexcept {
    if (this != &other) {
        data_ = std::move(other.data_);
        rows_ = other.rows_;
        cols_ = other.cols_;

        other.rows_ = 0;
        other.cols_ = 0;
        other.data_.clear();
    }

    return *this;
}

std::size_t Matrix::rows() const noexcept {
    return rows_;
}

std::size_t Matrix::cols() const noexcept {
    return cols_;
}

std::size_t Matrix::size() const noexcept {
    return data_.size();
}

bool Matrix::empty() const noexcept {
    return data_.empty();
}

float* Matrix::data() noexcept {
    return data_.data();
}

const float* Matrix::data() const noexcept {
    return data_.data();
}

float& Matrix::at(std::size_t row, std::size_t col) {
    return data_.at(checked_index(row, col));
}

const float& Matrix::at(std::size_t row, std::size_t col) const {
    return data_.at(checked_index(row, col));
}

float& Matrix::operator()(std::size_t row, std::size_t col) {
    return at(row, col);
}

const float& Matrix::operator()(std::size_t row, std::size_t col) const {
    return at(row, col);
}

std::size_t Matrix::checked_element_count(std::size_t rows, std::size_t cols) {
    if (rows != 0 && cols > std::numeric_limits<std::size_t>::max() / rows) {
        throw std::length_error("Matrix dimensions overflow element count");
    }

    const std::size_t element_count = rows * cols;
    if (element_count > std::vector<float>().max_size()) {
        throw std::length_error("Matrix dimensions exceed maximum storage size");
    }

    return element_count;
}

std::size_t Matrix::checked_index(std::size_t row, std::size_t col) const {
    if (row >= rows_ || col >= cols_) {
        throw std::out_of_range("Matrix index out of range");
    }

    return row * cols_ + col;
}

} // namespace gpuforge::cpu
