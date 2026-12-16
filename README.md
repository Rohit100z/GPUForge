# GPUForge

[![CI](https://github.com/Rohit100z/GPUForge/actions/workflows/ci.yml/badge.svg?branch=develop)](https://github.com/Rohit100z/GPUForge/actions/workflows/ci.yml)

GPUForge is an incremental C++ project for exploring heterogeneous computing,
numerical correctness, and performance engineering. Its long-term goal is to
compare CPU and GPU implementations of computational workloads. The current
implementation includes CPU and OpenCL workloads, a reusable benchmark and
numerical-validation library, and versioned result exports.

## Current implementation

- A modular C++17 core library and `gpuforge` executable, configured with CMake
  and Ninja.
- A reusable `gpuforge::cpu::Matrix` type with contiguous row-major `float`
  storage and checked element access.
- Naive `i-j-k`, cache-aware `i-k-j`, tiled, and multithreaded matrix
  multiplication variants, with optional OpenMP and SSE2 SIMD backends when
  supported.
- A benchmarking engine with deterministic inputs, warmups, repeated
  measurements, timing statistics, GFLOPS, validated speedups, and CSV/JSON
  output.
- An optional dynamic OpenCL backend for Intel/portable GPU runtimes, with
  naive and tiled rectangular matrix kernels, event profiling,
  reusable buffers and optional work-group tuning.
- Numerical validation of each algorithm against the naive reference before
  performance data is reported.
- [Eight additional workloads](docs/WORKLOADS.md) covering vector arithmetic,
  dot product, sum reduction, transpose, RGB grayscale, box blur and Sobel.
- Python plots for validated latency, throughput, effective bandwidth and error.
- CLI application information, `--help`/`-h`, and `--version`/`-v`.
- CLI commands for build/hardware information, workload/backend listings, and
  configurable workload benchmarks.
- 86 CTest cases, including nine CPU benchmark smoke tests.
- Windows/MSVC and Linux/GCC Debug and Release CI with OpenCL on and off,
  plus [formatting, static analysis, sanitizers and production checks](docs/BUILDING.md#quality-checks).

CPU and GPU measurements and methodology are documented in
[docs/BENCHMARKING.md](docs/BENCHMARKING.md); the generated result data and
plots are in [benchmarks/data/](benchmarks/data/) and
[benchmarks/plots/](benchmarks/plots/).

## Repository layout

```text
.github/workflows/ci.yml       Cross-platform build and test workflow
benchmarks/data/                Recorded CSV and JSON CPU results
benchmarks/plots/               Generated benchmark visualizations
benchmarks/scripts/             Python plotting utility
include/gpuforge/gpu/           Optional dynamic OpenCL backend API
src/gpu/                        OpenCL runtime and kernel integration
kernels/opencl/                 Vector-add and naive matmul kernels
docs/                          Architecture, build, benchmarking, and Git guides
include/gpuforge/core/          Public core headers
include/gpuforge/benchmark/     Timing, validation, metadata, and export APIs
include/gpuforge/cpu/           CPU matrix and multiplication APIs
scripts/                        Local Windows MSVC environment helper
src/core/                       Core application implementation
src/cpu/                        Matrix and CPU multiplication implementations
src/main.cpp                    Minimal executable entry point
tests/unit/                     Core-level GoogleTest cases
tests/integration/              Executable-level CLI tests
src/benchmark/                  Benchmark, validation, metadata, and export code
CMakeLists.txt                  Project targets and test dependency setup
CMakePresets.json               Shared Debug and Release presets
PROJECT_SPEC.md                 Full project requirements
ROADMAP.md                      Authoritative development phases
PROGRESS.md                     Verified project status and decisions
```

## Build and run

See the cross-platform [build guide](docs/BUILDING.md) for prerequisites,
compiler setup, Debug and Release configure/build/test commands, and
troubleshooting. The CLI currently supports:

```text
gpuforge
gpuforge --help
gpuforge --version
```

Successful invocations return `0`; unknown options and unexpected extra
arguments return `2`.
Example commands for the CLI are shown below.

```text
gpuforge list-workloads
gpuforge benchmark --workload matmul --size 512 --algorithm all --threads 4 --repetitions 5
gpuforge benchmark --workload dot-product --size 1048583 --threads 4 --backend opencl
gpuforge benchmark --workload sobel --rows 513 --cols 769 --threads 4 --backend opencl
```

## Scope and roadmap

[Phase 6 measurements](docs/WORKLOADS.md#release-observations) compare
one and four CPU workers with Intel Arc. The GPU kernels were faster across
the eight additional workloads, but only sum also finished faster end to end.
See the [latency chart](benchmarks/plots/phase6_latency.png) and
[bandwidth chart](benchmarks/plots/phase6_bandwidth.png).

[Phase 5](docs/BENCHMARKING.md#phase-5-gpu-optimization) compares naive and
tiled kernels, buffer reuse and optimized CPU variants on one Intel Arc laptop.
Run `gpuforge benchmark --workload matmul --algorithm all --size 512 --tile-size 16`
for a matched comparison. Use `--backend opencl --algorithm opencl-tiled
--tune-workgroup` for device-specific tile selection. See the [roadmap](ROADMAP.md).

## Project documentation

- [Build and development setup](docs/BUILDING.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Benchmarking methodology and results](docs/BENCHMARKING.md)
- [OpenCL integration](docs/OPENCL.md)
- [Git workflow](docs/GIT_WORKFLOW.md)
- [Project specification](PROJECT_SPEC.md)
- [Roadmap](ROADMAP.md)
- [Progress](PROGRESS.md)

## License

GPUForge is available under the MIT License. See [LICENSE](LICENSE).
