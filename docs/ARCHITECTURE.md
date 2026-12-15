# GPUForge Architecture

## Execution flow

CLI or future UI
-> Workload Manager
-> Execution Manager
-> CPU or GPU Backend
-> Benchmarking Engine
-> Numerical Validation
-> Results Exporter
-> Visualization Dashboard

## Core design principles

- CPU and GPU implementations remain separate.
- Interfaces allow new workloads and backends with minimal rewrites.
- OpenCL is an optional dependency.
- Numerical validation is independent of benchmark timing.
- Benchmark exports use a stable schema for the dashboard.
- Unnecessary inheritance and premature abstraction are avoided.

## Current implementation

The `gpuforge-core` library contains the CLI foundation and
`gpuforge::cpu::Matrix`, a C++17 row-major matrix backed by one contiguous
`std::vector<float>`. The matrix currently provides storage and checked element
access, plus naive `i-j-k`, cache-aware `i-k-j`, tiled, and standard-thread
matrix multiplication variants. Tiling accepts arbitrary positive sizes,
including partial edge tiles. The multithreaded variant partitions output rows
among workers, so each worker writes disjoint memory. Zero dimensions are valid
and produce an empty matrix; OpenMP, SIMD, and backend execution are not yet
implemented.
