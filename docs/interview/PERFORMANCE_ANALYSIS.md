# Defending two speedups and one loss

When asked “How much faster?” name the **workload, shape, baseline, metric, device and statistic** before the ratio. The two headline results come from different experiments.

## Evidence ledger

| Recorded Release comparison | Baseline median | Candidate median | Baseline ÷ candidate |
| --- | ---: | ---: | ---: |
| [512², Phase 6](../../benchmarks/data/phase6_matmul.json), end to end | OpenMP, four requested threads, 33.4352 ms | Intel Arc, tile 16, 9.1333 ms | **3.66×** |
| [1024², Phase 5 size run](../../benchmarks/data/phase5_cpu_size_1024.json), GPU kernel | Naive OpenCL, 23.2200 ms | Tiled OpenCL, tile 32, 11.888541 ms | **1.95×** |
| Same 1024² report, end to end | Naive OpenCL, 57.4806 ms | Tiled OpenCL, 47.8200 ms | **1.20×** |

Both reports record Windows, Core Ultra 7 155H, Intel Arc integrated graphics, MSVC 19.29 Release, seed 5489, one warmup, five repetitions and buffer reuse enabled. The driver and platform are documented in [OpenCL notes](../OPENCL.md). Phase 5 recorded commit `0be22de` and one requested CPU worker. Phase 6 used `605fd27` and four. Both identify the native program as 0.1.0. Shipping v1.0.0 later did not regenerate these measurements. No AMD machine was tested.

## Walk through the 512² claim

Open the JSON and locate `results` by `algorithm`. Among the CPU rows OpenMP has the lowest end-to-end median. The standard-thread implementation took 35.1729 ms. The tested SIMD row took 66.086 ms. The SIMD variant does not combine four worker threads with vectorization.

```text
33.4352 / 9.1333 = 3.6608...
1 - 9.1333 / 33.4352 ≈ 72.7% less elapsed time
```

The tiled kernel alone took 1.150833 ms. Using it as the denominator against 33.4352 would omit part of the GPU job. Total samples range from 32.4667 to 35.4453 ms for OpenMP and 8.1161 to 11.7483 ms for tiled GPU. Five samples support a description of this run. They cannot characterize all laptop power states, sizes, CPU libraries or GPU families.

**Challenge. Was the CPU baseline strong enough?** It is the fastest CPU total among the implementations tested in that report. There was no tuned BLAS comparison, systematic affinity study or combined threaded SIMD microkernel. A follow-up would include those controls and test a range of physical and logical worker counts. The earlier 8.87× figure at 1024² used a one-worker SSE2 baseline. Keep it distinct from the OpenMP comparison.

## Explain the 1024² result

The naive kernel performs a length-K dot product for each output. An interior T × T group in the tiled version cooperatively loads two T × T blocks per phase. A loaded A value contributes to as many as T columns, and B to T rows. Threads synchronize twice per phase. The extra coordination pays off only when enough useful work benefits from reuse.

**A model, not measured traffic.** Counting one multiply and add as two FLOPs, an interior phase performs 2T³ FLOPs for 8T² input bytes. Input-only intensity is T/4 FLOPs per byte, or 4 at tile 16 and 8 at tile 32. This excludes final stores, local accesses, edge padding and hardware cache effects. A naive source-level model gives two FLOPs per eight input bytes. Do not turn that difference into an assumed DRAM traffic ratio.

For the 1024² tile-32 run the mean kernel time is 11.8754576 ms. The conventional throughput estimate is `2 × 1024³ / (11.8754576 × 10⁶) ≈ 180.83 GFLOPS`. Rates use means. The 1.95× comparison uses medians. Check [statistics.cpp](../../src/benchmark/statistics.cpp) and [benchmark.cpp](../../src/benchmark/benchmark.cpp).

### Tile choice is an experiment

| Dedicated 1024² runs | Kernel median, ms | Total median, ms |
| --- | ---: | ---: |
| [8](../../benchmarks/data/phase5_tile_8_size_1024.json) | 9.598750 | 21.3668 |
| [16](../../benchmarks/data/phase5_tile_16_size_1024.json) | 7.290208 | 26.3349 |
| [32](../../benchmarks/data/phase5_tile_32_size_1024.json) | 10.830208 | 26.0771 |

Tile 16 won both dedicated kernel sweeps, including [512²](../BENCHMARKING.md#phase-5-gpu-optimization). The size series used 32. Even two nominally similar 1024² tile-32 records give different medians. Within the dedicated table the shortest total occurred at tile 8. The runs were separate and uncontrolled. Do not pair the fastest tiled value from one file with a slow naive result from another.

The [bounded tuner](../../benchmarks/data/phase5_tuning_size_512.json) selects by kernel median and exports the winner. Search time is a real cost. For a repeated workload, estimate break-even as search time divided by per-call savings against the actual default under the same conditions. If savings are non-positive, no positive call count repays that cost.

## Why the whole operation behaves differently

| Field | Interval | Useful question |
| --- | --- | --- |
| `computation`, CPU | Host execution on prepared inputs, including output allocation | What did the CPU algorithm cost? |
| `opencl_kernel` | START to END on the device, summed across reduction passes | How long did device computation execute? |
| `opencl_host_to_device` and `opencl_device_to_host` | Profiled writes and read | How long did the transfer commands execute? |
| `opencl_operation_end_to_end` | Host operation on prepared inputs including setup within that call, waiting and profiling | What did using the backend cost after initialization? |
| `end_to_end` | Separate host invocation with regenerated inputs and execution | What did this benchmark iteration cost the caller? |

Validation, warmups, reporting, consumption and initial compilation are outside the steady-state total. This total also excludes CLI process startup. The 1024² tile-32 **means** were about 1.426 ms writes, 11.875 ms kernel, 0.323 ms read and 19.162 ms host operation. Approximately 5.54 ms remains outside those device intervals. It includes host work and waiting. There is insufficient information to label it all dispatch latency. Subtracting independent medians does not reconstruct a chronological trace.

[Reuse off](../../benchmarks/data/phase5_reuse_off_size_512.json) versus [on](../../benchmarks/data/phase5_reuse_on_size_512.json) at 512² reduced the observed mean operation from 3.413 to 3.262 ms while the median total rose from 10.062 to 10.614 ms. Capacity reuse still requires data writes. The statistics and intervals differ. This is mixed evidence.

### CPU wins worth showing

| Phase 6 workload | Four-worker compute | GPU kernels | Four-worker total | GPU total |
| --- | ---: | ---: | ---: | ---: |
| [Vector add](../../benchmarks/data/phase6_vector-add.json) | 3.4890 | 1.424479 | 29.1440 | 45.2557 |
| [Sobel](../../benchmarks/data/phase6_sobel.json) | 2.4283 | 0.094062 | 6.8380 | 7.7017 |
| [Sum](../../benchmarks/data/phase6_sum.json) | 2.9418 | 0.133437 | 15.6075 | 14.7788 |

All values are median milliseconds. Vectors have 1,048,583 entries and the image is 513 × 769. The GPU compute median beat four-worker computation in all eight additional cases. Only sum also beat its total. Sum returns one float, although it incurs intermediate passes. Its small total advantage warrants repeated trials.

Vector addition does one FLOP per 12 logical FP32 bytes, roughly 0.083 FLOP/byte. It offers little reuse. An integrated GPU shares physical memory but writes, reads, buffer allocation and synchronization still have costs. Avoid inferring PCIe bandwidth. Sobel has neighbor reuse but also boundary checks, output traffic and a square root. Its useful rate is pixels per second. [Workload rates](../WORKLOADS.md) count logical payload, excluding repeated stencil loads and scratch traffic.

## Check the claims yourself

Run this Python from the repository root. It reads the saved reports without rewriting them.

```python
import json
from pathlib import Path

for name, base, field in [
    ("phase6_matmul", "openmp", "end_to_end"),
    ("phase5_cpu_size_1024", "opencl", "opencl_kernel"),
    ("phase5_cpu_size_1024", "opencl", "end_to_end"),
]:
    report = json.loads((Path("benchmarks/data") / (name + ".json")).read_text())
    rows = {r["algorithm"]: r for r in report["results"]}
    pair = [rows[base], rows["opencl_tiled"]]
    assert all(r["available"] and r["validation"]["status"] == "passed" for r in pair)
    x, y = [r["timing"][field]["median_ms"] for r in pair]
    print(name, field, x, y, round(x / y, 2))
```

The 136 Phase 5 and 32 Phase 6 rows passed. Maximum absolute errors were 1.90735e-5 and 9.53674e-6 respectively. An absolute tolerance of 1e-5 is combined with a relative term of 1e-4 times the reference magnitude. The largest absolute error alone cannot decide this test.

## Reproduce responsibly

1. Use the recorded revision, Release settings and matching hardware for a historical replication. A current checkout tests the procedure on current code. Record any difference. Build in a separate directory.
2. From the repository root with the Release CLI on PATH, use the commands below. Choose fresh ignored output names and keep the originals untouched.
3. Inspect actual device, driver, build configuration, seed, repetitions, requested workers, buffer reuse and validation before comparing. A missing GPU row is not a zero-duration trial.
4. For a stronger future study, rotate execution order, record thermal and power conditions, repeat independent sessions and retain raw samples. Test input-resident and transfer-inclusive cases separately. Avoid reporting confidence intervals invented from a single median.

```sh
gpuforge benchmark --workload matmul --algorithm all --size 512 --tile-size 16 --threads 4 --seed 5489 --warmups 1 --repetitions 5 --reuse-buffers on --format both --output build/practice512
gpuforge benchmark --workload matmul --algorithm all --size 1024 --tile-size 32 --threads 1 --seed 5489 --warmups 1 --repetitions 5 --reuse-buffers on --format both --output build/practice1024
```

The 1024² case includes an expensive serial reference. Use archived records for a short interview. Phase 4 GPU event fields and superseded Phase 5 records from `b16da4e` measured queue latency. Use corrected Phase 5 data at `0be22de`. See [historical notes](../BENCHMARKING.md) and the [reproduction commands for other workloads](../WORKLOADS.md).
