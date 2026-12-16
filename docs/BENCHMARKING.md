# Benchmarking and Numerical Validation

See [additional workloads](WORKLOADS.md) for schema 4, image layout,
workload-specific metrics, the four-worker comparison and measured plots.

GPUForge provides a reusable benchmark engine for six CPU and two OpenCL matrix
multiplication implementations. It validates each result against the naive
reference before publishing timing, throughput, or speedup.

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

Available algorithms are `naive`, `ikj`, `tiled`, `parallel`, `openmp`,
`simd`, `opencl` and `opencl-tiled`. Use `--algorithm all` for the mixed
comparison or add `--backend opencl` for the GPU pair and naive CPU baseline. `--threads` controls the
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
- Host timings use `std::chrono::steady_clock`. OpenCL computation and
  transfer timings use [device events](OPENCL.md#timing-boundaries).
- Validation is performed before timed repetitions. Each measured result is
  consumed after its timed interval to prevent the computation from being
  optimized away.
- CPU computation time includes matrix multiplication and output allocation. It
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

Matrix multiplication exports use schema 3 with GPU device limits, launch geometry,
buffer reuse, compilation and tuning costs, operation timing and separate
speedup ratios. Older exports identify the data with `schema_version: 1` for the Phase 3 CPU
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

The Phase 4 transfer fields measured queue delay and are unsuitable for transfer comparisons.
The iGPU shares system memory, so there is no discrete PCIe transfer here.
The OpenCL result schema separates these fields from kernel timing and
end-to-end timing.

## Reproducibility and limitations

To reproduce a run, record the executable's Git commit, compiler/build
configuration, CPU, OS, dimensions, algorithm options, seed, warmup count,
repetition count, and output files. Preserve the raw exports alongside any
plots. Separate runs can vary due to the system state even with deterministic
input data.

There are no formal regression thresholds or multi-machine comparisons.
OpenMP and SSE2 rows are included only when those actual implementations are
available in the build.

## Phase 5 GPU optimization

The 17 [report pairs](../benchmarks/data/) were measured on Windows with a
Core Ultra 7 155H and integrated Intel Arc Graphics, driver 32.0.101.8860,
OpenCL 3.0. Build `0be22de` used MSVC 19.29.30159.0 x64 Release
(`/O2 /Ob2 /DNDEBUG`). All runs used FP32, seed 5489 and one requested
CPU worker. The CPU comparison covers six algorithms including SSE2. It
does not establish a speedup over a fully threaded CPU or a tuned BLAS.

The original Phase 5 exports from `b16da4e` timed queue delay. All GPU
results below use corrected [event boundaries](OPENCL.md#timing-boundaries).
Each report includes matching CPU baselines. Timing comparisons use medians
from the same report. Kernel speedup divides naive GPU time by tiled GPU time.
End-to-end speedup divides the lowest CPU median by the tiled GPU median.
The CPU-only computation speedup field still compares means.

### Size sweep

The `phase5_cpu_size_*` reports include both GPU kernels at the default
tile setting of 32 for tiled multiplication. One warmup preceded five
repetitions. All times below are medians in milliseconds from JSON.

| N | Naive kernel | Tiled kernel | Kernel speedup | Naive CPU total | Best CPU total | Naive GPU total | Tiled GPU total | Best CPU / tiled GPU |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 128 | 0.0701 | 0.0265 | 2.650× | 4.821 | 1.278 | 0.890 | 0.830 | 1.54× |
| 256 | 0.2170 | 0.1533 | 1.415× | 67.236 | 6.785 | 2.387 | 2.341 | 2.90× |
| 512 | 1.2330 | 1.2380 | 0.996× | 348.436 | 64.072 | 9.852 | 9.149 | 7.00× |
| 1024 | 23.2200 | 11.8885 | 1.953× | 7218.855 | 424.139 | 57.481 | 47.820 | 8.87× |

SSE2 was the fastest CPU variant at all four sizes. At 512 the two GPU
kernel medians were nearly equal. At 1024 tiling improved kernel time by
1.95× and end-to-end time by 1.20× relative to naive OpenCL. The 32 × 32
kernel delivered 180.83 GFLOPS at 1024.

The [kernel chart](../benchmarks/plots/phase5_gpu_kernel_time.png) and
[speedup chart](../benchmarks/plots/phase5_gpu_kernel_speedup.png) use
medians. The [end-to-end chart](../benchmarks/plots/phase5_end_to_end_cpu_gpu.png)
uses means for CSV compatibility. The [throughput chart](../benchmarks/plots/phase5_gflops_scaling.png)
uses mean CPU computation or GPU kernel time. Total time also includes
input generation, so kernel improvements can shrink or disappear.

### Work-group size and reuse

Independent `phase5_tile_*` runs used two warmups and nine repetitions at
512, one and five at 1024. The [tile comparison](../benchmarks/plots/phase5_gpu_tile_comparison.png)
shows median kernel milliseconds. The last column is a separate tile-16
size sweep with one warmup and five repetitions.

| N | 8 × 8 | 16 × 16 | 32 × 32 | Tile 16 size sweep |
| ---: | ---: | ---: | ---: | ---: |
| 128 | — | — | — | 0.0211 |
| 256 | — | — | — | 0.1261 |
| 512 | 0.9405 | 0.8662 | 1.2484 | 1.0365 |
| 1024 | 9.5988 | 7.2902 | 10.8302 | 7.4028 |

Tile 16 had the lowest median at both sizes in the dedicated sweep.
Naive kernel medians at 1024 varied from 12.510 to 23.220 ms across all
reports. The dedicated tile-32 run measured 1.27? over its own naive
baseline, compared with 1.95? in the size sweep. Treat the rankings as
observations on this laptop.

At 512 the bounded tuner also chose 16, with a 0.953 ms median and
185.36 ms spent testing candidates. A 32 × 32 group uses 1024 work-items,
the reported device limit, and 8192 bytes of dynamic local storage. Its
extra input reuse comes with more lanes synchronizing per barrier. The
measurements do not isolate the effects of occupancy or memory bandwidth.

At 512 with tile 16, enabling reuse reduced mean host operation time from
3.413 to 3.262 ms, while median end-to-end time rose from 10.062 to
10.614 ms. These separate runs used two warmups and nine repetitions.
Allocation savings did not translate into a consistent total-time win.
Fresh writes, reads and input generation still occur. System load and
clock variation were uncontrolled. No significance test was performed.

### Transfer and validation checks

At 1024 (tile 32), mean device events took 1.426 ms for writes, 11.875 ms
for the kernel and 0.323 ms for the read. The mean host operation took
19.162 ms. The remaining 5.54 ms includes host work and waiting outside
device execution. The total with input generation is sampled separately.

The [operation breakdown](../benchmarks/plots/phase5_gpu_overhead_breakdown.png)
stacks mean event durations against the host operation time. For an N by N
case, effective write and read rates use 8N² and 4N² logical bytes respectively
divided by their event durations. Shared system memory makes these API-level
rates unsuitable as estimates of PCIe bandwidth.

All 136 algorithm rows passed at absolute tolerance 1e-5 and relative
tolerance 1e-4. The [maximum absolute error](../benchmarks/plots/phase5_numerical_error.png)
against the naive CPU reference was 1.90735e-5. The combined tolerance
allows larger absolute error at larger reference magnitudes. Every exported
tiled result also matched naive OpenCL with zero maximum absolute difference.

### Reproduction

From a configured MSVC Release tree, reconfigure at the measured commit to
refresh Git metadata. This example writes to an ignored folder.

```powershell
. ./scripts/Enter-VSDevShell.ps1
cmake -S . -B build/msvc-x64-release
cmake --build build/msvc-x64-release
$exe = './build/msvc-x64-release/gpuforge.exe'
& $exe benchmark --workload matmul --algorithm all --size 512 --tile-size 32 --threads 1 --seed 5489 --warmups 1 --repetitions 5 --format both --output build/phase5_cpu_size_512
$files = (Get-ChildItem benchmarks/data/phase5_*.csv).FullName
python benchmarks/scripts/plot_results.py $files --output-dir build/phase5-plots
```

Vary size and tile as above, including 128 and 256 at tile 16 for the
`phase5_opencl_size_*` series. Use `--reuse-buffers on` or `off` for the
paired reuse experiment. Use `--tune-workgroup` at 512 with the default
tile, one warmup and five repetitions. Tuning selects by kernel median.
Only the selected candidate is exported.
