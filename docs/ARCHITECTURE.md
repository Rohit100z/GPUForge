# GPUForge Architecture

## Execution flow

Native CLI
-> Core application
-> benchmark engine
-> CPU or OpenCL workload
-> independent numerical validation
-> versioned CSV/JSON exporter
-> Python visualization scripts or static dashboard manifest

The [dashboard](DASHBOARD.md) is a separate React application. Its only
connection to the benchmark engine is the versioned report format. Node
checks the paired source reports and writes a static manifest. The browser
uses the same normalization code for local imports. Simulation state stays
separate from benchmark records. CPack distributes the CLI and embedded
kernels independently of the frontend.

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
valid and produce an empty matrix when the output has a zero dimension.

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
The runtime caches compiled kernels and serializes access to their mutable
arguments and reusable buffers. The tiled kernel maps the fastest-changing
work-item index to columns. Each work-group stages two square blocks in local
memory. Device and kernel limits constrain tile selection. See
[OpenCL integration](OPENCL.md) for edge handling and timing boundaries.

## Vector, reduction and image workloads

`Shape` in `include/gpuforge/core/workload.hpp` checks extents and input
lengths before execution. All backends return a row-major matrix, including
a 1 x 1 matrix for scalar reductions. The CPU splits contiguous ranges among
workers and joins their partial sums. The GPU backend caches the program and
kernels, queues reduction passes in order and profiles each pass. These
paths use the same numerical validator, statistics and exporters as matmul.
[Schema 4](WORKLOADS.md) adds rates for these workloads while preserving
matmul schema 3.

## Benchmarking and validation

The benchmark engine in `src/benchmark/` generates deterministic inputs and
checks each implementation against its serial CPU reference. Tiled candidates
also have to match naive OpenCL. The tuner retains the supported candidate
with the lowest median kernel duration and reports that candidate's statistics
and validation. Warmups, validation and checksum consumption stay outside
measured intervals.

CPU computation uses a host timer. OpenCL uses device events for computation
and transfers, plus separate host clocks for the operation and for execution
with input generation. Schema 3 CSV and JSON exports include configuration,
device limits, timing, validation and speedups. The plotter also reads schemas
1 and 2. See [benchmarking](BENCHMARKING.md) for measurement conventions.
