# Building GPUForge

This guide covers the project as it exists today: a C++17 core library, a
row-major matrix storage type, naive, cache-aware, tiled, and multithreaded
matrix multiplication, optional OpenMP and SSE2 SIMD backends, the CLI, and
tests. The CPU benchmarking engine, numerical validation, CSV/JSON exports,
and Python visualizations are also available. GPU execution is not implemented.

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

## Current limitations

The CLI exposes application/build information, workload/backend listings,
and CPU matrix benchmark commands. The CPU library provides matrix storage,
naive multiplication, cache-aware `i-k-j`, tiled, standard-thread, optional
OpenMP, and compiler-detected SSE2 SIMD implementations. Set
`GPUFORGE_ENABLE_OPENMP=OFF` or
`GPUFORGE_ENABLE_SIMD=OFF` to disable those backends; their public APIs use
portable scalar fallbacks. CPU benchmarking, numerical validation, result
export, and visualization are implemented; consult
[BENCHMARKING.md](BENCHMARKING.md) for commands, methodology, actual results,
and interpretation. OpenCL vector and naive matmul kernels, dynamic runtime
detection, and profiling boundaries are implemented. Tiled GPU kernels,
local-memory optimization, GPU performance tuning, and a web dashboard remain
planned in later phases of [ROADMAP.md](../ROADMAP.md).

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
