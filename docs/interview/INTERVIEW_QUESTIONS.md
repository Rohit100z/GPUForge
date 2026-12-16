# GPUForge interview bank

108 questions in three rounds. Use a folded sheet or hide the answer below each bold line. Answer aloud first, then check. A strong answer gives a mechanism, a project example and a limit. For a difficult follow-up, change one assumption and say how you would test it.

| Round | Questions | Target |
| --- | --- | --- |
| Beginner | 1–36 | Explain terms and locate the relevant code in 30 seconds. |
| Intermediate | 37–72 | Trace a small input or failure and defend a design in a minute. |
| Advanced | 73–108 | Handle a challenge, identify missing evidence and propose a controlled test in two minutes. |

The [codebase guide](CODEBASE_GUIDE.md) connects the sections. All AMD-specific questions are conceptual. No AMD benchmark or HIP implementation is claimed.

## Beginner · Explain what runs

### Project boundaries and the CLI

Read [main](../../src/main.cpp) and [application.cpp](../../src/core/application.cpp).

**1. What problem does GPUForge solve?**

It compares validated CPU and GPU implementations under explicit timing boundaries. Matrix multiplication and vector addition illustrate why the best device depends on work per byte.

**2. What actually runs on the visitor's machine?**

A browser renders records and educational models. A user must run the native CLI separately to measure their own machine.

**3. Which nine workloads ship?**

Matrix multiplication, vector add, vector multiply, dot product, sum, transpose, RGB grayscale, box blur and Sobel. The first has several algorithm variants.

**4. Why separate main from run_application?**

The entry point supplies arguments and streams. Tests can call the latter with controlled output streams without spawning a process.

**5. Where does a benchmark request split?**

`run_benchmark_command` calls `run_benchmark` for matrices and `run_workload` for the other eight workloads. Each produces a report.

**6. What does a backend select compared with an algorithm?**

The backend describes an execution facility such as OpenCL. An algorithm chooses a strategy such as naive or tiled multiplication within a supported path.

**7. Why does a parallel-only matrix command print a naive row?**

`run_benchmark` inserts the serial baseline. It supplies both a reference for correctness and a measured CPU comparison.

**8. What should a script check after an explicit GPU request?**

Inspect the exit code, availability, execution mode and validation. A missing device can return 3. An unsupported option can return 2.

**9. Does the presence of a JSON file prove a successful run?**

No. The application may export a report before returning a validation error. Read per-row status as well as the process exit code.

### C++ and memory

Inspect [matrix.cpp](../../src/cpu/matrix.cpp) and [matrix.hpp](../../include/gpuforge/cpu/matrix.hpp).

**10. Why store a matrix in one vector?**

It owns a contiguous allocation, supports flat indexing and exposes a range suitable for device writes. A vector of rows would require handling multiple allocations.

**11. Where is element (2,3) in a matrix with five columns?**

At zero-based offset 2 × 5 + 3 = 13, assuming at least three rows. At four bytes per float that is 52 bytes from the start.

**12. Why check both coordinates before flattening?**

In a three-column matrix, (0,3) aliases (1,0). A range check on the flattened offset alone misses the error.

**13. What is the difference between a matrix and its data pointer?**

The matrix owns storage and shape. A borrowed pointer has no ownership or extent information. Destruction or reallocation can invalidate it.

**14. Why accept operands by const reference?**

Avoid copying both arrays and disallow mutation through that reference. Workers still need a lifetime guarantee and protection from other writers.

**15. How does the project use RAII?**

A vector releases matrix storage, a lock guard unlocks the execution mutex and scoped OpenCL handles release resources on exit, including exception paths.

**16. What does moving a Matrix do?**

The custom move transfers vector storage and dimensions and resets the source to an empty shape. The source remains usable under that class contract.

**17. Why check the element product before allocation?**

Unsigned multiplication can wrap. `checked_element_count` compares against a division bound first, then checks vector capacity.

**18. Can zero dimensions be valid?**

Yes in matrix library operations, including a zero-inner product. The benchmark rejects zero dimensions to avoid reporting degenerate work.

### Parallel work and device basics

Read [CPU algorithms](../../src/cpu/matrix_multiplication.cpp) and [the naive kernel](../../kernels/opencl/matmul_naive.cl).

**19. What is an M × K by K × N multiply?**

Each of M × N output values is a length-K dot product. The left column count must equal the right row count.

**20. What changes in i-k-j?**

The innermost loop walks adjacent columns of B and C for one reused A value. The total order of arithmetic work remains MKN.

**21. What is a tile?**

A smaller block of the problem processed together for reuse. CPU blocking targets cache locality. GPU tiling explicitly stages data in workgroup-local arrays.

**22. Where does thread-level parallelism appear?**

Independent output rows are assigned to standard threads or scheduled by OpenMP. The other workload path divides flat positions among asynchronous tasks.

**23. What does SIMD mean in this program?**

A single packed operation updates four FP32 columns. This is data parallelism within a core and can be discussed separately from worker count.

**24. What is an OpenCL platform?**

A runtime implementation that exposes devices. GPUForge walks platforms and requests GPU devices through the loader.

**25. What are a context and a queue?**

The context associates device resources. The profiling-enabled queue orders commands such as writes, launches and reads.

**26. What is a work-item here?**

For matrix multiplication, one logical instance of the kernel accumulates a single output using its global row and column.

**27. What do work-items share in a tiled group?**

Two local operand tiles and synchronization points. Each work-item owns its private sum.

### Evidence and delivery

Use [workload conventions](../WORKLOADS.md) and [the source reports](../../benchmarks/data).

**28. Why use a seed?**

It reconstructs comparable inputs. It cannot reproduce OS scheduling, GPU clocks or every floating-point result across devices.

**29. Why validate before timing?**

A wrong implementation might skip work and appear fast. A checked candidate must pass before its timing contributes to a comparison.

**30. Why warm up?**

Exercise setup and initial execution before steady-state samples. Cold-start cost needs a separate experiment.

**31. How is speedup computed?**

Divide a valid baseline duration by a positive candidate duration with the same scope and statistic. Ratios below one mean a slower candidate.

**32. What does 3.66× mean?**

In the 512-square Phase 6 matrix report the four-thread OpenMP total median was 33.4352 ms and the tile-16 Intel Arc total was 9.1333 ms.

**33. What does 1.95× mean?**

At 1024-square in the Phase 5 size run, tile-32 kernel time was 11.888541 ms versus 23.22 ms for naive GPU. Both values are device medians.

**34. Which result challenges a GPU-first recommendation?**

Vector addition took 45.2557 ms total on GPU versus 29.1440 ms for four CPU workers despite faster device computation.

**35. Why export both JSON and CSV?**

JSON preserves nested timing and metadata. CSV is convenient for tabular analysis. The manifest builder checks paired reports before publishing dashboard data.

**36. What proves the public packages belong to a specific version?**

Trace the published tag to the commit, check the workflow and archive names and verify the extracted CLI version. SHA256 additionally checks downloaded bytes against a trusted digest.

## Intermediate · Trace a failure or defend a choice

### C++, operating systems and parallelism

Use [matrix multiplication](../../src/cpu/matrix_multiplication.cpp) and [workload.cpp](../../src/cpu/workload.cpp).

**37. How does copy assignment protect the destination on allocation failure?**

It constructs a temporary copy first and then moves it into the destination. Failure while copying leaves the destination unchanged.

**38. Why is a noexcept move useful for handles?**

An owning object can transfer a handle without throwing or duplicating ownership. A vector can relocate such objects during growth, including the event owners in reduction passes.

**39. How are ten rows divided among three CPU workers?**

The quotient is three and the remainder one. The first worker gets four rows and the others get three, starting at offsets 0, 4 and 7.

**40. Why capture row boundaries by value?**

The submitting loop advances them immediately. A reference capture could let workers observe new bounds or a dangling local, resulting in missing or overlapping rows.

**41. What if creating the third std::thread throws?**

`ThreadJoiner` joins already-started workers during unwinding. Destroying a still-joinable standard thread would terminate the process.

**42. Why can asynchronous range workers capture by reference?**

The caller keeps inputs, result and lambda state alive while collecting futures. Returning a future that outlived these locals would invalidate the reasoning.

**43. What does future::get buy over a detached thread?**

It waits for completion and retrieves the double partial or rethrows a stored exception. Detached workers could outlive their output buffer.

**44. Why might 22 logical processors fail to give 22× speedup?**

Logical CPUs share execution and memory resources. System load, heterogeneous cores, worker startup, migration and serial work all limit scaling. The recorded count is metadata.

**45. How can disjoint rows still contend?**

The end of one row and start of the next can occupy one cache line. Concurrent writes can trigger ownership transfers despite no conflicting element accesses. This is a possible false-sharing effect.

### CPU and GPU architecture

Trace [OpenCL host code](../../src/gpu/opencl_backend.cpp) with [the tiled kernel](../../kernels/opencl/matmul_tiled.cl).

**46. Why use static OpenMP scheduling for matmul?**

Rows have roughly equal dot-product counts. Static assignment limits scheduling overhead. Dynamic scheduling may help irregular work but should be benchmarked.

**47. How does SSE2 handle seven columns?**

Process four with packed operations, then three scalar columns. An unaligned load still needs four valid floats, so reading another full vector would be unsafe.

**48. Does a serial source loop guarantee scalar instructions?**

No. A Release compiler may auto-vectorize. The source strategy and emitted machine instructions are different evidence. Inspect optimization reports or assembly.

**49. Why might CPU tiling lose to i-k-j?**

Extra loop bounds and shorter inner loops can outweigh locality gains when the working set already fits well. Check vectorization and cache behavior before attributing the loss.

**50. Why can OpenCL discovery fail despite a successful build?**

The system loader, a vendor ICD or a usable GPU can be absent. Runtime symbol or context initialization can also fail. Start with `info` and `list-backends`.

**51. Which kernel strings must be edited for a matrix bug?**

Inspect the embedded versions in `ensure_naive_kernel` or `tiled_kernel` and keep standalone .cl counterparts consistent. The vector and workload sources feed a generated header instead.

**52. Why map dimension zero to columns?**

Adjacent x IDs target adjacent result columns and, for fixed inner k, adjacent B values. That favors contiguous memory transactions subject to layout and device behavior.

**53. Why use two local arrays?**

Each group needs one A block and one B block simultaneously. Every local output row consumes A entries and every column consumes B entries.

**54. What is the local storage requirement for T=16?**

Two 16 × 16 FP32 blocks require 2,048 bytes. The launch also needs 256 work-items within device and compiled-kernel limits.

### Edges, reductions and numerical behavior

Read [workloads.cl](../../kernels/opencl/workloads.cl) and [validation](../../src/benchmark/numerical_validation.cpp).

**55. How does a 5 × 5 output map to tile size two?**

Round both axes to six. Nine groups of four work-items cover 36 positions. Only 25 store. The other lanes still participate in the tile protocol.

**56. Why is there a second barrier inside the inner tile loop?**

It prevents an early lane from replacing local data for the next phase before all consumers finish the current phase.

**57. Why is an early return legal in naive matmul but risky in tiled matmul?**

The naive kernel has no group rendezvous. A tiled work-item may owe other lanes a load and must participate in the barriers.

**58. How is a six-element sum reduced with group size four?**

Groups form [1,2,3,4] and [5,6,0,0] for this example. The first pass emits 10 and 11. A second padded group yields 21.

**59. Why must the reduction multiplier switch off after the first dot pass?**

The first pass forms products of original vector elements. Later passes sum product subtotals. Multiplying again would change the operation.

**60. Why enforce a power-of-two group in reduce_values?**

Halving stride neatly covers all pairs with that size. Other sizes require different pairing logic. Inactive data lanes use zero and participate in synchronization.

**61. Why might CPU and GPU reductions differ?**

CPU partials use double, while device tree additions use FP32 in another order. Rounding error can accumulate differently even for correct programs.

**62. What error is allowed at expected value −2?**

With absolute 1e-5 and relative 1e-4, the limit is 0.00021. The sign is irrelevant because the comparison uses the expected magnitude.

**63. How do you test blur and Sobel without trusting either implementation?**

Use a constant field, where blur preserves the value and Sobel yields zero. Then hand-compute an asymmetric corner with replicated borders to detect flipped axes or incorrect edge handling.

### Measurement, dashboard and delivery

Consult [benchmark.cpp](../../src/benchmark/benchmark.cpp), [data.ts](../../dashboard/src/data.ts) and [CI](../../.github/workflows/ci.yml).

**64. Why use steady_clock?**

The harness measures elapsed host time and needs monotonic progress. Calendar time is for provenance. A monotonic clock still includes preemption.

**65. Which two OpenCL timestamps matter?**

Command START and END give device execution duration. The earlier queue-related selectors measured a different interval and invalidated those performance claims.

**66. Can you add median write, kernel and read times to recover the total?**

No. Medians need not add, host overhead is absent and the input-inclusive total is another invocation. Use matched intervals and label any residual.

**67. How is throughput different from latency?**

Latency describes elapsed time per invocation. `workload_rates` divides logical items or bytes by mean computation seconds. A high throughput at large N need not predict low latency at small N.

**68. Why is transpose GFLOPS missing?**

Transpose rearranges elements. Its natural metrics are time and logical bytes per second. Zero GFLOPS would misleadingly suggest measured arithmetic throughput.

**69. How can a valid upload produce no comparison?**

Two reports can have different dimensions, seeds, builds, hardware or validation status. `compatible` deliberately restricts pairing. A schema match alone is insufficient.

**70. Why check both report formats in CI?**

A field can drift in one writer. The manifest script compares selected normalized fields and recomputes the snapshot. It cannot certify every field or the physical origin of the run.

**71. What does GPU-less CI actually test?**

It covers builds, CPU execution, argument handling and unavailable paths. Explicit skips show device execution needs compatible hardware. OpenCL-enabled compilation alone does not exercise a GPU.

**72. Why check archive execution outside the source tree?**

Relative paths or missing runtime files may be hidden in a developer checkout. The package script extracts into a temporary directory and checks resources, version and CPU output.

## Advanced · Handle the follow-up

### Resource ownership and OS behavior

Inspect [OpenCLRuntime](../../src/gpu/opencl_backend.cpp), [CPU workers](../../src/cpu/matrix_multiplication.cpp) and [the harness](../../src/benchmark/benchmark.cpp).

**73. If the OpenCL queue is ordered, why keep the execution mutex?**

Queue ordering applies after enqueue. Another host thread could mutate arguments or reuse a shared buffer between setup and launch. The lock protects that compound operation.

**74. Could you simply remove the mutex to overlap independent benchmarks?**

No. Give concurrent callers independent argument state and non-overlapping storage, define dependencies and lifetimes, then measure real overlap. Also decide whether concurrent timings answer the intended benchmark question.

**75. What lifetime bug could follow unloading the ICD too early?**

Release pointers in event, buffer and program owners may refer to unloaded code. Keep the loader alive until all users have released their handles, including failure paths.

**76. What happens if a device appears after the first failed initialization?**

The function-local static initialization result is retained for that process. Recheck with a fresh process. A retry design would need synchronized teardown and clear invalidation semantics.

**77. Why does relaxed ordering suffice for the checksum sink?**

The atomic store makes consumption observable. It is not publishing a matrix to another consumer. Completion and memory visibility are established through joins, futures or completed device reads.

**78. How would you distinguish a page-fault effect from arithmetic cost?**

Compare first-touch and pre-touched buffers with identical math, record host page faults and exclude or label initialization. Output allocation is currently within CPU computation, so changing placement changes the contract.

**79. How could OS scheduling bias an apparent SIMD improvement?**

Frequency, competition, migration and thermal state may differ across sequential runs. Alternate variants, record policy and inspect distributions. Assembly confirms vector instructions but cannot explain all elapsed-time variance.

**80. Would a persistent pool be a fair replacement for per-call threads?**

It answers a service-style question if setup is amortized and documented. Report cold and warm costs and compare equivalent lifetimes. Include shutdown, exception propagation and tests for stale jobs.

**81. How could you parallelize one long dot product without a shared accumulator?**

Assign contiguous ranges, accumulate privately and merge partials in a defined order as `cpu::execute` does. Compare accuracy and synchronization cost against a lock or atomic per element.

### GPU execution and AMD transfer questions

Use [AMD relevance](AMD_RELEVANCE.md) and the [kernel implementation](../../kernels/opencl/matmul_tiled.cl). These answers are conceptual for AMD hardware.

**82. Does a 16 × 16 group fit inside one AMD wave?**

It contains 256 work-items. At width 32 it takes eight waves, at width 64 it takes four. These are logical counts, not occupancy measurements or evidence of an AMD run.

**83. Would wave-level synchronization replace both tiled barriers?**

No. Different waves of a workgroup can produce and consume the same local tile. A wave-local operation cannot by itself coordinate all participating waves.

**84. Why might 32-square tiles lose despite reusing more input values?**

A 1,024-lane group needs 8 KiB of tile storage, more synchronization participants and resources for many lanes. Resident groups could fall or padding could increase. Use counters to test these hypotheses.

**85. Can you calculate occupancy from the reported local-memory size alone?**

It supplies just one upper bound if the resource scope is known. Register allocation, maximum waves, group slots and compiler resources also matter. Device limits alone do not report runtime occupancy.

**86. How would you investigate a suspected LDS bank conflict?**

Draw per-lane addresses for one instruction and distinguish same-address broadcast from different addresses hitting a bank. Check target bank geometry and counters. Compare a padded layout while accounting for extra LDS.

**87. What changes when targeting RDNA versus CDNA?**

Start with the exact target, supported wave behavior, memory hierarchy and instruction capabilities. Repeat correctness and tile sweeps. Neither an AMD family name nor a similar CU count transfers Intel results.

**88. What is the minimum credible HIP port design?**

Preserve input generation, reference and reporting. Map groups to blocks, tiles to shared memory, queue dependencies to streams and device timing to HIP events. Add backend identity and tests before comparing numbers.

**89. What would fail if the reduction passes used an out-of-order queue without dependencies?**

The next pass could read partials before the previous writes complete. Chain events between inputs, passes and readback, and retain all referenced buffers until completion.

**90. Why not finish a multi-group reduction with a spin barrier inside one launch?**

Groups waiting for unscheduled peers could occupy all resident slots. The current separate in-order launches provide a portable completion boundary between passes.

### Quantitative challenges

Use the [raw evidence and arithmetic](PERFORMANCE_ANALYSIS.md). Answer with units, assumptions and an experiment that could falsify the explanation.

**91. How can a 1.95× kernel improvement produce only 1.20× overall?**

Only part of the total changes. Compare 23.22 to 11.888541 ms for kernels and 57.4806 to 47.82 ms for whole runs. Transfers, input preparation, host work and variability remain.

**92. Can you recover the exact optimized fraction from those ratios using Amdahl's law?**

Only with strong assumptions of a fixed unaffected cost and matched timing. The reports contain separate invocations and summary statistics. Use Amdahl as a hypothetical model, not an exact trace reconstruction.

**93. Is 3.66× equivalent to 366% less time?**

No. Remaining time is 9.1333 divided by 33.4352, about 27.3%. The observed reduction is about 72.7%.

**94. Why does 8.87× deserve less emphasis than the 3.66× comparison?**

The former uses a one-worker SSE2 baseline at another size and session. The latter compares against the fastest measured four-thread configuration in its report. Neither establishes a best possible CPU implementation.

**95. How would you improve the baseline beyond OpenMP?**

Include optimized BLAS and a combined threaded SIMD implementation. Align precision, layouts, thread controls and allocation boundaries. Separate compute-only from prepacking and end-to-end measurements.

**96. Derive the tile input-only intensity for T=16.**

One interior phase does 2T³ FLOPs for 8T² input bytes. T/4 equals 4 FLOPs per byte. This source-level model ignores output traffic, padding, local accesses and cache effects.

**97. Could effective bandwidth exceed physical DRAM bandwidth?**

A logical numerator can count data served by caches or repeatedly reused. Compare the measurement interval and byte definition to actual controller traffic before diagnosing an error.

**98. How would you decide whether tuning pays for itself?**

Divide search cost by a positive measured per-call saving under the same objective and conditions. Include expected reuse count. If latency does not improve, a kernel-only saving cannot justify a latency claim.

**99. Why could the sum result be less convincing than its tiny kernel time suggests?**

Total medians are 15.6075 and 14.7788 ms. The margin is small compared with the absolute times and there were only five samples. Collect independent sessions before claiming a stable advantage.

### Debugging, correctness and engineering judgment

Use [benchmark tests](../../tests/unit/benchmark_test.cpp), [release checks](../../scripts/check-release-version.cmake) and [dashboard tests](../../dashboard/tests/browser.spec.ts).

**100. The selector bug returned positive durations. Which test would have caught it?**

A test with distinct queued, submit, start and end values checking the exact selected pair, plus an independent comparison to Khronos definitions. A positivity test alone passes incorrect ordered timestamps.

**101. What can the injected computation timer prove?**

It checks host sampling and calculations under controlled times. It cannot exercise the vendor driver, validate OpenCL constants or establish cache behavior.

**102. How can the CPU oracle itself be wrong?**

The same indexing assumption or boundary policy could affect both paths. Use manually solved asymmetric cases, transpose twice, constant images, identity products and comparison to an independent library.

**103. Can a zero dot-product validation error prove stability?**

No. The seeded binary fractions are unusually friendly to FP32. Test cancellation, wide dynamic range, very long vectors and non-finite inputs with an independent higher-precision reference.

**104. Why can 1.90735e-5 maximum error pass a 1e-5 absolute tolerance?**

Each element gets an additional relative allowance based on reference magnitude. Compare the error and expected value at the same index. A report-wide maximum cannot establish the pointwise result alone.

**105. How could stale reusable buffers survive an ordinary validation test?**

Reusing identical seeded inputs can hide skipped rewrites. Alternate known different inputs, shrink and grow shapes, compare every output and verify reuse state. A capacity hit does not imply valid contents.

**106. Can the dashboard protect a speedup claim against a forged uploaded file?**

It validates structure and selected invariants but cannot authenticate submitted values. Prefer committed evidence, verify provenance independently and never let uploaded text execute as markup or spreadsheet formulas.

**107. Why did a successful native build once fail packaging?**

The intended v1.0.0 tag disagreed with CMake's former 0.1.0 version. The guard caught it. The later preflight checks metadata before compilation and a separate smoke test checks the extracted CLI.

**108. How do you prove which code is live when develop and main differ?**

Inspect the deployment's source links and Git SHA, then compare with the release tag and PR history. A dashboard fix on develop can pass CI while production still serves the earlier main revision.
