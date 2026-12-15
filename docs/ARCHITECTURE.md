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
