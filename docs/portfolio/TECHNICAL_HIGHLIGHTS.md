# Engineering decisions worth defending

Use one example per answer. Start with the constraint, point to code, show the observation and name one cost.

## Timing a queued command

A plausible number can describe the wrong interval. The dynamic OpenCL loader declares numeric constants locally. Earlier selectors measured queue delay. The [selector correction](https://github.com/Rohit100z/GPUForge/commit/0c30fc8) paired START with END. [OpenCLRuntime::event_ms](../../src/gpu/opencl_backend.cpp) checks API success and ordering and converts nanoseconds to milliseconds. The [dashboard parser](../../dashboard/src/data.ts) excludes suspect device intervals. A duration that is positive and plausible still needs semantic verification.

**Follow-up.** How would you catch this without a fixed speed threshold? Compare the numeric identifiers with vendor-independent headers in a dedicated compatibility test. Use synthetic, distinct queued, submit, start and end values. An ordering check alone cannot detect two wrong but ordered selectors. This is a proposed test.

## Making partial tiles safe

The [naive kernel](../../kernels/opencl/matmul_naive.cl) may return on an invalid output. The [tiled version](../../kernels/opencl/matmul_tiled.cl) needs the whole group at two barriers. Each lane conditionally loads one value per operand, substituting zero for invalid coordinates. Every lane computes and only valid outputs store. Extra work on the last tile buys support for rectangular inputs without a separate boundary kernel.

## Choosing the metric before the winner

The [tuner](../../src/benchmark/benchmark.cpp) considers supported 8, 16 and 32 tiles and ranks validated candidates by kernel median. At 1024 the dedicated tile-16 run had the shortest kernel of those trials. Tile 8 had the shortest observed total among the three separate runs. Timing variation prevents a general ranking. A latency-oriented application could tune its own end-to-end objective and amortize the search over repeated calls.

## Ownership and parallelism

[Matrix multiplication](../../src/cpu/matrix_multiplication.cpp) partitions output rows. The caller owns storage until all workers join. [Other CPU workloads](../../src/cpu/workload.cpp) use asynchronous ranges, local double partial sums and a final gather. Both avoid a shared floating-point update in the hot loop. Both pay worker management cost. A persistent pool would change the timing contract and add shutdown and exception-handling obligations.

## Keeping the optional GPU backend honest

The [runtime](../../src/gpu/opencl_backend.cpp) loads an ICD at runtime, caches programs and protects mutable kernel arguments and reusable buffers with a mutex. This simplifies deployment and lifetime management. It also serializes callers and leaves the loader responsible for accurate API declarations. A machine without a usable GPU can still test CPU functionality. An unavailable GPU row is excluded from speedups.

## Releasing what was tested

The first version-tag attempt exposed disagreement between the intended version and CMake's project version. The [preflight](../../scripts/check-release-version.cmake) compares CMake, CPack, frontend and lockfile metadata, plus a proposed tag when supplied. [Archive verification](../../scripts/verify-package.cmake) extracts outside the tree, checks contents and CLI version and runs CPU workloads. The [published build](https://github.com/Rohit100z/GPUForge/actions/runs/49795885100) passed both platforms. Integrity checks do not guarantee that every host has a compatible driver or runtime.

## Questions to invite

- What changes if the consumer of the next operation is also a GPU kernel?
- How could two correct implementations differ by more than an absolute tolerance alone?
- What evidence would distinguish cache effects from thread scheduling noise?

Use the [performance analysis](../interview/PERFORMANCE_ANALYSIS.md) for the supporting records and the [question bank](../interview/INTERVIEW_QUESTIONS.md) for follow-ups.
