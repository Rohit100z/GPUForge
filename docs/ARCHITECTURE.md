# GPUForge Architecture

## Execution flow

CLI or future UI
-> Core application
-> CPU benchmark engine
-> matrix multiplication implementation
-> independent numerical validation
-> versioned CSV/JSON exporter
-> Python visualization scripts

## Core design principles

- CPU and GPU implementations remain separate.
- Interfaces allow new workloads and backends with minimal rewrites.
- OpenCL is an optional dependency.
- Numerical validation is independent of benchmark timing.
- Benchmark exports use a stable schema for the dashboard.
- Unnecessary inheritance and premature abstraction are avoided.
- Performance is reported only for available algorithms whose output passes
  comparison with the naive reference.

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
order can produce small rounding differences.

## OpenCL backend

`gpuforge::gpu::OpenCLBackend` dynamically loads the platform ICD library,
enumerates GPU devices, creates a context and profiling-enabled queue, compiles
embedded vector-add/matmul kernels, manages buffers and events, and validates
results in the benchmark layer. Library and OpenCL object handles use RAII.
GPU program build logs are returned when compilation fails.

The backend does not depend on SDK headers or an import library at build time.
`GPUFORGE_ENABLE_OPENCL=ON` enables runtime discovery; OFF preserves a CPU-only
build. An explicit OpenCL benchmark reports unavailable status and never
substitutes CPU execution.

The Intel Arc iGPU shares system memory, so host-to-device and device-to-host
transfers are shared-memory operations rather than discrete PCIe transfers.
The vector and matrix kernels are correctness-focused; Phase 5 owns local
memory and advanced work-group optimization.

## Benchmarking and validation

The `gpuforge::benchmark` APIs are in `include/gpuforge/benchmark/` and
`src/benchmark/`. Benchmark inputs use a configurable seed, and all CPU
algorithms consume identical inputs. Warmups precede measured repetitions.
The default timer uses `std::chrono::steady_clock`; the computation timer is
injectable so a future device backend can provide event-based timing without
changing the result model.

Computation timing includes multiplication and output allocation but excludes
input generation, validation, and result checksum consumption. End-to-end
timing includes input generation and multiplication. Initialization is
measured separately. Results include min/max/mean/median and population
standard deviation, GFLOPS, and speedup relative to the naive implementation
only when the naive baseline and candidate both pass validation. Numerical
validation runs before timed measurements and includes absolute/relative
tolerances, non-finite detection, and error metrics.

CSV and JSON exports use schema version 2 and include build, compiler, host,
workload, algorithm, configuration, timing, throughput, speedup, and
validation data. OpenCL rows also include host-to-device, kernel, and
device-to-host timing fields. Unavailable metadata is represented explicitly
rather than invented. The plotting utility accepts schema 1 and schema 2.
See [BENCHMARKING.md](BENCHMARKING.md) and [OPENCL.md](OPENCL.md) for
reproducible commands and measured results.
