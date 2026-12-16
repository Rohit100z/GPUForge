# Résumé options for a software engineering internship

**GPUForge | C++17, OpenCL, OpenMP, SSE2, CMake, GoogleTest, GitHub Actions**

[GitHub](https://github.com/Rohit100z/GPUForge) · [Demo](https://gpuforge-dashboard.vercel.app/)

Use two or three bullets that reflect your contribution. For a GPU role, lead with the kernel change. For a systems role, lead with the CPU implementation or profiling fix.

- Implemented local-memory tiling in OpenCL, reducing median 1024 × 1024 matrix kernel time from 23.22 ms to 11.89 ms on Intel Arc (1.95× over naive OpenCL).
- Benchmarked nine CPU and OpenCL workloads in C++17, measuring a 3.66× end-to-end speedup for tiled 512 × 512 matrix multiplication on Intel Arc over four-thread OpenMP.
- Developed row-parallel, cache-blocked and SSE2 matrix multiplication variants with scalar tail handling and deterministic floating-point validation.
- Implemented multi-pass GPU reductions for sum and dot product using workgroup-local memory, zero-padded lanes and alternating scratch buffers.
- Corrected OpenCL event profiling to measure command execution separately from queue delay and revalidated 136 Phase 5 result rows.
- Automated Windows and Linux builds, sanitizer checks and extracted-package smoke tests with CMake, CPack and GitHub Actions, shipping two native archives with SHA256 checksums.
- Built a React and TypeScript dashboard for 262 recorded rows across 47 report pairs, with local file validation and six interactive execution models.

## Evidence to keep with your application

| Claim | Evidence |
| --- | --- |
| 1.95× | [Phase 5 size run](../../benchmarks/data/phase5_cpu_size_1024.json), tile 32, kernel medians |
| 3.66× | [Phase 6 comparison](../../benchmarks/data/phase6_matmul.json), tile 16, total medians |
| Validation and profiling | [Measurement notes](../BENCHMARKING.md) and [kernel tests](../../tests/unit/opencl_backend_test.cpp) |
| Shipping and UI | [Release](https://github.com/Rohit100z/GPUForge/releases/tag/v1.0.0) and [manifest builder](../../dashboard/scripts/data.ts) |

Keep the hardware and comparison basis beside each number. Leave AMD hardware, HIP and ROCm out of the implementation stack. Never combine the two ratios into a single speedup.
