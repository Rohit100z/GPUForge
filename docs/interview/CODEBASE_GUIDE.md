# GPUForge from the first argument to the last byte

This is a guided reading of the native implementation in [v1.0.0](https://github.com/Rohit100z/GPUForge/tree/f108cb9). Links follow the checkout. The frontend on develop also includes the subsequent download-link and security-policy fixes. Performance measurements carry their own earlier revision IDs.

Read sections 1–3 to run it, 4–8 to explain the math and 9–12 to defend measurements and releases. Keep asking three questions. **Who owns the result? Who can write it? Which clock measures that work?**

## 1. Run a small example

From the checkout root use a C++17 toolchain, CMake and Ninja. On this Windows host first run `. ./scripts/Enter-VSDevShell.ps1`. The [build guide](../BUILDING.md) covers Linux and local MSVC presets.

```sh
cmake --preset release -DBUILD_TESTING=ON
cmake --build --preset release --parallel 4
ctest --preset release --output-on-failure --no-tests=error
./build/release/gpuforge --version
./build/release/gpuforge benchmark --workload matmul --size 64 --algorithm parallel --threads 4 --warmups 1 --repetitions 3 --format both --output build/lesson
```

Predict two rows in `build/lesson.json`. Selecting an optimized matrix algorithm still inserts the serial baseline. Look at `configuration`, `validation.status` and `timing.end_to_end.median_ms`. Use this tiny run to trace control flow. It is too small to establish scaling.

## 2. Repository map

| Path | Question to ask |
| --- | --- |
| [main.cpp](../../src/main.cpp), [core](../../src/core/application.cpp) | Where do arguments become typed choices and exit codes? |
| [include/gpuforge](../../include/gpuforge) | Which interfaces can another C++ caller use? |
| [src/cpu](../../src/cpu) | Who owns data and how do workers share it? |
| [src/gpu](../../src/gpu/opencl_backend.cpp), [kernels/opencl](../../kernels/opencl) | Which code runs on the host and what does the driver compile? |
| [src/benchmark](../../src/benchmark) | Where are samples generated, checked, summarized and exported? |
| [unit](../../tests/unit) and [integration](../../tests/integration) tests | Which invariants have executable examples? |
| [data](../../benchmarks/data), [plots](../../benchmarks/plots), [scripts](../../benchmarks/scripts) | Which evidence is raw and which is derived? |
| [dashboard](../../dashboard) | How does a report become a chart? |
| [CMakeLists.txt](../../CMakeLists.txt), [cmake](../../cmake), [scripts](../../scripts), [workflows](../../.github/workflows) | Which build produces a tested distributable? |

## 3. Trace the process

```mermaid
flowchart TD
    A[main] --> B[run_application]
    B --> C[run_benchmark_command]
    C --> D{Workload}
    D -->|matmul| E[run_benchmark]
    D -->|other eight| F[run_workload]
    E --> G[Seed inputs and compute serial reference]
    F --> G
    G --> H[Execute candidate on CPU or OpenCL]
    H --> I{Valid result?}
    I -->|yes| J[Warm up and sample separate boundaries]
    I -->|no| K[Report failure without usable timing]
    J --> L[Summarize and compare valid rows]
    K --> M[Print report and optionally export]
    L --> M
    M --> N[Versioned JSON and CSV]
    N --> O[Python plots or dashboard]
```

The body of [main](../../src/main.cpp) makes the application testable.

```cpp
return gpuforge::core::run_application(argc, argv, std::cout, std::cerr);
```

The OS starts the process. The C++ runtime passes the argument count and array. Passing streams by reference lets [unit tests](../../tests/unit/application_test.cpp) capture output in memory. [verify_cli.cmake](../../tests/integration/verify_cli.cmake) runs the actual executable.

In [application.cpp](../../src/core/application.cpp), `run_application` handles informational commands and delegates benchmarking. `run_benchmark_command` uses `parse_unsigned`, `parse_double` and `parse_algorithm`, rejects incompatible options and selects algorithms. [benchmark.hpp](../../include/gpuforge/benchmark/benchmark.hpp) defines the typed options, results and report.

- For matrices, `--algorithm all` requests every variant by default. With `--backend opencl --algorithm all` the requested pair is naive and tiled GPU. The serial reference remains part of the report.
- Other workloads use `--threads 4 --backend opencl` to request serial, parallel and device rows. Matrix tuning switches are invalid there.
- `print_report` prints a summary. An explicit `--output` enables export. `formatted_path` chooses an extension and `export_report` delegates to a writer. A file may exist even when validation subsequently produces a nonzero exit. Check each status.
- Exit 0 means command success, 2 covers invalid usage and 3 covers failures such as an unavailable explicit GPU request, allocation failure or invalid output. An all-algorithms report may have unavailable rows.

**Trace exercise.** Follow `--workload sum --size 17 --threads 4`. Find where the shape is normalized, why two CPU rows appear and where the output becomes a scalar.

## 4. Ownership before speed

Read [matrix.hpp](../../include/gpuforge/cpu/matrix.hpp) and [matrix.cpp](../../src/cpu/matrix.cpp). The matrix owns extents and one contiguous `std::vector<float>`. A 2 × 3 matrix uses these offsets.

```text
         col 0   col 1   col 2
row 0      0       1       2
row 1      3       4       5
```

`checked_index` checks both coordinates before calculating `row * cols_ + col`. A flat-offset check alone lets (0,3) alias (1,0). `checked_element_count` checks multiplication overflow by division before forming the product, then checks vector capacity. The OS can still fail to provide the allocation.

| C++ idea | Concrete consequence |
| --- | --- |
| Value semantics | Copying duplicates the vector. Assignment builds a temporary copy before moving it into place. A failed copy leaves the destination intact. |
| Move semantics | The `noexcept` moves transfer storage and explicitly clear the source dimensions and contents. `std::move` permits the receiving operation to move. |
| Const correctness | Inputs travel by const reference. Returning a matrix permits elision or a move. Pointers from `data()` borrow storage and cannot outlive it. |
| RAII | Owners release resources on scope exit, including during exception unwinding. Storage, thread joining, locks, library handles and events have different owners. |
| C++17 | `std::optional<gpu::OpenCLBackend>` in `run_workload` constructs the backend only on the device path. `std::filesystem::path` represents export paths. |
| Lambda lifetime | Matrix workers capture pointers and row bounds by value. Workload ranges capture references. All complete before the borrowed data goes away. |
| Polymorphism | `run_benchmark` accepts a `ComputationTimer*`. A steady-clock implementation and a test double implement the same contract. |

A zero inner dimension can yield a correctly shaped zero matrix in the library. The benchmark requires positive extents. Explain which layer each test exercises.

## 5. Six CPU paths to the same product

Open [matrix_multiplication.cpp](../../src/cpu/matrix_multiplication.cpp). For A of shape M × K and B of shape K × N, C has shape M × N. Start by multiplying [2,3] by the column [5,7]. The answer is 31.

```text
naive i-j-k                        reordered i-k-j
for i, j                           start with C filled with zeros
    accumulator = 0                for i, k
    for k                              a = A[i,k]
        accumulator += A[i,k]*B[k,j]   for j
    C[i,j] = accumulator                   C[i,j] += a*B[k,j]
```

In `multiply_naive` the inner loop advances through B by N floats. In `multiply_ikj_rows` one A value is reused while B and C advance by one float. The actual update is:

```cpp
result_data[result_row_offset + col] += lhs_value * rhs_data[rhs_row_offset + col];
```

Both paths perform order MKN work. The latter uses adjacent values from each cache line but repeatedly updates C. `multiply_tiled` bounds the row, inner and column loops by blocks. The final block may be short. Three complete T-square FP32 tiles occupy 12T² bytes. Actual cache behavior also depends on associativity, other threads and traversal order.

### Two ways to schedule rows

`multiply_parallel` caps workers by row count. Ten rows with three workers give [0,4), [4,7), [7,10). Each owns full output entries and reads shared inputs. `ThreadJoiner` guards partial construction if starting a later thread throws. The normal path explicitly joins before returning. Joining makes completed writes visible to the caller. Adjacent rows can still share cache lines.

`multiply_openmp` delegates to the runtime with this directive.

```cpp
#pragma omp parallel for schedule(static) num_threads(worker_count)
```

Static scheduling suits similarly priced rows. The OS schedules runnable threads on cores. A requested count does not pin threads or prove a particular core assignment. Thread creation, wake-ups, migrations and competition for bandwidth can erase gains. The standard-thread path creates workers per call. OpenMP runtime behavior is separate.

### Four columns per vector

`multiply_simd` broadcasts one A element with `_mm_set1_ps`, loads B and C via `_mm_loadu_ps`, multiplies, adds and stores. A 128-bit vector holds four FP32 lanes. Seven columns give one packed update and three scalar updates per inner iteration. Unaligned loads still require four valid elements. The SSE2-gated path uses separate multiply and add intrinsics. Vector lanes and OS threads are independent forms of parallelism.

CMake detects optional OpenMP and SIMD support. Direct calls can fall back to scalar i-k-j. `algorithm_available` in [benchmark.cpp](../../src/benchmark/benchmark.cpp) lets the harness mark unsupported variants unavailable. A fallback cannot establish hardware acceleration.

## 6. The other eight workloads

Read [workload.hpp](../../include/gpuforge/core/workload.hpp), [cpu/workload.cpp](../../src/cpu/workload.cpp), [vector_add.cl](../../kernels/opencl/vector_add.cl) and [workloads.cl](../../kernels/opencl/workloads.cl). `Shape::count`, `check` and `output` enforce storage and result contracts. `cpu::execute` splits a flat range. Workers 1 onward use `std::async(std::launch::async, ...)`, the caller computes range 0 and `future::get` collects partials or propagates exceptions.

| Work | Index or invariant to trace |
| --- | --- |
| Add and multiply | Read A[i] and B[i], own C[i]. Two reads and one write per output. |
| Sum and dot | Workers accumulate in double and convert the final scalar to float. Dot first multiplies corresponding values. |
| Transpose | Input (y,x) goes to flat offset x times rows plus y. Contiguous reads can produce strided stores. |
| Grayscale | Three packed normalized RGB floats per pixel. `vload3` reads a triple. The coefficients are 0.299, 0.587, 0.114. |
| Box blur | Average a replicated-edge 3 × 3 neighborhood. A constant image stays constant within tolerance. |
| Sobel | Combine horizontal and vertical gradients by Euclidean magnitude. A constant image yields zero. Output can exceed one. |

Images are generated arrays. The CLI does no file decoding. [Workload conventions](../WORKLOADS.md) give the logical bytes and operation-count model.

## 7. OpenCL host code and lifetimes

Use the [public interface](../../include/gpuforge/gpu/opencl_backend.hpp) and search [opencl_backend.cpp](../../src/gpu/opencl_backend.cpp) for the following names in order.

1. `load_library` and `load_function` find the system ICD loader and entry points. Windows uses OpenCL.dll, Linux uses libOpenCL.so variants. A loader can be present without a working driver.
2. `runtime()` owns a function-local static `OpenCLRuntime`. `initialize` scans platforms for GPUs and chooses the first device from a suitable list. A platform represents a vendor implementation. A device is an execution target. The enumeration API exposes the selected device, a limitation for multi-GPU experiments.
3. A **context** associates objects with the selected device. The **queue** orders commands and enables event profiling. The runtime outlives individual backend handles. `OpenCLBackend::Implementation` tracks initialization. The backend owns its implementation and supports moves.
4. `ensure_naive_kernel`, `tiled_kernel` and `workload_kernel` build and cache kernels. A program contains compiled source. A kernel is a callable entry point with mutable argument slots. `build_log` provides diagnostics. A build option defines TILE_SIZE for each cached tiled program.
5. `ensure_buffer` manages memory objects and capacity. Reusing an allocation still requires fresh input writes. `OpenCLBackend::execute` uses fresh workload buffers. Matrix methods can reuse storage. The execution mutex protects argument updates and shared objects at the cost of serializing host callers.
6. Blocking writes and readback surround kernel launches. Capture events, wait for the dependent read and query device timestamps. Successful enqueue alone does not prove completion.

```text
process lifetime    runtime -> loader, context, queue, programs, cached objects
one call            lock -> buffers -> write events -> kernel events -> read event
return              host matrix + timing values
scope exit          temporary resources released, then lock released
```

`OwnedObject` stores a pointer and matching release function. Two owners releasing the same handle could corrupt state. The implementation prevents copying.

```cpp
OwnedObject(const OwnedObject&) = delete;
OwnedObject& operator=(const OwnedObject&) = delete;
```

Moving disarms the previous owner. `reset` releases an old resource before replacement. The library supplying release functions must remain loaded during cleanup. Local resources unwind on exceptions. Verify this by following the failure paths after a buffer or event has been acquired.

**Source trap.** CMake reads `vector_add.cl` and `workloads.cl` into a generated header. Matrix kernel strings are embedded directly in the backend. The standalone matrix .cl files are readable counterparts. Inspect the source the driver actually receives if they diverge. Editing an extracted .cl file cannot change the executable.

## 8. Device execution by hand

### One output per work-item

In [matmul_naive.cl](../../kernels/opencl/matmul_naive.cl), dimension 0 selects the column and dimension 1 the row. One work-item computes one dot product. It may return immediately for an invalid output because there is no group barrier. Adjacent columns access neighboring B values for fixed k. A workgroup is a cooperating subset of the global grid. There is no portable group execution order.

### Sharing two tiles

Trace [matmul_tiled.cl](../../kernels/opencl/matmul_tiled.cl) with M=3, K=5, N=3 and T=2. The output grid rounds to 4 × 4, forming four groups. Each group has four lanes, two 2 × 2 local arrays and three inner phases. Global memory holds inputs and results. Local storage is visible within the group. A private accumulator may live in registers or spill depending on compilation.

```text
For each output group and each inner phase p
    lane (r,c) loads A[row,p*T+c] into local A[r,c] or substitutes zero
    lane (r,c) loads B[p*T+r,col] into local B[r,c] or substitutes zero
    group barrier with local memory fence
    for k in [0,T) add local A[r,k] * local B[k,c] to private sum
    group barrier with local memory fence
After all phases, only valid (row,col) lanes store their sums
```

In the bottom-right group only (2,2) writes. A lane in column 3 may still load A for the valid lane. A lane in row 3 may still load B. Each access needs its own predicate. The first `barrier(CLK_LOCAL_MEM_FENCE)` protects consumers against unfinished loads. The second prevents a fast lane overwriting a tile another lane is reading. Neither synchronizes other groups.

`query_tiled_limits` checks tile-square overflow, each dimension, device and compiled-kernel group limits and local memory. T=16 needs 256 lanes and 2,048 bytes. T=32 needs 1,024 lanes and 8,192 bytes. Resource fit establishes legality but cannot predict throughput.

### Reducing to one scalar

Find `reduce_values` and the loop in `OpenCLBackend::execute`. The host picks a power of two up to 256 within device, kernel, axis and local-memory limits. A minimum of two ensures a multi-element pass can shrink.

```text
Example sum, group size 4, six values
input                [1 2 3 4]       [5 6 0 0]
stride 2             [4 6 . .]       [5 6 . .]
stride 1             [10 . . .]      [11 . . .]
next kernel input    [10 11 0 0]
final lane 0         [21 . . .]
```

A barrier precedes each stride update. Retired lanes keep participating. Only lane zero writes a group total. The in-order queue sequences passes so the next launch can consume every group's result. Alternating buffers prevent overwriting unread input. Dot product multiplies on the first pass only. Profiling sums the kernel events. Useful additions number N−1. Padded lanes may execute extra work. Changed addition order can change rounding.

## 9. Which clock measures which work?

In [benchmark.cpp](../../src/benchmark/benchmark.cpp), `generate_inputs` and `generate_workload` use a seeded Mersenne Twister. Reduction samples are signed multiples of 1/16. That improves reproducibility but hides some numerical difficulties of arbitrary data. `run_benchmark` inserts a serial baseline and the naive GPU comparison for tiled GPU. `measure_algorithm` validates, warms up and samples. `run_workload` has its own loop for the other eight workloads.

```text
setup         seeded inputs -> reference -> candidate check -> warmups
sample A      CPU clock [compute and allocate result]
          or  host operation [writes | kernel pass(es) | read | host work]
                                      ^ device event intervals
sample B      host clock [regenerate inputs | execute again]
outside       consume checksums, summarize and write reports
```

A and B are separate invocations. A precheck cannot catch every intermittent error in timed repetitions. `consume_result` accumulates a checksum and stores it to an atomic sink with relaxed ordering outside the measured interval. This makes output observable without establishing numerical correctness.

`event_ms` checks profiling calls, rejects reversed timestamps and divides the difference by one million. START and END are 0x1282 and 0x1283. A prior selector error reported queue latency. See [profiling boundaries](../OPENCL.md) before using older reports.

[validate_matrices](../../src/benchmark/numerical_validation.cpp) checks shape, finite values and individual errors. This line defines its tolerance.

```cpp
const double allowed_error = tolerances.absolute + tolerances.relative * std::abs(expected);
```

At reference zero the absolute term accommodates round-off. At reference 2 and tolerances 1e-5 and 1e-4 the allowance is 0.00021. One element exceeding its limit fails the comparison regardless of a low mean squared error. Tiled GPU also checks against naive OpenCL. The tuner considers supported candidates in {8,16,32} and retains the validation and timings of the winner by kernel median.

[summarize](../../src/benchmark/statistics.cpp) checks samples, sorts a copy for median, averages the central two for an even count and divides variance by population size. Matrix GFLOPS use 2MKN and mean compute time. CPU computation ratios use means. GPU kernel and total comparisons use corresponding medians. [Performance analysis](PERFORMANCE_ANALYSIS.md) walks through the original data.

## 10. From a file to a chart

[collect_metadata](../../src/benchmark/metadata.cpp) records build and machine context. [result_export.cpp](../../src/benchmark/result_export.cpp) writes JSON or CSV. Compare schema 3 matrix reports with schema 4 workload reports. Unavailable metrics must remain missing. The offline [Python plotter](../../benchmarks/scripts/plot_results.py) and browser are separate consumers.

```mermaid
flowchart LR
    A[Native JSON and CSV] --> B[Node pair checks]
    B --> C[Static manifest]
    C --> D[React report context]
    E[Local upload] --> F[Parser and schema validation]
    F --> D
    D --> G[Filters and comparison rules]
    G --> H[Table and charts]
    I[Simulation state] --> J[Lab illustration]
```

- [scripts/data.ts](../../dashboard/scripts/data.ts) sorts filenames, independently parses paired files, checks selected identities and means, hashes JSON and creates the manifest. It does not establish that every field in the two files agrees.
- [data.ts](../../dashboard/src/data.ts) uses Papa Parse and Zod. `normalize` flags suspect GPU intervals and fallback execution. `compatible` checks configuration, status and host metadata plus GPU constraints for device pairs. User-supplied metadata cannot prove provenance.
- [main.tsx](../../dashboard/src/main.tsx) fetches the manifest, manages hash navigation and keeps uploads in memory. [Explorer](../../dashboard/src/Explorer.tsx) filters and sorts. [Chart](../../dashboard/src/Chart.tsx) renders ECharts. [Kernels](../../dashboard/src/Kernels.tsx) distinguishes size and tile experiments.
- [Lab](../../dashboard/src/Lab.tsx) advances states from [model.ts](../../dashboard/src/model.ts). The cache illustration follows B reads with two four-element lines and LRU replacement. Misses are simulated. [Architecture](../../dashboard/src/Architecture.tsx) is a React Flow diagram of code paths.
- Vite builds static assets in `dashboard/dist`. [Vercel configuration](../../dashboard/vercel.json) controls routing and caching. Deployment metadata pins source links. The committed manifest allows the site to work without launching a native process.

## 11. Build, test and release

[CMake](../../CMakeLists.txt) builds the core library and executable. Feature flags control OpenCL, SIMD and OpenMP. `BUILD_TESTING=OFF` omits test dependencies. [Presets](../../CMakePresets.json) standardize build trees. CTest discovers GoogleTest cases and runs process-level tests. A skip on a GPU-less host gives no device correctness evidence.

| Failure to investigate | First test or tool |
| --- | --- |
| Offset or moved-from state | [matrix_test.cpp](../../tests/unit/matrix_test.cpp) |
| Non-divisible tile or short SIMD tail | [matrix_multiplication_test.cpp](../../tests/unit/matrix_multiplication_test.cpp) |
| Invalid layout or image boundary | [workload_test.cpp](../../tests/unit/workload_test.cpp) |
| Unexpected speed or units | `FixedComputationTimer` in [benchmark_test.cpp](../../tests/unit/benchmark_test.cpp), then check event selectors separately |
| Device, reuse or shape trouble | [opencl_backend_test.cpp](../../tests/unit/opencl_backend_test.cpp) and program build log |
| Tolerance or non-finite output | [numerical_validation_test.cpp](../../tests/unit/numerical_validation_test.cpp) |
| Incorrect browser row or route | [core](../../dashboard/tests/core.test.tsx) and [browser tests](../../dashboard/tests/browser.spec.ts) |

[CI](../../.github/workflows/ci.yml) builds Windows/MSVC and Linux/GCC in Debug and Release with OpenCL on and off. Additional jobs cover static checks, Linux Clang ASan/UBSan, production smoke, dashboard and archives. ASan detects classes of host memory error. UBSan instruments selected undefined operations. Neither proves race freedom or checks arbitrary GPU accesses.

[Packaging](../../cmake/Packaging.cmake) gives CPack the project version, CLI, resources, documentation and kernels. [Release automation](../../.github/workflows/release.yml) checks metadata before compilation and validates archive names against the tag on tagged runs. [verify-package.cmake](../../scripts/verify-package.cmake) checks SHA256, extracts to a temporary directory and runs version and CPU checks. Uploading CI artifacts and publishing a release are separate steps.

## 12. Defend a change without assistance

On paper, propose another element-wise operation. Trace the typed workload, shape contract, CLI, generated input, CPU range, OpenCL kernel selection, independent examples, operation count, export contract and dashboard label. Explain what must be rebuilt if source changes. Identify two negative tests and an existing report that must stay readable. This is a design exercise only.

Close this file. Draw both paths, explain one race the implementation prevents, name an untested assumption and calculate a speedup from [raw reports](PERFORMANCE_ANALYSIS.md). Use the [questions](INTERVIEW_QUESTIONS.md) to find gaps.
