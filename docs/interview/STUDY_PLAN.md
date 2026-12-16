# Seven days to defend GPUForge independently

Budget 75–100 minutes per day plus unattended build time. Use a checkout, terminal, notebook, timer and voice recorder. Disable code completion and chat assistance. Work from memory for the first five minutes. Use the repository and primary references to correct yourself afterward. Keep practice data in an ignored build folder. Do not alter published evidence.

Use the [question bank](INTERVIEW_QUESTIONS.md) throughout. For each assigned range, pick three questions at random. Hide the answers, respond aloud, then grade each answer out of three. Give one point each for a correct mechanism, a concrete source or measurement and a limitation or test. Repeat any answer below two the next morning.

## Day 1 · Follow one command

**Read, 20 min.** [Overview](../portfolio/PROJECT_OVERVIEW.md), [guide sections 1–3](CODEBASE_GUIDE.md), [main](../../src/main.cpp) and `run_benchmark_command` in [application.cpp](../../src/core/application.cpp).

**Do, 45 min.** Build Release using the guide or extract the [published CLI](https://github.com/Rohit100z/GPUForge/releases/tag/v1.0.0). Run `--version`, `info` and `list-workloads`. Run the [small demo](../portfolio/PROJECT_DEMO.md). Predict the output rows before opening the JSON. Try `benchmark --workload matmul --threads 0` and inspect the exit status with `$LASTEXITCODE` in PowerShell or `echo $?` in a POSIX shell.

**Recall, 15 min.** Draw the CLI-to-report path and answer Q1–9 and Q28–36 by sampling. Mock prompt — “Why did a request for one optimized algorithm produce two rows?”

**Pass when** you can find the option parser, reference, validator and writer unaided and explain which parts run in the browser.

## Day 2 · Own the memory

**Read, 20 min.** [Matrix](../../src/cpu/matrix.cpp), [CPU multiplication](../../src/cpu/matrix_multiplication.cpp) and [matrix tests](../../tests/unit/matrix_test.cpp).

**Do, 40 min.** Multiply a 2 × 3 matrix by a 3 × 2 matrix on paper. Use A rows [1,2,3], [4,5,6] and B rows [1,0], [0,1], [1,1]. Verify C rows [4,5], [10,11]. Draw the B offsets for both loop orders. Explain which array must start at zero. In a debugger stop at `checked_element_count` and inspect a tiny allocation. Use a Debug build if optimized locals are unavailable.

**Recall, 15 min.** Sample Q10–18 and Q37–45. Mock prompt — “Could an index pair be invalid even if its flat offset fits?”

**Pass when** you can sketch the vector owner, a borrowed pointer, copy assignment and a moved-from object, then explain a failure before allocation.

## Day 3 · Defend CPU parallelism

**Read, 20 min.** Find `ThreadJoiner`, `multiply_parallel`, `multiply_openmp` and `multiply_simd` in [matrix multiplication](../../src/cpu/matrix_multiplication.cpp). Compare `cpu::execute` in [workload.cpp](../../src/cpu/workload.cpp).

**Do, 45 min.** Assign ten rows to three workers, then seven columns to four-wide SIMD. Run `ctest --test-dir build/release -R "MatrixMultiplicationTest|WorkloadCpu" --output-on-failure --no-tests=error` from the checkout. Contrast the lifetime of a standard thread with a future. On paper, introduce an overlapping row and explain what a race would look like. Leave source unchanged.

**Recall, 15 min.** Sample Q19–27, Q46–54 and Q77–81. Mock prompt — “Why can more workers make this program slower even if no two write the same element?”

**Pass when** you can explain scheduling, false sharing, a scalar tail and which CPU costs are timed.

## Day 4 · Walk one GPU tile and one reduction

**Read, 25 min.** [OpenCL runtime](../../src/gpu/opencl_backend.cpp), [tiled kernel](../../kernels/opencl/matmul_tiled.cl), [reductions](../../kernels/opencl/workloads.cl) and [guide sections 7–8](CODEBASE_GUIDE.md).

**Do, 45 min.** In the [lab](https://gpuforge-dashboard.vercel.app/#/lab?model=tiling), use side 5 and tile 2. Pause on an edge. Mark which lanes load, which synchronize and which store. Reduce [1,2,3,4,5,6] in groups of four on paper. If `list-backends` reports a GPU, try `benchmark --workload sum --size 17 --threads 4 --backend opencl`. Otherwise trace [the archived sum](../../benchmarks/data/phase6_sum.json). The lab is a teaching model.

**Recall, 15 min.** Sample Q55–63 and Q73–76. Mock prompt — “Why can a work-item that writes nothing still be required?”

**Pass when** you can draw both barriers, explain a cross-group dependency and locate the function that converts event timestamps.

## Day 5 · Cross-examine the measurements

**Read, 20 min.** [Performance analysis](PERFORMANCE_ANALYSIS.md), [benchmark runner](../../src/benchmark/benchmark.cpp), [statistics](../../src/benchmark/statistics.cpp) and [validation](../../src/benchmark/numerical_validation.cpp).

**Do, 40 min.** Without using a chart, find the matching rows and divide the medians for 512 and 1024. Write the metric and baseline beside each. Run the guide's Python verification block afterward. Compare the vector-add totals and the tile-16 sweep. Explain why adding medians is unsound.

**Recall, 20 min.** Sample Q64–72 and Q91–99. Mock prompt — “An interviewer divides 33.4352 by 1.150833. What is wrong with presenting that as end-to-end speedup?”

**Pass when** you reproduce 3.66×, 1.95× and 1.20× and can name a CPU win and a measurement you would repeat.

## Day 6 · Debug and ship

**Read, 25 min.** [Dashboard data parsing](../../dashboard/src/data.ts), [CI](../../.github/workflows/ci.yml), [release automation](../../.github/workflows/release.yml), [version preflight](../../scripts/check-release-version.cmake) and [AMD concepts](AMD_RELEVANCE.md).

**Do, 45 min.** Follow [dashboard setup](../DASHBOARD.md). Run manifest validation and unit tests. Import your practice JSON, filter to the parallel row and inspect validation. Try an invalid copy containing only `{}`. Run `ctest --test-dir build/release -R "release.version" --output-on-failure --no-tests=error`. Read `git show 0c30fc8 -- src/gpu/opencl_backend.cpp` and explain why the old selector values could still produce positive durations.

**Recall, 20 min.** Sample Q82–90 and Q100–108. Mock prompt — “How would you verify a HIP port on an unfamiliar AMD device?”

**Pass when** you can explain the release failure and fix, distinguish a GPU skip from a pass and map a 256-thread group to both hypothetical wave widths.

## Day 7 · Closed-book mock interview

1. **10 min.** Record the two-minute [demo](../portfolio/PROJECT_DEMO.md) from memory, listen once and remove unsupported claims.
2. **15 min.** Give the five-minute demo. Repeat it offline with screenshots and saved reports. Use the [release page](https://github.com/Rohit100z/GPUForge/releases/tag/v1.0.0) for binaries.
3. **20 min.** Draw the system from a blank page. Write pseudocode for i-k-j, a padded tile and a partial reduction. Identify each owner and synchronization point.
4. **25 min.** Answer three random questions per level with no notes. Add the follow-ups “What would falsify that explanation?” and “What evidence is still missing?”
5. **15 min.** Choose two [résumé bullets](../portfolio/RESUME_BULLETS.md). Locate the supporting code or report for each. Explain what you implemented, what assistance you used, what you verified and what you would improve.

**Readiness check.** Aim for 22/27 or better with no zero on any question. This is a practice target. Repeat any session where you confused kernel and total time, claimed AMD testing or could not reproduce a number. Your final artifact is a one-page personal sheet with two source paths, two formulas, one failed optimization, one debugging story and one hardware limitation. Put it away before the final rehearsal.
