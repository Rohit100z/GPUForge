#include "gpuforge/cpu/matrix_multiplication.hpp"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <thread>
#include <vector>

#if defined(GPUFORGE_HAS_OPENMP)
#include <omp.h>
#endif

#if defined(GPUFORGE_HAS_SIMD)
#include <emmintrin.h>
#endif

namespace gpuforge::cpu {
namespace {

void validate_compatible_dimensions(const Matrix& lhs, const Matrix& rhs) {
    if (lhs.cols() != rhs.rows()) {
        throw std::invalid_argument("Matrix dimensions are incompatible for multiplication");
    }
}

void multiply_ikj_rows(const float* lhs_data, const float* rhs_data, float* result_data,
                      std::size_t inner_size, std::size_t result_cols,
                      std::size_t row_begin, std::size_t row_end) {
    for (std::size_t row = row_begin; row < row_end; ++row) {
        const std::size_t result_row_offset = row * result_cols;
        for (std::size_t inner = 0; inner < inner_size; ++inner) {
            const float lhs_value = lhs_data[row * inner_size + inner];
            const std::size_t rhs_row_offset = inner * result_cols;
            for (std::size_t col = 0; col < result_cols; ++col) {
                result_data[result_row_offset + col] +=
                    lhs_value * rhs_data[rhs_row_offset + col];
            }
        }
    }
}

class ThreadJoiner {
public:
    explicit ThreadJoiner(std::vector<std::thread>& threads) : threads_(threads) {}

    ~ThreadJoiner() {
        join_all();
    }

    void join_all() {
        for (std::thread& thread : threads_) {
            if (thread.joinable()) {
                thread.join();
            }
        }
    }

    ThreadJoiner(const ThreadJoiner&) = delete;
    ThreadJoiner& operator=(const ThreadJoiner&) = delete;

private:
    std::vector<std::thread>& threads_;
};

} // namespace

Matrix multiply_naive(const Matrix& lhs, const Matrix& rhs) {
    validate_compatible_dimensions(lhs, rhs);

    Matrix result(lhs.rows(), rhs.cols());
    const std::size_t inner_size = lhs.cols();
    const std::size_t result_cols = rhs.cols();

    if (inner_size == 0 || result.empty()) {
        return result;
    }

    const float* lhs_data = lhs.data();
    const float* rhs_data = rhs.data();
    float* result_data = result.data();

    for (std::size_t row = 0; row < lhs.rows(); ++row) {
        for (std::size_t col = 0; col < result_cols; ++col) {
            float sum = 0.0F;
            for (std::size_t inner = 0; inner < inner_size; ++inner) {
                sum += lhs_data[row * inner_size + inner] *
                       rhs_data[inner * result_cols + col];
            }
            result_data[row * result_cols + col] = sum;
        }
    }

    return result;
}

Matrix multiply_ikj(const Matrix& lhs, const Matrix& rhs) {
    validate_compatible_dimensions(lhs, rhs);

    Matrix result(lhs.rows(), rhs.cols());
    const std::size_t inner_size = lhs.cols();
    const std::size_t result_cols = rhs.cols();

    if (inner_size == 0 || result.empty()) {
        return result;
    }

    const float* lhs_data = lhs.data();
    const float* rhs_data = rhs.data();
    float* result_data = result.data();

    multiply_ikj_rows(lhs_data, rhs_data, result_data, inner_size, result_cols, 0,
                      lhs.rows());

    return result;
}

Matrix multiply_parallel(const Matrix& lhs, const Matrix& rhs, std::size_t thread_count) {
    if (thread_count == 0) {
        throw std::invalid_argument("Matrix multiplication thread count must be greater than zero");
    }

    validate_compatible_dimensions(lhs, rhs);

    Matrix result(lhs.rows(), rhs.cols());
    const std::size_t inner_size = lhs.cols();
    const std::size_t result_cols = rhs.cols();

    if (inner_size == 0 || result.empty()) {
        return result;
    }

    const float* lhs_data = lhs.data();
    const float* rhs_data = rhs.data();
    float* result_data = result.data();
    const std::size_t worker_count = std::min(thread_count, lhs.rows());
    const std::size_t rows_per_worker = lhs.rows() / worker_count;
    const std::size_t extra_rows = lhs.rows() % worker_count;

    std::vector<std::thread> threads;
    threads.reserve(worker_count);
    ThreadJoiner joiner(threads);

    std::size_t row_begin = 0;
    for (std::size_t worker = 0; worker < worker_count; ++worker) {
        const std::size_t row_count = rows_per_worker + (worker < extra_rows ? 1 : 0);
        const std::size_t row_end = row_begin + row_count;
        threads.emplace_back([=] {
            multiply_ikj_rows(lhs_data, rhs_data, result_data, inner_size, result_cols,
                              row_begin, row_end);
        });
        row_begin = row_end;
    }

    joiner.join_all();
    return result;
}

Matrix multiply_openmp(const Matrix& lhs, const Matrix& rhs,
                       std::size_t thread_count) {
    if (thread_count > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        throw std::invalid_argument("OpenMP thread count exceeds the supported range");
    }

    validate_compatible_dimensions(lhs, rhs);

    Matrix result(lhs.rows(), rhs.cols());
    const std::size_t inner_size = lhs.cols();
    const std::size_t result_cols = rhs.cols();

    if (inner_size == 0 || result.empty()) {
        return result;
    }

    const float* lhs_data = lhs.data();
    const float* rhs_data = rhs.data();
    float* result_data = result.data();

#if defined(GPUFORGE_HAS_OPENMP)
    const int worker_count =
        thread_count == 0 ? omp_get_max_threads() : static_cast<int>(thread_count);
#pragma omp parallel for schedule(static) num_threads(worker_count)
    for (std::int64_t row = 0; row < static_cast<std::int64_t>(lhs.rows()); ++row) {
        const std::size_t row_index = static_cast<std::size_t>(row);
        multiply_ikj_rows(lhs_data, rhs_data, result_data, inner_size, result_cols,
                          row_index, row_index + 1);
    }
#else
    (void)thread_count;
    multiply_ikj_rows(lhs_data, rhs_data, result_data, inner_size, result_cols, 0,
                      lhs.rows());
#endif

    return result;
}

bool openmp_available() noexcept {
#if defined(GPUFORGE_HAS_OPENMP)
    return true;
#else
    return false;
#endif
}

Matrix multiply_simd(const Matrix& lhs, const Matrix& rhs) {
    validate_compatible_dimensions(lhs, rhs);

    Matrix result(lhs.rows(), rhs.cols());
    const std::size_t inner_size = lhs.cols();
    const std::size_t result_cols = rhs.cols();

    if (inner_size == 0 || result.empty()) {
        return result;
    }

    const float* lhs_data = lhs.data();
    const float* rhs_data = rhs.data();
    float* result_data = result.data();

#if defined(GPUFORGE_HAS_SIMD)
    const std::size_t vector_cols = result_cols - (result_cols % 4);
    for (std::size_t row = 0; row < lhs.rows(); ++row) {
        const std::size_t result_row_offset = row * result_cols;
        for (std::size_t inner = 0; inner < inner_size; ++inner) {
            const __m128 lhs_values = _mm_set1_ps(lhs_data[row * inner_size + inner]);
            const std::size_t rhs_row_offset = inner * result_cols;
            std::size_t col = 0;
            for (; col < vector_cols; col += 4) {
                const __m128 rhs_values = _mm_loadu_ps(rhs_data + rhs_row_offset + col);
                const __m128 result_values =
                    _mm_loadu_ps(result_data + result_row_offset + col);
                const __m128 products = _mm_mul_ps(lhs_values, rhs_values);
                _mm_storeu_ps(result_data + result_row_offset + col,
                              _mm_add_ps(result_values, products));
            }
            for (; col < result_cols; ++col) {
                result_data[result_row_offset + col] +=
                    lhs_data[row * inner_size + inner] * rhs_data[rhs_row_offset + col];
            }
        }
    }
#else
    multiply_ikj_rows(lhs_data, rhs_data, result_data, inner_size, result_cols, 0,
                      lhs.rows());
#endif

    return result;
}

bool simd_available() noexcept {
#if defined(GPUFORGE_HAS_SIMD)
    return true;
#else
    return false;
#endif
}

Matrix multiply_tiled(const Matrix& lhs, const Matrix& rhs, std::size_t tile_size) {
    if (tile_size == 0) {
        throw std::invalid_argument("Matrix multiplication tile size must be greater than zero");
    }

    validate_compatible_dimensions(lhs, rhs);

    Matrix result(lhs.rows(), rhs.cols());
    const std::size_t inner_size = lhs.cols();
    const std::size_t result_cols = rhs.cols();

    if (inner_size == 0 || result.empty()) {
        return result;
    }

    const float* lhs_data = lhs.data();
    const float* rhs_data = rhs.data();
    float* result_data = result.data();

    for (std::size_t row_begin = 0; row_begin < lhs.rows();) {
        const std::size_t row_end =
            row_begin + std::min(tile_size, lhs.rows() - row_begin);
        for (std::size_t inner_begin = 0; inner_begin < inner_size;) {
            const std::size_t inner_end =
                inner_begin + std::min(tile_size, inner_size - inner_begin);
            for (std::size_t col_begin = 0; col_begin < result_cols;) {
                const std::size_t col_end =
                    col_begin + std::min(tile_size, result_cols - col_begin);

                for (std::size_t row = row_begin; row < row_end; ++row) {
                    const std::size_t result_row_offset = row * result_cols;
                    for (std::size_t inner = inner_begin; inner < inner_end; ++inner) {
                        const float lhs_value = lhs_data[row * inner_size + inner];
                        const std::size_t rhs_row_offset = inner * result_cols;
                        for (std::size_t col = col_begin; col < col_end; ++col) {
                            result_data[result_row_offset + col] +=
                                lhs_value * rhs_data[rhs_row_offset + col];
                        }
                    }
                }

                col_begin = col_end;
            }

            inner_begin = inner_end;
        }

        row_begin = row_end;
    }

    return result;
}

} // namespace gpuforge::cpu
