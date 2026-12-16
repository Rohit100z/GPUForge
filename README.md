# GPUForge

[![CI](https://github.com/Rohit100z/GPUForge/actions/workflows/ci.yml/badge.svg?branch=develop)](https://github.com/Rohit100z/GPUForge/actions/workflows/ci.yml)

GPUForge benchmarks nine workloads on C++17 CPUs and OpenCL GPUs, checks
the results against portable references and exports versioned CSV and JSON.
A static React workstation brings the measurements, kernel choices and
execution models together.

![GPUForge overview with measured CPU and GPU performance](docs/screenshots/overview-1440.png)

[Benchmark Explorer](docs/screenshots/benchmarks-1280.png) |
[Simulation Lab on tablet](docs/screenshots/lab-768.png) |
[Mobile overview](docs/screenshots/overview-390.png)

## What the measurements show

For 512 x 512 matrix multiplication in the [Phase 6 run](docs/WORKLOADS.md),
four-thread OpenMP took **33.435 ms** end to end. Intel Arc with a 16 x 16
tile took **9.133 ms**, including **1.151 ms** in the kernel. The ratio
of total medians was **3.66x**. Across the other eight workloads only sum
beat the fastest measured CPU total. All 32 rows passed validation.

These Windows Release measurements use deterministic inputs, one warmup
and five repetitions. Initialization and transfers can change which backend
wins. Device intervals use OpenCL event START and END timestamps. Historical
Phase 4 profiles used incorrect selectors. See [timing boundaries and
corrections](docs/BENCHMARKING.md). The measurements cover one Intel Arc
laptop. AMD and NVIDIA hardware remain untested.

## Explore the results

[Open the live GPUForge dashboard](https://gpuforge-dashboard.vercel.app/)

Use Node 24.11+ within 24.x and npm to run the dashboard locally.

```sh
cd dashboard
npm ci
npm run validate
npm run dev
```

Open the URL printed by Vite. Search with Ctrl/Cmd+K, filter measurements,
inspect a kernel, step through a tile or import native reports in memory.
The browser reads recorded data and runs educational simulations. Native
benchmarks run separately. See [frontend tests, data provenance and Vercel
setup](docs/DASHBOARD.md).

## Install the native CLI

Download [GPUForge v1.0.0](https://github.com/Rohit100z/GPUForge/releases/tag/v1.0.0)
from the public release built at `f108cb9`.

| Platform | CLI archive | Checksum |
| --- | --- | --- |
| Windows x64 | [ZIP](https://github.com/Rohit100z/GPUForge/releases/download/v1.0.0/GPUForge-1.0.0-Windows-AMD64.zip) | [SHA256](https://github.com/Rohit100z/GPUForge/releases/download/v1.0.0/GPUForge-1.0.0-Windows-AMD64.zip.sha256) |
| Linux x86-64 | [TAR.GZ](https://github.com/Rohit100z/GPUForge/releases/download/v1.0.0/GPUForge-1.0.0-Linux-x86_64.tar.gz) | [SHA256](https://github.com/Rohit100z/GPUForge/releases/download/v1.0.0/GPUForge-1.0.0-Linux-x86_64.tar.gz.sha256) |

Download both files for your platform. Verify the archive checksum before
extracting it, then follow [USAGE.md](docs/USAGE.md). The README bundled
with v1.0.0 describes an earlier failed packaging attempt. The published
archives passed version and checksum verification.

### Release preflight

Before requesting a new tag, configure the exact candidate commit and check
the proposed tag against CMake, CPack and both dashboard manifests. Replace
the example tag with the intended version. This check creates no tags.

```sh
cmake --preset release -DBUILD_TESTING=OFF
cmake -DBUILD_DIR=build/release "-DRELEASE_TAG=v1.0.0" -P scripts/check-release-version.cmake
```

Only tag a reviewed, passing commit with explicit approval and an unused
`vMAJOR.MINOR.PATCH` name. Never overwrite a published tag. The
[archive workflow](.github/workflows/release.yml) checks the tag again,
builds and tests both packages and uploads Actions artifacts. Publishing a
GitHub Release is a separate approval step.

### Build from source

To build from a checkout, use CMake, Ninja and a C++17 compiler in a
developer shell. Run these commands at the repository root.

```sh
cmake --preset release -DBUILD_TESTING=ON
cmake --build --preset release --parallel 4
ctest --preset release --output-on-failure --no-tests=error
./build/release/gpuforge list-workloads
```

CPU execution requires no OpenCL driver. GPU commands require a compatible
vendor runtime. The CLI selects a CPU implementation or dispatches embedded
kernels via the dynamic OpenCL backend, validates the results and writes
the report. See [architecture](docs/ARCHITECTURE.md).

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
- 88 CTest cases, including nine CPU benchmark smoke tests.
- Windows/MSVC and Linux/GCC Debug and Release CI with OpenCL on and off,
  plus [formatting, static analysis, sanitizers and production checks](docs/BUILDING.md#quality-checks).

CPU and GPU measurements and methodology are documented in
[docs/BENCHMARKING.md](docs/BENCHMARKING.md); the generated result data and
plots are in [benchmarks/data/](benchmarks/data/) and
[benchmarks/plots/](benchmarks/plots/).

## Repository layout

```text
.github/workflows/ci.yml       Cross-platform build and test workflow
benchmarks/data/                Recorded CSV and JSON CPU/GPU results
benchmarks/plots/               Generated benchmark visualizations
benchmarks/scripts/             Python plotting utility
include/gpuforge/gpu/           Optional dynamic OpenCL backend API
src/gpu/                        OpenCL runtime and kernel integration
kernels/opencl/                 OpenCL kernel sources
dashboard/                      Static React application and browser tests
docs/                           Architecture, build, benchmarking, and Git guides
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

## Continuous integration

In addition to the native matrix, Linux runs Clang ASan/UBSan. Hardware
tests skip explicitly when a compatible GPU is absent. CI checks the
dashboard manifest, lint, unit tests, production build and Chromium user
flows. Both packaging jobs verify SHA256, extract the archive and run
the executable outside the checkout. See [archive checks](docs/BUILDING.md#native-archives).

## Project documentation

- [Project overview and timed demonstration](docs/portfolio/PROJECT_OVERVIEW.md)
- [Code walkthrough](docs/interview/CODEBASE_GUIDE.md) and [performance analysis](docs/interview/PERFORMANCE_ANALYSIS.md)
- [Dashboard development and deployment](docs/DASHBOARD.md)
- [Running a packaged CLI](docs/USAGE.md)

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
