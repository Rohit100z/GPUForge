# Explaining GPUForge in an AMD interview

## Set the scope in the first answer

“I worked on C++17 and OpenCL, and my measurements came from Intel Arc integrated graphics. I can explain the work division, memory reuse and measurement decisions, then describe how I would validate them on a specific AMD target. I haven't run those AMD experiments.”

GPUForge contains no HIP backend, ROCm measurements, AMD-specific assembly or hardware-counter captures. Its CPU intrinsics are x86 SSE2-gated code. The verified host was an Intel Core Ultra 7 155H. OpenCL portability depends on the runtime, device and kernel limits. Do not infer tested compatibility from a shared API.

## Learn the vocabulary by translating one kernel

Start with [matmul_tiled.cl](../../kernels/opencl/matmul_tiled.cl). Point at each identifier as you translate. These are conceptual correspondences for discussion.

| GPUForge OpenCL | HIP analogy | Question to answer |
| --- | --- | --- |
| NDRange | Grid of thread blocks | How many outputs are padded? |
| Workgroup | Block | Which lanes can share scratch space and synchronize? |
| Work-item | Thread | Who owns one output accumulator? |
| `get_local_id(0)` | `threadIdx.x` | Which direction varies along a row? |
| `get_global_id(0)` | `blockIdx.x * blockDim.x + threadIdx.x` | Why does column indexing favor neighboring reads? |
| `__local` tile arguments | Block shared memory, commonly backed by LDS on AMD | How many bytes per block must fit? |
| Group barrier with local fence | `__syncthreads()` for this use | Which dependencies must every thread respect? |
| Queue and command events | Stream and HIP events | Which operations are ordered and what do timestamps include? |

HIP is a C++ programming interface and runtime for heterogeneous execution. ROCm is AMD's broader software stack, including compilers, runtimes, libraries and performance tools. A HIP kernel uses an explicit grid and block launch. One cannot obtain a tested HIP implementation merely by renaming IDs. Read AMD's [HIP programming model](https://rocm.docs.amd.com/projects/HIP/en/latest/understand/programming_model.html) and [ROCm documentation](https://rocm.docs.amd.com/en/latest/).

## Reason from hardware to symptoms

**RDNA and CDNA.** RDNA emphasizes graphics and interactive workloads and also supports general compute. CDNA emphasizes compute throughput for scientific and machine-learning workloads. Different generations have different instruction sets, caches and resource limits. A conventional FP32 loop does not establish use of dedicated matrix instructions. Ask for the actual GPU model, compiler and precision before making a claim. See AMD's [hardware implementation guide](https://rocm.docs.amd.com/projects/HIP/en/latest/understand/hardware_implementation.html).

**Compute unit (CU).** Think of a CU as a set of execution resources that schedules waves and has finite register and local storage. Multiple groups may reside concurrently subject to limits. A CU is distinct from a CPU core, an OpenCL workgroup or a single SIMD lane. Intel's reported 128 OpenCL compute units cannot predict the speed of an AMD device with a similar count.

**Wavefront.** Hardware runs sets of lanes under a common instruction stream with masks for inactive lanes. A workgroup can contain several waves. AMD CDNA commonly uses wave64. RDNA commonly uses wave32 and can support wave64 depending on target and compilation. Verify the target's supported behavior. HIP uses the term warp and exposes `warpSize`. Avoid a hardcoded width. See [AMD hardware features](https://rocm.docs.amd.com/projects/HIP/en/latest/reference/hardware_features.html).

**Local Data Share (LDS).** On-chip storage lets lanes in a block exchange data. The OpenCL qualifier `__local` means shared within the workgroup. A thread-private variable is a different concept. Bank conflicts can serialize accesses to different addresses. Multiple readers of one address can behave differently. Banks, access width and layout depend on the architecture. Investigate stride and broadcasts before suggesting padding.

**Occupancy.** Resident waves relative to the hardware limit describe an opportunity to cover stalls. Registers per thread, LDS per group and group-size granularity can constrain residency. Higher occupancy can coexist with lower throughput if it requires spills or less reuse. No occupancy measurements exist in the GPUForge reports.

### A whiteboard exercise

For square FP32 tiles, each block stages A and B, each with T² floats. Ignore implementation overhead for this calculation.

| Tile side | Threads | Two tiles | Waves at 32 lanes | Waves at 64 lanes |
| ---: | ---: | ---: | ---: | ---: |
| 8 | 64 | 512 B | 2 | 1 |
| 16 | 256 | 2,048 B | 8 | 4 |
| 32 | 1,024 | 8,192 B | 32 | 16 |

These are arithmetic counts if the block is legal. They are not measured occupancy. A 16-square group needs two synchronization points per inner tile even on a wave64 target. A wave-level primitive alone cannot synchronize four distinct waves.

**Follow-up. Would a 32-wide wave read one complete row of a 16-square tile?** At unit x stride, a linear sequence of 32 local IDs covers two rows of 16. The corresponding input addresses depend on the leading dimension and phase. Draw those addresses before claiming a transaction count.

## Design a credible evaluation on AMD hardware

This is a thought exercise for the interview. Phase 10 remains deferred.

1. Identify the target, memory topology, driver, OS and supported software stack. Check whether a suitable OpenCL runtime is present. Record what the selector chose, especially on multi-GPU machines.
2. Start with known CPU results, a rectangular edge case and one irregular reduction. Verify tolerances, padding and the device identity. Never carry an Intel tile winner directly into an AMD conclusion.
3. For a hypothetical HIP backend, preserve the CLI and report contracts. Map handles to scoped owners, put dependent passes on one stream and measure execution with event pairs on that stream. Record initialization and host total separately. Keep the backend identity distinct in exports.
4. Control data placement, compiler options, dimensions and clock conditions. Compare naive and tiled implementations at matched boundaries. Include an optimized CPU baseline and, where supported, an optimized library such as rocBLAS as a separate comparison with compatible data layout and precision.
5. Profile memory transactions, LDS conflict behavior, active waves and register usage with supported tools. Change one thing at a time. Compare end-to-end latency after each change. State what result would disprove your hypothesis.

## Practice under challenge

**“Why would AMD care about a project tested on Intel?”** The implementation shows how I partition work, synchronize safely, validate output and separate evidence from hypotheses. My first AMD task would be to establish a correct baseline and gather target-specific evidence.

**“Does your GPU speedup predict what happens on a discrete Radeon?”** No. The host and GPU in the recorded runs share physical memory. A discrete device can add interconnect traffic and different resource limits. Repeating both resident-input and transfer-inclusive cases would separate those effects.

**“Which part would you debug first if a port hangs?”** Reproduce with one partial block, check launch and synchronization errors, then trace barrier participation. A guard before a barrier can strand threads. Check memory ownership and lifetime before interpreting a performance trace.

**“Which evidence would you show?”** Bring [one matched report](../../benchmarks/data/phase6_matmul.json), the [tiled source](../../kernels/opencl/matmul_tiled.cl), [tests](../../tests/unit/opencl_backend_test.cpp) and the [profiling correction](https://github.com/Rohit100z/GPUForge/commit/0c30fc8). For advice on actual decisions, use the [technical highlights](../portfolio/TECHNICAL_HIGHLIGHTS.md).
