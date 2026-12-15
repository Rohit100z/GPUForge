# OpenCL Integration

GPUForge uses the system OpenCL ICD loader for the optional GPU backend. The
backend has no build-time OpenCL SDK headers or import-library requirement:
Windows loads `OpenCL.dll`, and Linux loads `libOpenCL.so.1` or
`libOpenCL.so`. This keeps CPU-only builds possible and makes missing drivers
or devices a runtime condition rather than a build failure.

Set `GPUFORGE_ENABLE_OPENCL=ON` to enable dynamic runtime detection and
`GPUFORGE_ENABLE_OPENCL=OFF` to omit GPU execution. The source remains portable
and reports OpenCL as unavailable instead of substituting CPU execution.

## Detected environment

The verified Windows laptop exposes:

- Platform: `Intel(R) OpenCL Graphics`
- Platform vendor: Intel
- Platform/OpenCL version: OpenCL 3.0
- Device: `Intel(R) Arc(TM) Graphics`
- Driver: `32.0.101.8860`
- Compute units: 128
- Global memory: 7285956608 bytes
- Maximum allocation: 3642978304 bytes
- Local memory: 65536 bytes
- Maximum work-group size: 1024
- Maximum work-item dimensions: 3

These values were returned by the Intel runtime and are not estimates. They
describe one laptop only. The Arc iGPU shares system memory, so host/device
transfer measurements do not represent a discrete PCIe transfer.

## Resource ownership

The backend creates:

- A selected GPU device and platform.
- An OpenCL context.
- A profiling-enabled command queue.
- Device buffers.
- A compiled program and kernel.
- Profiling events.

Library, context, queue, program, kernel, buffer, and event handles use RAII
wrappers in `src/gpu/opencl_backend.cpp`. Buffers and kernel arguments are
released on normal and exceptional paths. Program build failures return the
OpenCL build log through `std::runtime_error`.

## Kernels

`kernels/opencl/vector_add.cl` verifies context setup, kernel compilation,
host/device transfers, NDRange execution, and result transfer. It includes a
global-size bounds check.

`kernels/opencl/matmul_naive.cl` maps row and column work-items to output
matrix elements. It supports rectangular matrices and has bounds checks for
non-divisible global sizes. The implementation is intentionally the naive GPU
kernel from Phase 4; tiled local-memory and advanced work-group tuning belong
to Phase 5.

Zero output dimensions and zero inner dimensions are handled in C++ without
launching an invalid kernel. Incompatible dimensions throw
`std::invalid_argument`.

## CLI

```powershell
gpuforge info
gpuforge list-backends
gpuforge benchmark --workload matmul --backend opencl --size 512
gpuforge benchmark --workload matmul --backend cpu --size 512
```

An explicit OpenCL backend request fails clearly when no compatible GPU runtime
is available. It does not silently run the CPU implementation.

## Timing boundaries

For OpenCL matrix operations:

- Host-to-device timing uses profiled buffer-write events.
- Kernel timing uses a monotonic clock around kernel enqueue plus queue
  synchronization; this is reported separately from host/device transfers.
- Device-to-host timing uses a profiled buffer-read event.
- End-to-end timing uses `std::chrono::steady_clock` and includes backend
  execution boundaries implemented around the complete operation.
- Initialization and program compilation are reported separately when the
  benchmark engine includes initialization metadata.

Warmups precede repetitions. Numerical validation runs before performance
results are published. Failures suppress GFLOPS and speedup for that result.

## Recorded Release benchmarks

The following actual Release measurements use MSVC 19.29.30159.0, seed 5489,
one warmup, five repetitions, and square float32 matrices:

| Size | Naive CPU mean | SSE2 SIMD CPU mean | OpenCL kernel mean | OpenCL end-to-end mean | Maximum absolute error |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 128 | 3.272 ms | 0.548 ms | 0.199 ms | 1.348 ms | 3.81e-6 |
| 256 | 34.627 ms | 4.618 ms | 1.380 ms | 2.746 ms | 6.68e-6 |
| 512 | 289.443 ms | 51.198 ms | 13.208 ms | 17.874 ms | 9.54e-6 |
| 1024 | 7371.256 ms | 297.775 ms | 103.713 ms | 114.911 ms | 1.91e-5 |

At 1024, the rechecked SSE2 SIMD CPU result was 297.775 ms in this run, not
the earlier Phase 3 laptop observation. The new naive/OpenCL run also used
different timing boundaries and system conditions. Therefore these values are
single-run observations, not a universal ranking.

CSV/JSON exports for these runs are under
`benchmarks/data/phase4_opencl_size_{128,256,512,1024}` and
`benchmarks/data/phase4_simd_size_{128,256,512,1024}`. Representative plots
are in `benchmarks/plots/phase4_cpu_vs_opencl_time.png` and
`benchmarks/plots/phase4_opencl_timing_boundaries.png`.

## Testing and limitations

OpenCL tests execute real GPU kernels when a GPU runtime/device is available.
When `GPUFORGE_ENABLE_OPENCL=OFF`, when no loader is present, or when no GPU
device is enumerated, four GPU-dependent tests are explicitly skipped. Hosted
CI must not assume a GPU.

The backend does not provide OpenCL 1.1-only compatibility guarantees beyond
the APIs implemented dynamically. Formal buffer reuse, kernel tiling, local
memory, and advanced work-group tuning are Phase 5 work.
