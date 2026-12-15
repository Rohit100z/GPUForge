# GPUForge

[![CI](https://github.com/Rohit100z/GPUForge/actions/workflows/ci.yml/badge.svg?branch=develop)](https://github.com/Rohit100z/GPUForge/actions/workflows/ci.yml)

GPUForge is an incremental C++ project for exploring heterogeneous computing,
numerical correctness, and performance engineering. Its long-term goal is to
compare CPU and GPU implementations of computational workloads; the current
implementation includes the native project foundation, CLI, and CPU matrix
storage and multiplication variants.

## Current implementation

- A modular C++17 core library and `gpuforge` executable, configured with CMake
  and Ninja.
- A reusable `gpuforge::cpu::Matrix` type with contiguous row-major `float`
  storage and checked element access.
- Naive `i-j-k`, cache-aware `i-k-j`, tiled, and multithreaded matrix
  multiplication variants, with optional OpenMP and SSE2 SIMD backends when
  supported.
- CLI application information, `--help`/`-h`, and `--version`/`-v`.
- Explicit handling of unknown and extra arguments, with usage errors written
  to standard error and exit code `2`.
- 33 GoogleTest unit cases and five executable-level CTest integration cases.
- A four-job GitHub Actions matrix covering Windows/MSVC and Linux/GCC in
  Debug and Release.

The first hosted CI run, [49573010406](https://github.com/Rohit100z/GPUForge/actions/runs/49573010406),
passed all four jobs. Its Windows jobs also reported a GitHub Actions
annotation that `ilammy/msvc-dev-cmd` targets deprecated Node.js 20 and is
currently forced to Node.js 24 by the runner. This non-failing warning still
needs follow-up.

## Repository layout

```text
.github/workflows/ci.yml       Cross-platform build and test workflow
docs/                          Architecture, build, and Git workflow guides
include/gpuforge/core/          Public core headers
include/gpuforge/cpu/           CPU matrix and multiplication APIs
scripts/                        Local Windows MSVC environment helper
src/core/                       Core application implementation
src/cpu/                        Matrix and CPU multiplication implementations
src/main.cpp                    Minimal executable entry point
tests/unit/                     Core-level GoogleTest cases
tests/integration/              Executable-level CLI tests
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

## Scope and roadmap

Naive, cache-aware, tiled, and multithreaded CPU matrix multiplication are
implemented. OpenMP and SSE2 are detected and enabled when supported; both
APIs retain portable scalar fallbacks. OpenCL kernel execution, GPU
acceleration, benchmarking, result export, and frontend functionality are not
implemented, and no performance results are claimed.
See the [roadmap](ROADMAP.md) for the full sequence.

## Project documentation

- [Build and development setup](docs/BUILDING.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Git workflow](docs/GIT_WORKFLOW.md)
- [Project specification](PROJECT_SPEC.md)
- [Roadmap](ROADMAP.md)
- [Progress](PROGRESS.md)

## License

GPUForge is available under the MIT License. See [LICENSE](LICENSE).
