# CPU Benchmarking and Numerical Validation

GPUForge provides a reusable benchmark engine for the six CPU matrix
multiplication implementations. It validates each result against the naive
reference before publishing timing, throughput, or speedup. This phase does
not execute GPU workloads or claim GPU acceleration.

## Run a benchmark

The CLI accepts square or rectangular matrices. Square example:

```powershell
.\build\msvc-x64-release\gpuforge.exe benchmark --workload matmul --backend cpu --size 512 --algorithm all --warmups 1 --repetitions 5 --threads 1 --tile-size 32 --seed 5489 --output .\benchmarks\data\local_512 --format both
```

Rectangular example:

```powershell
.\build\msvc-x64-release\gpuforge.exe benchmark --workload matmul --backend cpu --rows 192 --inner 128 --cols 256 --algorithm tiled --tile-size 32 --warmups 1 --repetitions 5 --seed 5489 --output .\benchmarks\data\local_rectangular --format both
```

Use the Linux executable path `./build/release/gpuforge` with the same
arguments. `--size N` is mutually exclusive with the complete
`--rows M --inner K --cols N` set.

Available algorithms are `naive`, `ikj`, `tiled`, `parallel`, `openmp`, and
`simd`; `--algorithm all` requests every one. `--threads` controls the
standard-thread and OpenMP implementations, and `--tile-size` configures the
tiled implementation. `--seed` selects deterministic inputs. Warmups and
measured repetitions are controlled by `--warmups` and `--repetitions`.
`--abs-tolerance` and `--rel-tolerance` configure numerical validation.
Output can be JSON, CSV, or both. The output path is a base name: GPUForge
adds `.json` and/or `.csv`.

The `info`, `list-workloads`, and `list-backends` commands show build metadata,
the implemented workload, and the backends available in that build. If
OpenMP or SSE2 is unavailable, the benchmark marks it unavailable instead of
timing its portable fallback under an optimized-backend label.

## Methodology

- Inputs are generated deterministically from the configured seed using
  `std::mt19937`; algorithms in one report use identical matrices.
- The default timer uses the monotonic `std::chrono::steady_clock`. A
  computation timer interface is injectable for future device-event timing,
  but GPU event timing is not implemented.
- Validation is performed before timed repetitions. Each measured result is
  consumed after its timed interval to prevent the computation from being
  optimized away.
- Computation time includes matrix multiplication and output allocation. It
  excludes input generation, numerical validation, and result-checksum
  consumption.
- End-to-end time includes input generation and multiplication. Input
  initialization is also reported separately.
- Each timing series reports minimum, maximum, arithmetic mean, median, and
  population standard deviation. GFLOPS is calculated as `2 * rows * inner
  * cols / (mean_computation_milliseconds * 1e6)`.
- Speedup is relative to the measured naive implementation and is emitted
  only if the naive baseline and candidate both pass validation.
- Validation requires matching dimensions and finite values. An element
  passes when `abs(actual - reference) <= absolute_tolerance +
  relative_tolerance * abs(reference)`. The report also includes maximum and
  mean absolute error, MSE, RMSE, and maximum relative error.

Timer values are observations, not guarantees. They depend on processor
frequency, power and thermal state, background activity, compiler, compiler
flags, and operating system. Compare runs made with the same configuration
and environment; do not infer universal performance from this laptop's data.

## Result schema

Exports identify the data with `schema_version: 1` for the Phase 3 CPU
schema or `schema_version: 2` for CPU/OpenCL exports. Phase 4 OpenCL rows add
host-to-device, kernel, and device-to-host mean timing fields.

- JSON stores host/build metadata, benchmark configuration, and a result
  object per algorithm. Timing statistics, validation, availability, GFLOPS,
  and speedup are represented as nested fields.
- CSV stores one algorithm result per row with corresponding flattened
  metadata and metrics.
- Metadata includes UTC timestamp, GPUForge version, Git commit when
  available, operating system, CPU model and logical CPU count, compiler and
  version, and build configuration. Missing values are labeled `unavailable`
  in JSON metadata or left null/empty where appropriate; no hardware
  information is fabricated.
- Unavailable algorithm timings and metrics that were not measured are
  represented as unavailable or null, not as measured zeroes.

Consumers should reject unsupported schema versions rather than assume that
fields remain unchanged. The Python plotter currently accepts version 1 only.

## Visualize exported data

Install the optional Python packages:

```powershell
python -m pip install -r .\benchmarks\requirements.txt
```

Generate plots from the recorded CSV datasets:

```powershell
$resultFiles = Get-ChildItem .\benchmarks\data\phase3_*.csv | ForEach-Object { $_.FullName }
python .\benchmarks\scripts\plot_results.py $resultFiles --output-dir .\benchmarks\plots
```

On Linux, pass the CSV paths using the shell glob:

```bash
python benchmarks/scripts/plot_results.py benchmarks/data/phase3_*.csv --output-dir benchmarks/plots
```

The script filters unavailable results and any result that did not pass
numerical validation. It creates execution-time, speedup, GFLOPS, numerical
error, matrix-size scaling, thread-count scaling, and tile-size comparison
plots. The included data uses separate size, thread, and tile sweeps so each
plot compares like-for-like settings. JSON files are also supported; do not
pass both formats of the same run unless duplicate records are intended.

## Recorded Release measurements

The committed dataset was collected on one Windows laptop using Release mode,
MSVC 19.29.30159.0, an Intel Core Ultra 7 155H, and 22 logical CPUs. These
results are from the recorded run only. Each size used seed 5489, one warmup,
five measured repetitions, one requested worker, and tile size 32. All six
available implementations passed numerical validation; maximum absolute
error was exactly zero in these saved records.

| Square size | Naive mean (ms) | SIMD mean (ms) | Fastest observed | Speedup vs naive |
| ---: | ---: | ---: | :--- | ---: |
| 128 | 3.955 | 0.840 | SIMD (SSE2) | 4.71x |
| 256 | 36.581 | 5.947 | SIMD (SSE2) | 6.15x |
| 512 | 347.583 | 50.745 | SIMD (SSE2) | 6.85x |
| 1024 | 6465.847 | 188.350 | SIMD (SSE2) | 34.33x |

Thread-count sweep medians for the 512-square workload:

| Workers | `std::thread` (ms) | OpenMP (ms) |
| ---: | ---: | ---: |
| 1 | 55.390 | 57.267 |
| 2 | 31.829 | 32.348 |
| 4 | 18.987 | 19.849 |
| 8 | 12.065 | 13.056 |

Tiled implementation medians for the 512-square workload:

| Tile size | Median computation time (ms) |
| ---: | ---: |
| 8 | 83.875 |
| 16 | 66.067 |
| 32 | 61.592 |
| 64 | 67.674 |
| 128 | 62.181 |

These observations show that SIMD was fastest in the four recorded size
experiments, while the best tested tile size was 32 for this specific sweep.
The thread sweeps improved as worker count increased up to eight in this
recorded run. This does not establish a general optimum: synchronization,
cache behavior, CPU scheduling, workload shape, and system load all affect
performance. The `i-k-j` loop and SIMD's contiguous vector accesses benefit
from row-major locality; the naive `i-j-k` reference walks a matrix column
with a larger stride.

The saved data consists of 13 configurations (four sizes, four thread counts,
and five tile sizes), in CSV and JSON, plus seven PNG plots under
`benchmarks/`. No GPU execution was performed.

## Phase 4 CPU and Intel Arc results

The Release Phase 4 sweeps used the same seed and repetition policy on the
Intel Arc iGPU and MSVC 19.29.30159.0 host:

| Size | Naive CPU mean | SSE2 SIMD CPU mean | OpenCL kernel mean | OpenCL end-to-end mean | Maximum absolute error |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 128 | 3.272 ms | 0.548 ms | 0.199 ms | 1.348 ms | 3.81e-6 |
| 256 | 34.627 ms | 4.618 ms | 1.380 ms | 2.746 ms | 6.68e-6 |
| 512 | 289.443 ms | 51.198 ms | 13.208 ms | 17.874 ms | 9.54e-6 |
| 1024 | 7371.256 ms | 297.775 ms | 103.713 ms | 114.911 ms | 1.91e-5 |

The 1024 OpenCL kernel and end-to-end values should not be compared directly
with Phase 3's earlier 1024 SIMD result: the runs used separate timing
sessions and system conditions. The 1024 SIMD result was rechecked in the
Phase 4 final Release run as 297.775 ms.

The iGPU shares system memory. The host-to-device and device-to-host exports
are shared-memory operation measurements, not discrete PCIe transfer costs.
The OpenCL result schema separates these fields from kernel timing and
end-to-end timing.

## Reproducibility and limitations

To reproduce a run, record the executable's Git commit, compiler/build
configuration, CPU, OS, dimensions, algorithm options, seed, warmup count,
repetition count, and output files. Preserve the raw exports alongside any
plots. Separate runs can vary due to the system state even with deterministic
input data.

The current engine benchmarks CPU matrix multiplication only. It does not
provide GPU execution, device transfers, GPU event timing, formal performance
regression thresholds, or a statistical comparison across multiple machines.
OpenMP and SSE2 rows are included only when those actual implementations are
available in the build.
