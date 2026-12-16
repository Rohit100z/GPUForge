# GPUForge Progress

## Current phase
Phase 11 preparation materials complete. Phases 0-9 complete. Phase 10 deferred.

## Current task
Portfolio and AMD software engineering interview preparation ready for review. Independent rehearsal remains a personal goal.

## Current branch
docs/portfolio-preparation

## Completed tasks
- Phase 11 audit branched from synchronized develop at 0f3acd7 (PR #13). Main, the production dashboard source links and the annotated v1.0.0 tag pointed to f108cb9. Verified both public binaries against the two SHA256 files and GitHub digests. Production still shows the earlier generic Downloads instructions.
- Added five [portfolio documents](docs/portfolio/PROJECT_OVERVIEW.md) in 7fd0e22, a source walkthrough and performance analysis in 0a269d9, and AMD concepts, 108 answered questions and a [seven-day plan](docs/interview/STUDY_PLAN.md) in 5775f2f. Commit 7d0ea24 added verified demo shortcuts and a warning about the serial baseline.
- Recomputed 3.66x from Phase 6 OpenMP and tiled Intel Arc total medians at 512 square. Recomputed 1.95x kernel and 1.20x total from the same Phase 5 tile-32 GPU size report at 1024 square. No AMD hardware, HIP backend or new performance claims.
- PRs #11 and #12 integrated the version fix. The [published v1.0.0 release](https://github.com/Rohit100z/GPUForge/releases/tag/v1.0.0) and annotated tag resolve to f108cb9. Both [native archive jobs](https://github.com/Rohit100z/GPUForge/actions/runs/49795885100) passed.
- Downloaded the Windows ZIP, Linux tar.gz and both SHA256 files anonymously. All four sizes and digests matched GitHub. Both checksums matched the named archives, which contain the expected CLI executables.
- Verified the [live dashboard](https://gpuforge-dashboard.vercel.app/), 47-report manifest and Downloads page at f108cb9. Replaced generic artifact directions with four direct release links in 1674e0c and avoided the CSP-blocked Zod probe in a1bbe5f. The published archives retain the earlier README warning. The current source README corrects it without changing any assets.
- Verified main CI 49791314778 on afeb1ca after PR #10. Both archive jobs in 49792147012 correctly rejected native 0.1.0 for v1.0.0. Fast-forwarded local develop and branched fix/release-version. Left the published tag unchanged.
- Aligned CMake and dashboard manifests in 112384e. Added preflight and two regression cases in cb4e4d9. Verified the [live dashboard](https://gpuforge-dashboard.vercel.app/) and 47-report manifest.
- Implemented paired report validation and the manifest in b1785a8 (47 pairs, 262 rows). Built nine views and six educational simulations in 825836a. Preserved raw reports and separated historical profiles from corrected results.
- Packaged the CLI in c2e160d. Added responsive tests and four screenshots in 0d8db42, Vercel configuration in 231674f and read-only CI archive jobs in 6999db1. All 14 jobs passed in [49736704913](https://github.com/Rohit100z/GPUForge/actions/runs/49736704913).
- Pinned deployed links to source revisions in e164d34. [CI 49785214262](https://github.com/Rohit100z/GPUForge/actions/runs/49785214262) passed 14/14. Added the local Git fallback and a browser regression test in 52cc48b. See [dashboard handoff](docs/DASHBOARD.md).
- Verified PR #8 merged at 7086d1e, post-merge CI 49730793589 passed. Pulled develop fast-forward only, removed merged feature/additional-workloads locally and remotely and created feature/dashboard.
- Published the measured data and charts in d2b44b8, corrected documentation encoding in fa70515, and verified schema 1-4 ingestion and matching Phase 6 CSV/JSON plots in 12ea5a7.
- Added nine benchmark smoke tests, sanitizer support, CMP0135 handling and pre-test discovery in ca02fac. Applied formatting and configured static analysis in ec19646.
- CI commit 7b75d14 replaced the deprecated MSVC action with native Visual Studio initialization and added OpenCL on/off coverage, analysis, sanitizers and production smoke artifacts. [Run 49729308416](https://github.com/Rohit100z/GPUForge/actions/runs/49729308416) passed all 11 jobs.
- Verified Phase 5 PR #7 merged at 67ea64f and post-merge run 49726851639 passed. Fast-forwarded develop, removed the merged performance branch locally and remotely, and branched feature/additional-workloads.
- Implemented eight portable CPU workloads (67dfdb2), profiled GPU equivalents (8c728ee) and CLI, validation and schema 4 integration (605fd27). Release passed 77/77 with Intel Arc.
- Measured one and four CPU workers against OpenCL. All 32 results passed across eight workloads and a 512-square matmul comparison. See docs/WORKLOADS.md.
- Fixed JSON-only plotting and mean/median labels in 82c1b9a. Updated architecture and OpenCL guidance in 92d71fe. Recorded 17 audited CSV/JSON pairs and seven inspected plots in d8ef0ef.
- All 136 Release rows passed. Maximum absolute error was 1.90735e-5 against CPU and zero for tiled versus naive GPU. Verified event sums against operation means, throughput, median ratios, and CSV/JSON agreement. Historical schema 1/2 checks covered 94 more records.
- Tile 16 won both dedicated sweeps. At 1024 the tile-32 size run gave 1.95x kernel and 1.20x total speedup over naive OpenCL, with 8.87x total speedup over one-worker SSE2. Separate runs varied. See [Phase 5 results](docs/BENCHMARKING.md#phase-5-gpu-optimization).
- Recovered Phase 5 on top of b16da4e with an empty index. Archived the original 17 report pairs, seven charts and logs under ignored build/phase5-original before replacing any output.
- Verified the pending selector fix against Khronos cl.h and committed 0c30fc8. Old event intervals measured queued-to-start latency. All Phase 5 GPU timings needed replacement.
- Committed 0be22de to compare CPU/GPU end-to-end medians consistently and preserve the selected tile's validation metrics. Added Codex handoff instructions in b57dbde.
- Pushed the feature branch. GitHub Actions run [49718539261](https://github.com/Rohit100z/GPUForge/actions/runs/49718539261) passed Windows/MSVC and Ubuntu/GCC Debug and Release on b57dbde.
- Phase 4 pull request #6 was merged into develop as a59c1be; post-merge CI run 49628826694 passed all four Windows/MSVC and Ubuntu/GCC Debug/Release jobs.
- Fast-forwarded local develop, verified feature/opencl-backend was fully merged, deleted the merged branch locally and remotely, and created perf/gpu-kernel-optimization.
- Implemented the portable OpenCL tiled matrix kernel with cooperative local-memory loads, edge bounds, and uniform workgroup barriers; retained the naive reference kernel.
- Added runtime device/work-item and kernel-specific workgroup/local-memory checks, bounded 8/16/32 tile selection, shared compiled-kernel caching, and reusable fresh-input buffers.
- Added explicit OpenCL tiled CLI selection, tuning and buffer-reuse controls, schema-v3 device/timing/speedup exports, and the perf/* CI branch trigger.
- Added tiled-versus-naive CPU/GPU validation, buffer-growth/reuse tests, unsupported configuration checks, and tuning-selection tests.
- Corrected OpenCL kernel timing to use command profiling events and made profiling-query failures explicit instead of returning success-shaped zero timings.
- MSVC OpenCL-enabled Debug and Release suites passed 71/71 tests each, including live Intel Arc kernel and tuning tests.
- MSVC OpenCL-disabled Debug build passed 71 tests: 64 passed and seven GPU-only tests were explicitly skipped; production-only Release build succeeded with BUILD_TESTING=OFF.
- Fixed and regression-tested schema-v3 CSV row widths; schema-v3 JSON parsed successfully and legacy Phase 3 plotting remained compatible.
- Phase 3 pull request #5 was merged into develop as e309f83; post-merge CI run 49612419787 passed all four matrix jobs.
- Fast-forwarded local develop to origin/develop, verified the Phase 3 feature branch was merged, and deleted feature/benchmark-engine locally and remotely.
- Created feature/opencl-backend from synchronized develop.
- Opened Phase 4 work after live OpenCL capability verification was not yet complete.
- Dynamically detected the Intel OpenCL platform and Arc GPU at runtime.
- Added optional GPUFORGE_ENABLE_OPENCL CMake integration and a dynamic OpenCL.dll/libOpenCL loader path with no build-time SDK dependency.
- Implemented RAII-backed OpenCL context, queue, program, kernel, buffer, event, and library handles.
- Added vector-add and naive rectangular matrix-multiplication kernels with bounds checks and build-log reporting.
- Added live OpenCL unit tests for enumeration, vector addition, rectangular matmul, and zero/invalid dimensions.
- Integrated OpenCL into benchmark algorithms, CLI backend selection, and schema-v2 JSON/CSV exports with separate transfer and kernel timings.
- Verified 66/66 MSVC Debug CTest tests, including live Intel Arc vector and matrix kernel execution.
- Captured a live 128-square OpenCL benchmark: kernel mean 0.021 ms, kernel GFLOPS 198.876, and maximum absolute CPU-reference error 3.814697265625e-06.
- Verified OpenCL-enabled MSVC Release 66/66 tests and OpenCL-disabled MSVC Debug 62 passing plus four explicit GPU skips.
- Ran Release CPU/OpenCL square-matrix sweeps at 128, 256, 512, and 1024; saved corrected schema-v2 exports and two Phase 4 comparison plots.
- Rechecked the 1024 SSE2 SIMD CPU result as 297.775 ms mean in the final Phase 4 run.
- Corrected and committed monotonic OpenCL kernel timing as 9eea42f.
- Reconfigured Release after the timing fix and reran final schema-v2 128/256/512/1024 exports with commit metadata 9eea42f.
- Committed and verified 16 Phase 4 CSV/JSON exports and two representative comparison plots with one run record per configuration/format pair.
- Hosted GitHub Actions run 49623902619 passed Windows/MSVC and Ubuntu/GCC in Debug and Release for commit 6e6c428.
- Resolved GitHub Actions run 49624597535's Windows/MSVC Debug build failure: GoogleTest discovery exceeded CMake's default five-second timeout after linking; discovery now allows 30 seconds and still fails if the test executable does not start.
- Verified `--gtest_list_tests` exits successfully without running tests in 0.068 seconds (Debug) and 0.039 seconds (Release); OpenCL runtime initialization is only reached from explicit backend calls, not test enumeration.
- Rebuilt and ran the complete MSVC Debug and Release CTest suites: 66/66 passed in each configuration. `git diff --check` passed.
- Inspected the workspace and development environment.
- Confirmed the project directory was empty.
- Initialized an isolated Git repository at the project directory.
- Created and switched to the develop branch.
- Saved the complete master specification as PROJECT_SPEC.md.
- Created ROADMAP.md from the authoritative Section 24 roadmap.
- Created the initial .gitignore, README.md, and MIT LICENSE.
- Verified the master specification contains Sections 1 through 30.
- Verified the END OF GPUFORGE MASTER SPECIFICATION marker.
- Verified both PROJECT_SPEC.md and ROADMAP.md contain all Phases 0 through 11.
- Confirmed a complete Visual Studio 2019 Build Tools MSVC installation.
- Configured CMake 3.20 and Ninja 1.10.2 on the user and current process PATH.
- Configured VS Code and PowerShell with the MSVC 2019 developer environment.
- Verified direct MSVC C++17 compilation and execution.
- Verified CMake plus Ninja C++17 compilation and execution using MSVC 19.29.30159.
- Verified Windows SDK 10.0.19041.0 resource and manifest tools.
- Added repository-wide Git line-ending rules in .gitattributes.
- Verified GitHub issue tracking: issue #1 is open for Phase 1.
- Phase 0 completion criteria verified, including initial commit, branches, remote tracking, specification, roadmap and tools.
- Started Phase 1 using feature/project-foundation.
- Verified commit 6b7d6a3 is synchronized on the remote feature branch and the working tree was clean.
- Started the minimal CLI argument handling task.
- Implemented no-argument information, --help/-h, --version/-v, unknown argument handling and extra-argument handling.
- Verified identical CLI behavior in MSVC x64 Debug and Release builds.
- Started GoogleTest and CTest integration for the minimal CLI foundation.
- Integrated pinned GoogleTest v1.14.0 through CMake FetchContent.
- Added CTest discovery and organized unit/integration test directories.
- Refactored run_application to accept output and error streams for testability.
- Verified 11/11 CTest tests in MSVC x64 Debug.
- Verified 11/11 CTest tests in MSVC x64 Release.
- Verified a production build succeeds with BUILD_TESTING=OFF.
- Added 6 discovered GoogleTest unit cases and 5 executable-level CTest integration cases.
- Verified commit 1c90c1a for CLI handling is the current synchronized remote commit.
- Verified commit 3ea139e for GoogleTest and automated CLI tests is synchronized on the feature branch.
- Recorded user-verified CTest results for commit 3ea139e: Debug 11/11 passed in 0.64 seconds; Release 11/11 passed in 0.44 seconds.
- Removed hardcoded application versions from unit and integration test expectations.
- Added the required nullptr sentinel to unit-test argv arrays without including it in argc.
- Removed redundant enable_testing() after include(CTest).
- Made integration tests report process-launch errors separately from application exit codes.
- Added schema-v2 Debug and Release CTest presets.
- Moved machine-specific MSVC, Ninja, and Windows SDK paths into ignored CMakeUserPresets.json.
- Rebuilt and tested with the local MSVC presets: Debug 11/11 passed in 0.59 seconds; Release 11/11 passed in 0.50 seconds.
- Verified BUILD_TESTING=OFF builds and runs without test targets.
- Verified a missing integration executable produces an explicit launch-error message.
- Added .github/workflows/ci.yml with Windows/MSVC and Linux/GCC Debug and Release matrix entries.
- Configured push, pull request, and manual workflow-dispatch triggers with read-only repository permissions.
- Pinned checkout and MSVC environment actions to immutable commit SHAs.
- Validated the workflow YAML and matrix structure locally with PyYAML; VS Code diagnostics reported no errors.
- Confirmed local CMake/CTest supports --no-tests=error.
- Diagnosed generic local Debug configuration selecting cached MinGW because CC/CXX were unset; the stale build/debug cache was left untouched.
- Updated CI matrix environments to set Windows CC=cl.exe/CXX=cl.exe and Linux CC=gcc/CXX=g++.
- Added post-configure checks for both C and C++ compiler identities and versions.
- Configured a fresh local build/ci-local-msvc-cc directory with CC/CXX set to cl.exe; CMake detected MSVC 19.29.30159.0 for both C and C++.
- Validated the Windows MSVC and Linux GCC compiler-identity check scripts against local CMake compiler metadata.
- Verified commit 2914274 (ci: add cross-platform build and test matrix) is synchronized on feature/project-foundation.
- Verified GitHub Actions run 49573010406 passed all four Windows/MSVC and Ubuntu/GCC Debug/Release jobs.
- Inspected the hosted-run annotation: Windows jobs warn that ilammy/msvc-dev-cmd v1.13.0 targets deprecated Node.js 20 and is being forced to Node.js 24; follow-up is still needed.
- Observed a non-failing CMake CMP0135 FetchContent extraction-timestamp developer warning in Linux configure logs.
- Updated README.md and added docs/BUILDING.md with current features, platform setup, verified preset commands, CLI behavior, limitations, and project-documentation links.
- Re-ran the documented local MSVC Debug and Release commands: all 11 tests passed in each configuration (0.55 and 1.09 seconds).
- Verified the documented MSVC Release production configuration with BUILD_TESTING=OFF; the build completed and `gpuforge --version` printed `GPUForge 0.1.0`.
- Phase 1 completed: pull request #2 was merged into develop as acf60f5; all four CI runs, including post-merge CI, passed.
- Verified local develop is synchronized with origin/develop and feature/project-foundation was deleted locally and remotely; started Phase 2 on feature/cpu-matmul with a clean working tree.
- Added the C++17 gpuforge::cpu::Matrix value type with contiguous row-major std::vector<float> storage.
- Added checked construction, zero-dimension support, const-correct access, overflow protection, copy independence, and invariant-preserving move operations.
- Added 12 Matrix unit tests and linked the CPU implementation and tests through the existing CMake targets.
- Verified MSVC Debug and Release builds; all 23 CTest tests passed in both configurations.
- Verified the compiler as MSVC 19.29.30159.0 x64, with CMake 3.20.21032501 and Ninja 1.10.2.
- Verified git diff --check after the Matrix implementation and documentation updates.
- Committed the verified Matrix storage milestone as 3bff814 (`feat(cpu): add contiguous matrix storage`).
- Updated .github/copilot-instructions.md for Accelerated Development Mode and the current approval boundaries.
- Committed the persistent workflow update as 3bd49d8 (`docs: adopt accelerated development workflow`).
- Implemented the naive `i-j-k` multiplication reference, dimension compatibility validation, and zero-dimension behavior.
- Added known rectangular-result, incompatible-input, zero-inner-dimension, and zero-output tests.
- Verified the naive multiplication milestone: MSVC Debug 27/27 passed (0.96 seconds); Release 27/27 passed (0.92 seconds).
- Added the cache-aware `i-k-j` loop-order implementation and reused the known rectangular-product test data.
- Verified cache-aware multiplication: MSVC Debug 28/28 passed (1.29 seconds); Release 28/28 passed (1.12 seconds).
- Added tiled multiplication with positive configurable tile sizes and overflow-safe bounds for partial edge tiles.
- Tested non-divisible dimensions with tile sizes smaller than, equal to, and larger than the inputs.
- Verified tiled multiplication and all regressions: MSVC Debug 30/30 passed (1.43 seconds); Release 30/30 passed (1.27 seconds).
- Added `std::thread` multiplication, balanced row partitioning, worker-count validation/capping, and exception-safe joining if thread creation fails.
- Linked the portable CMake Threads target and tested uneven work distribution and worker capping.
- Verified multithreaded multiplication and regressions: MSVC Debug 33/33 passed (1.64 seconds); Release 33/33 passed (1.38 seconds).
- Added optional OpenMP detection, a row-parallel OpenMP implementation, a public capability query, and a portable `i-k-j` fallback when OpenMP is disabled or unavailable.
- Verified OpenMP-enabled MSVC Debug 35/35 passed (1.99 seconds) and Release 35/35 passed (1.57 seconds); disabling OpenMP also passed Debug 35/35 (1.76 seconds).
- Added deterministic seeded rectangular/square randomized comparisons against the naive reference using absolute-plus-relative floating-point tolerances, including all zero-dimension shapes.
- Verified OpenMP implementation with the expanded suite: Debug 36/36 passed (2.01 seconds); Release 36/36 passed (1.68 seconds); OpenMP-disabled Debug fallback 36/36 passed (1.83 seconds).
- Added compiler-detected x64 SSE2 multiplication with a portable `i-k-j` fallback, runtime capability reporting, unaligned vector loads, and a scalar tail for non-multiple-of-four columns.
- Verified OpenMP and SSE2 enabled: Debug 38/38 passed (1.22 seconds); Release 38/38 passed (1.76 seconds).
- Verified OpenMP and SSE2 disabled: Debug 38/38 passed (1.94 seconds), including capability/fallback checks for both APIs.
- Documented the CPU loop orders, tiling, row-level parallelism, optional backend fallbacks, and floating-point validation policy in the architecture guide.
- Verified the production-only Release build with `BUILD_TESTING=OFF`; `gpuforge --version` printed `GPUForge 0.1.0`.
- Hosted GitHub Actions run 49592535107 passed all four Windows/MSVC and Ubuntu/GCC Debug/Release jobs for commit 545886e.
- Hosted GitHub Actions run 49593259355 passed all four Windows/MSVC and Ubuntu/GCC Debug/Release jobs for commit 96522e9.
- Final hosted GitHub Actions run 49593817948 passed all four Windows/MSVC and Ubuntu/GCC Debug/Release jobs for completion commit ff938d8.
- Phase 2 pull request #4 was merged into develop as 270630f; post-merge GitHub Actions run 49599647327 passed all four matrix jobs.
- Fast-forwarded local develop from origin/develop, deleted the fully merged feature/cpu-matmul branch locally and remotely, and created feature/benchmark-engine.
- Checked GitHub issue tracking: only the Phase 1 and Phase 2 issues exist; no Phase 3 issue was found. The available GitHub tools are read-only for issues, so issue creation is unavailable.
- Pushed the completed Phase 2 branch; local `feature/cpu-matmul` is synchronized with origin and the worktree is clean.
- Added a reusable CPU benchmark engine with deterministic seeded inputs, warmups, measured repetitions, steady-clock timing, end-to-end timing, statistics, GFLOPS, naive-relative speedup, and injectable computation timers for future device-event timing.
- Added numerical validation for matrix shape, finite values, absolute/relative tolerances, maximum/mean absolute error, MSE, RMSE, and maximum relative error. Failed validation suppresses timing, throughput, and speedup results.
- Added `info`, workload/backend listing, and configurable rectangular/square matrix benchmark CLI commands with clear unavailable OpenMP/SSE2 reporting.
- Added versioned JSON/CSV result exports with timestamp, Git/compiler/build/OS/CPU metadata and validation results.
- MSVC Debug suite passed 61/61 tests (0 failed, 0 skipped); optional OpenMP/SSE2-disabled Debug suite also passed 61/61 (0 failed, 0 skipped).
- Parsed generated JSON with Python and verified CSV headers/data have matching field counts.
- Configured OpenMP multiplication to honor the requested benchmark thread count while retaining its runtime-default behavior for existing API calls; rejected values outside the OpenMP integer range.
- Added the plotting utility for execution time, speedup, GFLOPS, matrix-size scaling, thread-count scaling, tile-size comparisons, and numerical error. Python visualization dependencies are isolated in `benchmarks/requirements.txt`.
- Ensured unavailable build metadata is labeled `unavailable` and that speedups are emitted only when the naive reference itself has a valid measured timing.
- MSVC Debug passed 62/62 tests (0 failed, 0 skipped, 3.60 seconds); Release passed 62/62 (0 failed, 0 skipped, 2.95 seconds) after the OpenMP configuration and export changes.
- Ran Release benchmarks on an Intel Core Ultra 7 155H Windows laptop with MSVC 19.29.30159.0 for 128, 256, 512, and 1024 square matrices, plus 512-square thread-count and tile-size sweeps.
- Saved 13 configurations as CSV and JSON under benchmarks/data; all 78 unique algorithm/run records passed numerical validation, with maximum absolute error zero.
- Generated and inspected seven plots from actual CSV and JSON exports; separated size, thread-count, and tile-size sweeps for like-for-like comparisons.
- Recorded measurements: SIMD was fastest in the four square-size runs (0.840, 5.947, 50.745, and 188.350 ms for sizes 128, 256, 512, and 1024); tile size 32 had the lowest median in the tested tile sweep.
- Committed the validated plotter correction, 13 paired CSV/JSON datasets, and seven plots as 203aa97 (`feat(bench): add measured CPU benchmark results`).
- Added docs/BENCHMARKING.md and updated README.md, docs/BUILDING.md, and docs/ARCHITECTURE.md with benchmark usage, methodology, schema, plots, observed results, reproducibility, and limitations.
- Final local MSVC verification: Debug 62/62 passed (0 failed, 0 skipped; 2.82 seconds); Release 62/62 passed (0 failed, 0 skipped; 3.78 seconds).
- Verified a fresh MSVC Debug build with OpenMP and SSE2 disabled; all 62/62 tests passed (0 failed, 0 skipped; 2.72 seconds), with both portable fallbacks selected.
- Verified a fresh MSVC Release production-only build with BUILD_TESTING=OFF; only gpuforge and gpuforge-core targets were available, and `gpuforge --version` printed `GPUForge 0.1.0`.
- Validated plot generation and Python syntax with all saved CSV and JSON files; the plotter accepted 156 records (both encodings of 78 measured records) and regenerated all seven plots.
- Pushed feature/benchmark-engine with commits 203aa97 and c75ea22; GitHub Actions run 49610384856 passed Windows/MSVC and Ubuntu/GCC in Debug and Release.

## Pending tasks
- After normal review and production deployment, confirm the four direct links on the live Downloads page.

## Build status
Node 24, strict TypeScript, lint and Vite production build passed. Largest lazy chart chunk was 398.10 kB (134.97 kB gzip). CPack made a Windows ZIP locally. Hosted jobs built Windows ZIP and Ubuntu tar.gz with SHA256 sidecars.
Phase 7 MSVC 2019 x64 Debug and Release builds succeeded with OpenCL enabled and disabled. Production Release printed GPUForge 0.1.0 with tests omitted. Hosted Linux also verified a CPU-only production build.
Phase 5 recovery used the MSVC 2019 x64 shell, Ninja and CMake. Rebuilt Debug and Release with OpenCL enabled and disabled. The production Release build with BUILD_TESTING=OFF printed GPUForge 0.1.0.
Phase 0 verified: CMake, Ninja, MSVC 19.29.30159.0 and Windows SDK 10.0.19041.0 are available.
Phase 1 foundation verified: CMake configured and built the `msvc-x64-debug` preset with MSVC/Ninja. The `gpuforge.exe` executable ran successfully and printed `GPUForge 0.1.0`.
CLI implementation verified in both Debug and Release configurations. Exit code 0 was returned for normal, help and version scenarios; exit code 2 was returned for unknown and extra arguments.
GoogleTest and CTest are integrated. MSVC x64 Debug and Release builds pass all 11 discovered tests.
The production-only Release build succeeded with BUILD_TESTING=OFF and ran `gpuforge --version`.
After preset and test-maintenance improvements, local MSVC Debug and Release rebuilds succeeded and all 11 tests passed in each configuration.
The production-only target list contains only `gpuforge` and `gpuforge-core`; `gpuforge --version` runs successfully.
Commit 3ea139e is the synchronized automated-testing milestone. User-verified results were Debug 11/11 passed (0.64 seconds) and Release 11/11 passed (0.44 seconds).
Commit 2914274 is the synchronized CI milestone. GitHub Actions run 49573010406 passed Windows/MSVC Debug, Windows/MSVC Release, Ubuntu/GCC Debug, and Ubuntu/GCC Release.
The first hosted run emitted a non-failing Node.js 20 deprecation annotation for the MSVC environment action; Phase 7 removed this dependency.
The current documentation verification also rebuilt local MSVC Debug and Release and passed all 11 tests in each; the Release production build with BUILD_TESTING=OFF ran successfully.
Phase 1 completion is recorded at merge commit acf60f5. Phase 2 is complete on feature/cpu-matmul. MSVC 19.29.30159.0 x64, CMake 3.20.21032501, and Ninja 1.10.2 built and tested the CPU matrix implementations in Debug and Release.
The naive `i-j-k`, cache-aware `i-k-j`, tiled, standard-thread, optional
OpenMP, and compiler-detected SSE2 variants support rectangular matrices and
validate compatibility. Debug and Release suites each passed all 38 tests
with both optional backends enabled.
Phase 3 benchmark and validation APIs, CLI, and exports build with MSVC Debug.
The expanded suite passes 62/62 tests in Debug and Release with optional
backends enabled. The final optional-disabled and production-only checks also
passed as recorded in the verification results below.
Final Phase 3 local verification passed with MSVC 19.29.30159.0: Debug and
Release each passed 62/62 tests; a fresh OpenMP/SSE2-disabled Debug build
passed 62/62; and a fresh Release build with BUILD_TESTING=OFF built and ran.
Phase 4 first milestone uses dynamic OpenCL runtime loading. The verified
Intel Arc device is exposed through one Intel OpenCL platform and supports
context creation and kernel execution on this laptop.

## Test status
Phase 11 passed 88/88 local MSVC Release CTests, 8/8 dashboard unit tests and manifest validation (47 pairs, 262 rows). Checked 182 relative links, external destinations, source excerpts, 108 unique numbered answers and the performance calculation script. Confirmed 136 Phase 5 and 32 Phase 6 passing records. The 64-square CPU demo exported both formats under ignored build/phase11 and the JSON opened locally in the production viewer. Tested the matrix, vector-add, kernel and tiling demo routes in Chrome.
Closeout passed manifest validation (47 reports, 262 rows), lint, TypeScript, production build, 8 Vitest cases and 8 Playwright workflows. Verified the rendered links and README against the release API. Checked the production CSP locally at 390 px without console errors.
Release recovery passed 11 affected MSVC tests and both tag regression cases. Preflight rejected stale 0.1.0 metadata and a mismatched tag. GPUForge-1.0.0-Windows-AMD64.zip passed SHA256, extraction, CLI version and CPU matmul, sum and Sobel smoke checks.
Phases 8/9 passed 86/86 native Release tests on Windows, 8 Vitest cases and 7 Playwright workflows at 1440, 1280, 768 and 390 pixels. The additional source-link Playwright test passed separately after the fallback change. Verified checksum, extraction, version and CPU matmul, sum and Sobel in both hosted archives. Also validated dot product on Intel Arc from the locally extracted Windows ZIP.
Phase 7 local Debug and Release each passed 86/86 with Intel Arc. Both disabled suites passed 78 with eight explicit skips. An explicit disabled OpenCL sum request returned 3 and exported null GPU timings. Linux Clang 18 ASan/UBSan, clang-tidy, formatting and all eight MSVC/GCC build and test jobs passed. Remote CPU smoke exports are diagnostic only.
Final Phase 5 builds passed 71/71 in each enabled build. Each disabled build had 64 passes and seven GPU skips. After retaining selected-candidate validation, all seven BenchmarkRunnerTest cases passed again in Debug and Release.
Automated unit and integration tests are implemented and executed.
CLI scenario verification passed:
- no arguments: exit 0
- --help and -h: exit 0
- --version and -v: exit 0
- unknown argument: exit 2
- extra arguments: exit 2
CTest results:
- Debug: 11 passed, 0 failed, 0 skipped, 0.64 seconds (user-verified on commit 3ea139e)
- Release: 11 passed, 0 failed, 0 skipped, 0.44 seconds (user-verified on commit 3ea139e)
- Breakdown: 6 GoogleTest unit tests plus 5 executable-level CTest integration tests
- Missing-executable simulation: test script reports a process-launch error and exits 1.
- Hosted CI run 49573010406: all four matrix jobs passed; each job builds and runs CTest with zero-tests treated as an error.
- Current local MSVC verification: Debug 11/11 passed (0.55 seconds); Release 11/11 passed (1.09 seconds).
- Current local production verification: Release configured and built with BUILD_TESTING=OFF; `gpuforge --version` printed `GPUForge 0.1.0`.
- Phase 1 post-merge CI: all four GitHub Actions workflow runs passed, including the post-merge run (user-verified).
- Matrix storage: Debug 23/23 passed (1.36 seconds); Release 23/23 passed (0.76 seconds), including the existing CLI integration tests.
- Naive multiplication: Debug 27/27 passed (0.96 seconds); Release 27/27 passed (0.92 seconds).
- Cache-aware multiplication: Debug 28/28 passed (1.29 seconds); Release 28/28 passed (1.12 seconds).
- Tiled multiplication: Debug 30/30 passed (1.43 seconds); Release 30/30 passed (1.27 seconds).
- Multithreaded multiplication: Debug 33/33 passed (1.64 seconds); Release 33/33 passed (1.38 seconds).
- OpenMP and SSE2 enabled: final Debug 38/38 passed (1.22 seconds); final Release 38/38 passed (1.76 seconds).
- OpenMP and SSE2 disabled: final Debug 38/38 passed (1.94 seconds), including capability/fallback verification.
- Production-only Release: configured and built with `BUILD_TESTING=OFF`; the executable printed `GPUForge 0.1.0`.
- Hosted CI run 49592535107: Windows/MSVC Debug and Release, Ubuntu/GCC Debug and Release all passed.
- Final hosted CI run 49593817948: all four matrix jobs passed on the completed Phase 2 branch.
- Phase 3 current MSVC Debug: 61 passed, 0 failed, 0 skipped (3.58 seconds).
- Phase 3 MSVC Debug with OpenMP and SSE2 disabled: 61 passed, 0 failed, 0 skipped (3.43 seconds).
- Phase 3 MSVC Debug after OpenMP thread configuration: 62 passed, 0 failed, 0 skipped (3.58 seconds).
- Phase 3 MSVC Release after OpenMP thread configuration: 62 passed, 0 failed, 0 skipped (3.10 seconds).
- Final Phase 3 MSVC Debug: 62 passed, 0 failed, 0 skipped (2.82 seconds).
- Final Phase 3 MSVC Release: 62 passed, 0 failed, 0 skipped (3.78 seconds).
- Final fresh OpenMP/SSE2-disabled MSVC Debug: 62 passed, 0 failed, 0 skipped (2.72 seconds).
- Final production-only MSVC Release: BUILD_TESTING=OFF build succeeded; only gpuforge and gpuforge-core targets were generated; version command succeeded.
- Visualization validation: Python syntax compilation succeeded; all seven plots regenerated from CSV and JSON inputs. The plotter handled 156 records representing both formats of the 78 unique runs.
- Phase 4 OpenCL Debug: 66/66 CTest tests passed, including live vector-add and rectangular-matmul GPU execution and zero/invalid-dimension checks.
- Phase 4 OpenCL Release: 66/66 CTest tests passed, including live GPU vector and matrix tests.
- Phase 4 OpenCL-disabled Debug: 62 passed, 4 skipped; GPU-dependent tests report explicit skip status.
- Phase 4 production-only Release with OpenCL disabled: build succeeded and `gpuforge info` reported `OpenCL GPU: unavailable`.

## Known blockers
- The earlier version mismatch is resolved. Production still serves the release commit until the download-link change is deployed.
- The incomplete Visual Studio 2026 Build Tools directory is not the primary toolchain and should not be used until repaired.
- GCC 6.3.0 remains present but is not used for the verified MSVC environment.
- Hardware measurements are limited to Intel Arc on this Windows laptop. No AMD or NVIDIA hardware was tested. Combined ASan/UBSan was exercised on hosted Linux.
- The failed local generic Debug configure left build/debug cached with MinGW 6.3.0; it is ignored and was not deleted or reused for fresh MSVC verification.

## Important technical decisions
- Use a separate Git repository inside the project directory instead of modifying the user's home-directory repository.
- Keep OpenCL optional so CPU-only builds remain possible.
- Use the master specification and roadmap as persistent project instructions.
- Use the complete Visual Studio 2019 MSVC toolchain as the primary verified Windows compiler.
- Use CMake, Ninja, and Windows SDK 10.0.19041.0 for the initial native toolchain.
- Use CMake's PROJECT_VERSION as the single source of the application version.
- Use exit code 0 for success and 2 for command-line usage errors.
- Keep argument parsing in the core module and leave main.cpp as the process entry point.
- Use GoogleTest v1.14.0 with a verified SHA-256 pin and CMake FetchContent.
- Use BUILD_TESTING to omit test targets from production builds.
- Separate core stream tests from executable-level process tests.
- Keep shared build/test presets in CMakePresets.json; keep machine-specific paths in ignored CMakeUserPresets.json.
- Pin CI actions to immutable commit SHAs and grant only contents: read permissions.
- Use CTest's --no-tests=error so a successful CI test step requires discovered tests.
- Set CC/CXX before configuring each fresh CI runner build directory so an alternate compiler earlier on PATH cannot be cached accidentally.
- Enable OpenMP and SSE2 only when CMake detects support; both public APIs retain portable `i-k-j` fallbacks when their optional backend is disabled or unavailable.
- Use deterministic seeded inputs and compare each implementation against the naive CPU reference before reporting performance metrics.
- Use population standard deviation for benchmark timing samples; computation timing is separate from input initialization and end-to-end timing.
- Represent missing hardware metadata as unavailable, and keep machine-specific benchmark exports and interpreter environments out of source.
- Keep computation timing boundaries consistent: include multiplication and output allocation; exclude initialization, validation, and result consumption. End-to-end timing includes input generation.
- Keep exports versioned and mark missing metadata as unavailable/null; do not infer missing hardware data.
- Plot the separate size, thread-count, and tile-size sweeps independently to avoid mixing configuration changes in comparison charts.

## Next action
Review the documentation PR and rehearse the seven-day plan. Leave the published release and Phase 10 unchanged.
