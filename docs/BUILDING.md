# Building GPUForge

GPUForge builds a C++17 library and CLI for CPU and optional OpenCL
benchmarks. See [additional workloads](WORKLOADS.md) for vector, reduction,
transpose and image commands.

## Prerequisites

### Windows

- Windows 10 or 11.
- Visual Studio Build Tools with the **Desktop development with C++** workload,
  an x64 MSVC toolset, and a Windows SDK.
- CMake 3.20 or newer and Ninja available on `PATH`.
- PowerShell.

The project has been verified with Visual Studio 2019 Build Tools, MSVC
19.29.30159.0, CMake 3.20, Ninja 1.10.2, and Windows SDK 10.0.19041.0. The
repository helper enters that Visual Studio 2019 x64 developer environment:

```powershell
. .\scripts\Enter-VSDevShell.ps1
```

Dot-sourcing keeps the environment changes in the current PowerShell session.
If Visual Studio is installed in a different location or version, use its
x64 Developer PowerShell instead.

### Linux

- A GCC C++ toolchain (`gcc` and `g++`).
- CMake 3.20 or newer.
- Ninja.
- Internet access on the first test-enabled configure, so CMake FetchContent can
  download the pinned GoogleTest dependency.

The hosted Linux CI uses Ubuntu and GCC. The shared presets select Ninja and
use `CC`/`CXX` to select the compiler.

## Configure, build, and test

The tracked `CMakePresets.json` provides `debug` and `release` configure, build,
and test presets. Set compiler environment variables before the first
configuration so CMake detects the intended toolchain.

### Windows with MSVC

In PowerShell, activate the MSVC environment and select MSVC explicitly:

```powershell
. .\scripts\Enter-VSDevShell.ps1
$env:CC = 'cl.exe'
$env:CXX = 'cl.exe'
```

The local `CMakeUserPresets.json` described below provides `msvc-x64-debug` and
`msvc-x64-release` presets. Configure, build, and test Debug:

```powershell
cmake --preset msvc-x64-debug "-DBUILD_TESTING=ON"
cmake --build --preset msvc-x64-debug --parallel 2
ctest --preset msvc-x64-debug --output-on-failure --no-tests=error
```

For Release, use the corresponding preset:

```powershell
cmake --preset msvc-x64-release "-DBUILD_TESTING=ON"
cmake --build --preset msvc-x64-release --parallel 2
ctest --preset msvc-x64-release --output-on-failure --no-tests=error
```

### Linux with GCC

In Bash, select GCC before configuring. These commands use the shared presets:

```bash
export CC=gcc
export CXX=g++

cmake --preset debug -DBUILD_TESTING=ON
cmake --build --preset debug --parallel 2
ctest --preset debug --output-on-failure --no-tests=error
```

For Release:

```bash
cmake --preset release -DBUILD_TESTING=ON
cmake --build --preset release --parallel 2
ctest --preset release --output-on-failure --no-tests=error
```

`--no-tests=error` makes CTest return a failure if it discovers no tests.
The current suite contains 62 discovered CTest cases.

## Machine-local CMake presets

`CMakePresets.json` is tracked and contains portable project-wide defaults.
`CMakeUserPresets.json` is an optional, untracked file for local compiler paths,
SDK tools, or private build-directory choices; `.gitignore` excludes it. Do not
commit machine-specific paths.

For a fresh Windows clone, a local file can define MSVC presets that inherit the
shared settings while using separate build directories. Merge these entries
into an existing `CMakeUserPresets.json` rather than overwriting local
configuration:

```json
{
  "version": 2,
  "configurePresets": [
    {
      "name": "msvc-x64-debug",
      "inherits": "debug",
      "binaryDir": "${sourceDir}/build/msvc-x64-debug"
    },
    {
      "name": "msvc-x64-release",
      "inherits": "release",
      "binaryDir": "${sourceDir}/build/msvc-x64-release"
    }
  ],
  "buildPresets": [
    {
      "name": "msvc-x64-debug",
      "configurePreset": "msvc-x64-debug"
    },
    {
      "name": "msvc-x64-release",
      "configurePreset": "msvc-x64-release"
    }
  ],
  "testPresets": [
    {
      "name": "msvc-x64-debug",
      "configurePreset": "msvc-x64-debug",
      "output": {
        "outputOnFailure": true
      }
    },
    {
      "name": "msvc-x64-release",
      "configurePreset": "msvc-x64-release",
      "output": {
        "outputOnFailure": true
      }
    }
  ]
}
```

The current local setup adds machine-specific tool settings to these presets.
On another machine, `CC=cl.exe` and `CXX=cl.exe` plus the Visual Studio
developer environment are sufficient when MSVC, Ninja, and SDK tools are
available on `PATH`.

## Compiler selection and troubleshooting

CMake stores the selected compiler in each build directory's cache. If both
MinGW and MSVC are on `PATH`, or if a build directory was first configured
with another compiler, changing `CC` and `CXX` will not replace the cached
compiler. Set the variables before configuring and use a fresh build directory
(for example, a new local preset with a distinct `binaryDir`) when switching
compilers. Do not reuse a cache to switch between MSVC and GCC.

In PowerShell, quote `-D` values as one native-command argument, as shown in
the Windows examples. For executable paths containing spaces, invoke the path
with PowerShell's call operator, for example:

```powershell
& '.\build\msvc-x64-debug\gpuforge.exe' --version
```

## Production build without tests

Set `BUILD_TESTING=OFF` to omit GoogleTest and all test targets. On Windows:

```powershell
cmake --preset msvc-x64-release "-DBUILD_TESTING=OFF"
cmake --build --preset msvc-x64-release --parallel 2
.\build\msvc-x64-release\gpuforge.exe --version
```

On Linux:

```bash
cmake --preset release -DBUILD_TESTING=OFF
cmake --build --preset release --parallel 2
./build/release/gpuforge --version
```

## OpenCL option

OpenCL uses dynamic platform-loader discovery and does not require a system
SDK header or import library for builds. Enable or disable the backend with:

```powershell
cmake --preset msvc-x64-release "-DGPUFORGE_ENABLE_OPENCL=ON"
cmake --preset msvc-x64-release "-DGPUFORGE_ENABLE_OPENCL=OFF"
```

If no OpenCL runtime or GPU device exists, `list-backends` reports OpenCL as
unavailable and GPU-dependent tests are skipped. An explicit
`--backend opencl` benchmark fails instead of substituting CPU execution.

## CLI usage and exit codes

| Invocation | Behavior | Exit code |
| --- | --- | ---: |
| `gpuforge` | Prints application name, version, and description | `0` |
| `gpuforge --help` or `gpuforge -h` | Prints usage and options to standard output | `0` |
| `gpuforge --version` or `gpuforge -v` | Prints application name and version | `0` |
| `gpuforge --unknown` | Prints an error and help hint to standard error | `2` |
| `gpuforge --help extra` | Reports unexpected extra arguments to standard error | `2` |

The version is defined once by CMake's `project(... VERSION ...)` value and is
used by the application and tests.

## Quality checks

CTest uses GoogleTest discovery before execution with a 90-second discovery
timeout. Keep `--no-tests=error`. Eight cases skip explicitly without a GPU.
The nine `benchmark.smoke.*` tests use tiny CPU workloads, validate both
export formats and impose no performance thresholds. Run them alone with
`ctest --test-dir build/release -R '^benchmark[.]smoke' --output-on-failure --no-tests=error`.

The [CI workflow](../.github/workflows/ci.yml) runs the full MSVC/GCC,
Debug/Release and OpenCL ON/OFF matrix. Windows initializes the installed
Visual Studio developer shell using vswhere. CMake selects CMP0135 NEW when
available and retains CMake 3.20 compatibility. The reusable
[production job](../.github/workflows/benchmark.yml) verifies a test-free
Release build, checks CPU exports and keeps smoke artifacts for seven days.
Hosted timings are unsuitable as performance baselines.

On Linux with Clang 18 and Ninja, use a separate tree for combined ASan and
UBSan. Clang or GCC is required. Findings terminate the run.

```bash
CC=clang-18 CXX=clang++-18 cmake -S . -B build/sanitize -G Ninja -DCMAKE_BUILD_TYPE=Debug -DGPUFORGE_ENABLE_SANITIZERS=ON -DGPUFORGE_ENABLE_OPENCL=OFF
cmake --build build/sanitize --parallel 2
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 ctest --test-dir build/sanitize --output-on-failure --no-tests=error
```

Use clang-format 12 (CI pins 12.0.1 to match the local LLVM major) and
clang-tidy 18 for production translation units. Static analysis uses a
compilation database so generated OpenCL headers and build flags resolve.

```bash
git ls-files -z '*.cpp' '*.hpp' | xargs -0 clang-format --dry-run --Werror
cmake -S . -B build/analysis -G Ninja -DCMAKE_CXX_COMPILER=clang++-18 -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DBUILD_TESTING=OFF
git ls-files -z 'src/*.cpp' | xargs -0 clang-tidy-18 -p build/analysis
```

## Benchmark command

Run all available CPU matrix multiplication algorithms on a square matrix and
export both formats:

```powershell
.\build\msvc-x64-release\gpuforge.exe benchmark --workload matmul --backend cpu --size 512 --algorithm all --warmups 1 --repetitions 5 --threads 1 --tile-size 32 --seed 5489 --output .\benchmarks\data\local_512 --format both
```

For a rectangular multiplication, replace `--size 512` with all three
dimensions, for example `--rows 192 --inner 128 --cols 256`. The CLI rejects
mixing square and rectangular forms. Optional backends that are unavailable
are reported as unavailable; portable fallbacks are not mislabeled as OpenMP
or SIMD. See [BENCHMARKING.md](BENCHMARKING.md) for complete options,
visualization, result schema, and timing methodology.

## Related documentation

- [Architecture](ARCHITECTURE.md)
- [Git workflow](GIT_WORKFLOW.md)
- [Project specification](../PROJECT_SPEC.md)
- [Roadmap](../ROADMAP.md)
- [Progress](../PROGRESS.md)

## Native archives

In a fresh Release tree, use the same compiler environment as above.

```sh
cmake --preset release -DBUILD_TESTING=OFF
cmake --build --preset release --parallel 4
cpack --config build/release/CPackConfig.cmake
```

Find the ZIP (Windows) or tar.gz (Linux) and its SHA256 sidecar under
`build/release/packages`. For your own build or a trusted CI artifact, run

```sh
cmake "-DARCHIVE=/absolute/path/to/archive.tar.gz" -P scripts/verify-package.cmake
```

Use the full ZIP path on Windows. The script checks the hash, extracts to
a unique temporary directory, checks resources and version and validates
CPU matmul, sum and Sobel from outside the checkout. Keep the sidecar
beside the archive. SHA256 detects corruption and does not establish who
built the package. See [runtime requirements](USAGE.md).

[Native archives](../.github/workflows/release.yml) runs from CI and on
approved vMAJOR.MINOR.PATCH tags that match PROJECT_VERSION. Tag approval
is a maintainer responsibility. The workflow has read-only repository
access and uploads Actions artifacts for 14 days. It creates no tags or
public releases. The package recipe is shared across runs. Compiler and
archive timestamps can change the bytes between builds.

See [dashboard setup](DASHBOARD.md) for the separate frontend build.
