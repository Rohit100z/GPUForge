# GPUForge Architecture

## Execution flow

CLI or future UI
-> Workload Manager
-> Execution Manager
-> CPU or GPU Backend
-> Benchmarking Engine
-> Numerical Validation
-> Results Exporter
-> Visualization Dashboard

## Core design principles

- CPU and GPU implementations remain separate.
- Interfaces allow new workloads and backends with minimal rewrites.
- OpenCL is an optional dependency.
- Numerical validation is independent of benchmark timing.
- Benchmark exports use a stable schema for the dashboard.
- Unnecessary inheritance and premature abstraction are avoided.

## Current implementation

The `gpuforge-core` library contains the CLI foundation and
`gpuforge::cpu::Matrix`, a C++17 row-major matrix backed by one contiguous
`std::vector<float>`. The matrix currently provides storage and checked element
access, plus naive `i-j-k`, cache-aware `i-k-j`, tiled, standard-thread,
optional OpenMP, and compiler-detected SSE2 SIMD matrix multiplication
variants. Tiling accepts arbitrary positive sizes, including partial edge
tiles. The multithreaded implementations partition output rows so workers
write disjoint memory. OpenMP and SSE2 are detected by CMake and can be
disabled with `GPUFORGE_ENABLE_OPENMP=OFF` or `GPUFORGE_ENABLE_SIMD=OFF`;
their APIs fall back to the scalar `i-k-j` implementation when unavailable.
SIMD handles full four-float vectors and a scalar tail. Zero dimensions are
valid and produce an empty matrix; GPU backend execution is not yet
implemented.

## CPU multiplication strategies

All variants return a new matrix and reject inputs unless `lhs.cols() ==
rhs.rows()`. A zero inner dimension produces a correctly shaped, zero-filled
result; zero output dimensions produce an empty matrix.

- `multiply_naive` uses `i-j-k` and is the simple correctness reference.
- `multiply_ikj` uses `i-k-j`: the inner loop walks across contiguous rows of
  the right-hand matrix and result, improving spatial locality compared with
  the reference loop order.
- `multiply_tiled` applies the same accumulation to configurable blocks in
  row, inner, and column dimensions. Its edge bounds support dimensions not
  evenly divisible by the tile size; a zero tile size is invalid.
- `multiply_parallel` divides output rows among a requested number of
  `std::thread` workers. Remainder rows are distributed across the first
  workers, worker count is capped at output rows, and workers only write
  distinct result rows.
- `multiply_openmp` parallelizes output rows with static scheduling when CMake
  finds OpenMP. Otherwise it calls the portable `i-k-j` implementation.
- `multiply_simd` uses SSE2 to broadcast each left-hand value and accumulate
  four right-hand/output columns at a time. Remaining columns use a scalar
  tail; when the compiler/target cannot guarantee x64 SSE2, the API uses the
  portable `i-k-j` implementation.

Seeded tests compare each optimized variant with the naive reference using an
absolute-plus-relative floating-point tolerance, since changing accumulation
order can produce small rounding differences. No runtime or speedup claims are
made; formal benchmarking is planned separately.
