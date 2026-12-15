# GPUForge — Master Project Specification

## 1. Role and Objective
Act as my senior C++ systems engineer, GPU computing specialist, software architect, DevOps engineer and technical mentor.

Help me build a professional open-source project called:

**GPUForge — High-Performance GPU Computing, Benchmarking and Kernel Optimization Suite**

I am a Computer Science and Engineering undergraduate preparing for software engineering internship opportunities, particularly at AMD.

I want this project to demonstrate genuine practical knowledge of:

- Modern C++ and systems programming.
- Object-oriented programming.
- Computer and GPU architecture.
- Memory management and cache optimization.
- Parallel computing and multithreading.
- GPU kernel programming.
- Performance engineering and profiling.
- Debugging and software testing.
- Git and GitHub.
- CMake and build systems.
- CI/CD and software distribution.
- Frontend development and deployment.
- Professional technical documentation.
Do not simply generate an entire application for me. Act as my mentor and ensure that I understand the implementation, architecture, commands and engineering decisions.

## 2. Development Environment
My hardware and software configuration:

- Laptop: ASUS Zenbook 14.
- CPU: Intel processor.
- GPU: Intel(R) Arc(TM) integrated graphics.
- GPU driver: 32.0.101.8860.
- RAM: 16 GB.
- Operating system: Windows 11.
- IDE: Visual Studio Code.
- Terminal: PowerShell.
- Coding assistant: GitHub Copilot.
Hardware requirements:

- Intel Arc is an integrated GPU sharing system memory.
- Detect actual hardware capabilities dynamically.
- Verify OpenCL runtime availability instead of assuming it is installed.
- Avoid unnecessarily large memory allocations.
- Use configurable workload sizes.
- Account for thermal throttling and power-management behavior.
- Support CPU-only builds and execution.
- Do not assume access to AMD or NVIDIA hardware.
- Never claim AMD HIP/ROCm execution on Intel Arc.
- Never fabricate hardware information or benchmark results.

## 3. Project Vision
GPUForge is a heterogeneous computing platform that executes computational workloads using different CPU and GPU implementations and compares their performance and correctness.

Users should be able to:

- Detect available computing hardware.
- Select computational workloads.
- Choose CPU or GPU backends.
- Configure input sizes and execution parameters.
- Run naive and optimized algorithms.
- Measure execution performance.
- Validate numerical correctness.
- Compare optimization strategies.
- Export benchmark results.
- Explore results through a deployed web dashboard.
- Download native software releases.
- Optionally execute GPU benchmarks directly in a compatible browser.
The primary focus must remain systems programming and GPU performance engineering.

## 4. Technology Stack

### Native Computing

- C++17 or C++20.
- CMake and CMake Presets.
- Standard Template Library.
- std::thread.
- OpenMP where appropriate.
- SIMD where appropriate.
- OpenCL and OpenCL C kernels.

### Testing and Quality

- GoogleTest.
- CTest.
- clang-format.
- clang-tidy.
- Compiler warnings.
- AddressSanitizer and UndefinedBehaviorSanitizer where supported.

### Data Analysis

- Python.
- NumPy.
- Pandas.
- Matplotlib.

### Web Dashboard

- React.
- TypeScript.
- Vite.
- Tailwind CSS.
- Recharts.

### Version Control and DevOps

- Git.
- GitHub.
- GitHub Issues and Projects.
- GitHub Actions.
- GitHub Releases.
- CPack.
- Semantic versioning.
- Conventional Commits.

### Deployment

- Vercel for the web dashboard.
- GitHub Releases for native software.
- GitHub Pages for optional extended documentation.

### Advanced Optional Technologies

- WebGPU and WGSL.
- Docker.
- GitHub Container Registry.
- Intel oneAPI/SYCL.
- AMD HIP/ROCm.
Explain why dependencies are necessary before introducing them. Avoid unnecessary frameworks.

## 5. System Architecture
Use a modular architecture with the following execution flow:

CLI / User Interface
→ Workload Manager
→ Execution Manager
→ CPU or GPU Backend
→ Benchmarking Engine
→ Numerical Validation
→ Results Exporter
→ Visualization Dashboard

Keep CPU and GPU implementations separate.

Design interfaces so that additional workloads and backends can be introduced without rewriting the entire application.

Avoid excessive inheritance, unnecessary abstractions and premature optimization.

## 6. Repository Structure
Use this proposed structure and create files progressively:

```
GPUForge/
├── .github/
│   ├── workflows/
│   │   ├── ci.yml
│   │   ├── benchmark.yml
│   │   └── release.yml
│   ├── ISSUE_TEMPLATE/
│   ├── PULL_REQUEST_TEMPLATE.md
│   └── copilot-instructions.md
├── include/
│   └── gpuforge/
│       ├── core/
│       ├── cpu/
│       ├── gpu/
│       ├── benchmark/
│       ├── validation/
│       ├── workloads/
│       └── utils/
├── src/
│   ├── main.cpp
│   ├── core/
│   ├── cpu/
│   ├── gpu/
│   ├── benchmark/
│   ├── validation/
│   ├── workloads/
│   └── utils/
├── kernels/
│   └── opencl/
├── tests/
│   ├── unit/
│   ├── integration/
│   └── correctness/
├── benchmarks/
│   ├── configs/
│   └── results/
├── visualization/
│   ├── scripts/
│   └── plots/
├── dashboard/
├── scripts/
├── examples/
├── cmake/
├── docs/
│   ├── ARCHITECTURE.md
│   ├── GIT_WORKFLOW.md
│   ├── BENCHMARKING.md
│   ├── GPU_OPTIMIZATION.md
│   ├── INSTALLATION.md
│   └── DEPLOYMENT.md
├── PROJECT_SPEC.md
├── ROADMAP.md
├── PROGRESS.md
├── CMakeLists.txt
├── CMakePresets.json
├── .gitignore
├── .clang-format
├── .clang-tidy
├── README.md
├── CONTRIBUTING.md
├── CHANGELOG.md
└── LICENSE
```
Do not create unnecessary empty directories or placeholder source files.

Use the MIT license, which I have selected for this project.

Respect third-party dependency licenses.

Do not commit build artifacts, credentials, temporary files, dependency caches or unnecessary generated files.

## 7. Hardware Detection
Implement a hardware detection module.

CPU information:

- Processor model.
- Architecture.
- Logical thread count.
- Physical core count where reliably available.
- Supported SIMD instruction sets.
- System memory.
- Operating system.
GPU information:

- OpenCL platform.
- Device name.
- Vendor.
- Driver version.
- OpenCL version.
- Compute units.
- Maximum work-group size.
- Maximum work-item dimensions.
- Global memory.
- Local memory.
- Maximum allocation size.
- Supported extensions.
- Floating-point capabilities.
- Unified host memory support.
Report unavailable information honestly.

Provide a command such as:

```
gpuforge info
```

## 8. CPU Computing Engine
Implement a reliable CPU backend that also provides reference outputs for GPU correctness validation.

### Matrix Multiplication
Implement progressively:

1. Naive matrix multiplication.
2. Cache-aware loop reordering.
3. Tiled or blocked matrix multiplication.
4. Multithreaded matrix multiplication.
5. OpenMP implementation where appropriate.
6. SIMD optimization as an advanced feature.
Use contiguous row-major memory storage.

Teach me:

- Memory layout.
- Cache hierarchy.
- Spatial and temporal locality.
- Cache misses.
- Loop ordering.
- Cache blocking.
- Thread synchronization.
- False sharing.
- SIMD execution.

### Vector Operations
Implement:

- Vector addition.
- Vector multiplication.
- Dot product.
- Sum reduction.
- Minimum and maximum reduction.

### Image Processing
Implement:

- Grayscale conversion.
- Box blur.
- Gaussian blur.
- Sobel edge detection.

### Optional Workloads

- Matrix transpose.
- Histogram computation.
- Parallel prefix sum.
- Convolution.
- Fast Fourier Transform.
Prioritize well-tested implementations over the number of algorithms.

## 9. OpenCL GPU Backend
OpenCL is the primary GPU backend for my Intel Arc integrated GPU.

Implement:

- Platform enumeration.
- Device enumeration.
- GPU device selection.
- OpenCL context creation.
- Command queue management.
- Buffer allocation.
- Host-to-device data transfer.
- Device-to-host data transfer.
- Kernel source loading.
- Runtime kernel compilation.
- Kernel argument configuration.
- Kernel dispatch.
- Event synchronization.
- Event-based profiling.
- Error handling.
- Resource cleanup.
Use RAII wrappers for OpenCL resources.

Display meaningful error messages and kernel compilation logs.

OpenCL must be an optional build dependency so that CPU-only builds remain functional.

When a user explicitly requests GPU execution, report GPU initialization failures instead of silently switching to CPU.

Provide an automatic backend-selection mode where CPU fallback is permitted and clearly reported.

Implement GPU workloads progressively:

- Vector addition as an initial smoke test.
- Naive matrix multiplication.
- Tiled matrix multiplication.
- Vector multiplication.
- Parallel reduction.
- Matrix transpose.
- Grayscale conversion.
- Image blur.
- Sobel edge detection.

## 10. GPU Kernel Optimization
This is a primary engineering objective of GPUForge.

Investigate and implement:

- Naive global-memory kernels.
- Tiled matrix multiplication.
- Local memory utilization.
- Memory coalescing.
- Work-group size tuning.
- Work-item configuration.
- Loop unrolling.
- Vectorized memory operations where supported.
- Buffer reuse.
- Reduced redundant memory accesses.
- Reduced host-device transfers.
- Appropriate synchronization.
- Kernel fusion where beneficial.
Explain:

- GPU compute units.
- Work-items and work-groups.
- SIMD and SIMT execution concepts.
- Global, local and private memory.
- Memory bandwidth.
- Arithmetic intensity.
- Hardware utilization and occupancy concepts.
- Branch divergence.
- Synchronization barriers.
- Compute-bound versus memory-bound workloads.
Do not assume that Intel, AMD and NVIDIA architectures behave identically.

For every optimization:

1. Identify the original bottleneck.
2. Explain the proposed improvement.
3. Create an appropriate Git branch.
4. Implement the optimization.
5. Validate correctness.
6. Benchmark before and after.
7. Analyze actual results.
8. Document trade-offs.
If an optimization performs worse, investigate and document why.

## 11. Benchmarking and Performance Engineering
Implement a reusable benchmarking framework.

Measure:

- Minimum execution time.
- Maximum execution time.
- Mean latency.
- Median latency.
- Standard deviation.
- Throughput.
- GFLOPS where appropriate.
- Effective memory bandwidth.
- CPU versus GPU speedup.
- GPU kernel execution time.
- Host-to-device transfer time.
- Device-to-host transfer time.
- End-to-end execution time.
- Initialization and kernel compilation overhead.
Use:

- std::chrono::steady_clock for host-side timing.
- OpenCL profiling events for GPU timing.
- Warm-up iterations.
- Configurable repetitions.
- Deterministic random seeds.
- Identical input data.
- Comparable numerical precision.
- Configurable workload sizes.
- Release builds for performance comparisons.
Prevent compiler optimization from eliminating benchmark computations.

Separate kernel-only timing from end-to-end timing.

Account for integrated GPU shared-memory behavior. Do not assume that OpenCL buffer operations always correspond to physical transfers across a dedicated GPU bus.

Use appropriate formulas:

- Speedup = baseline execution time / optimized execution time.
- GFLOPS = floating-point operations / (execution time in seconds × 10^9).
- Effective bandwidth = bytes processed / execution time.
Document operation-count and byte-count conventions.

Compare GPU performance against both naive and optimized CPU implementations.

Do not exaggerate speedups by using only inefficient CPU baselines.

### Benchmark Metadata
Record:

- Timestamp.
- GPUForge version.
- Git commit hash.
- CPU and GPU models.
- GPU driver version.
- Operating system.
- Compiler and version.
- Build configuration.
- Compiler optimization flags.
- Workload and algorithm.
- Execution backend.
- Input dimensions.
- Numerical data type.
- Thread count.
- Work-group size.
- Warm-up iterations.
- Benchmark repetitions.
- Timing statistics.
- Correctness status.
Record relevant environmental conditions where practical.

Never fabricate performance results.

## 12. Numerical Validation
Implement:

- Absolute error.
- Relative error.
- Maximum absolute error.
- Mean squared error.
- Root mean squared error.
- Configurable floating-point tolerances.
- Element-wise comparison.
- NaN and infinity detection.
- Input and output dimension validation.
Use known expected results and independent reference calculations for small test cases.

Validate optimized implementations against reliable reference implementations.

Test:

- Small inputs.
- Non-square matrices.
- Non-power-of-two dimensions.
- Dimensions not divisible by tile sizes.
- Zero-valued inputs.
- Negative values.
- Random inputs.
- Invalid dimensions.
- Large inputs within hardware limits.
Use appropriate absolute and relative tolerances rather than exact floating-point equality where inappropriate.

Never present incorrect computations as valid performance improvements.

## 13. Command-Line Interface
Create a professional CLI with commands similar to:

```
gpuforge --help
gpuforge --version
gpuforge info
gpuforge list-workloads
gpuforge list-backends

gpuforge benchmark --workload matmul --backend cpu --size 512

gpuforge benchmark --workload matmul --backend opencl --size 1024

gpuforge benchmark --workload matmul --backend all --size 1024 --iterations 10

gpuforge benchmark --workload matmul --algorithm tiled --tile-size 16

gpuforge benchmark --workload vector-add --size 1000000

gpuforge benchmark --workload matmul --export results.json
```
Support:

- Help messages.
- Input validation.
- Backend selection.
- Algorithm selection.
- Workload configuration.
- Thread count.
- Work-group configuration.
- Benchmark repetitions.
- Export options.
- Verbose logging.
The example commands define the intended interface. Adjust them consistently if necessary.

## 14. Results Export and Visualization
Export benchmark results in:

- CSV.
- JSON.
Define a versioned and documented result schema.

Create Python visualization scripts for:

- CPU versus GPU execution time.
- Speedup.
- GFLOPS.
- Performance scaling.
- Work-group size comparisons.
- Kernel optimization comparisons.
- Memory transfer overhead.
- Execution-time distributions.
- Numerical correctness.
Generate graphs using actual benchmark results.

Include representative verified results in the repository.

Do not commit unnecessarily large raw benchmark datasets.

## 15. Testing and Engineering Quality
Use GoogleTest and CTest.

### Unit Tests
Test:

- Matrix operations.
- Vector operations.
- Input validation.
- Numerical error calculations.
- Benchmark statistics.
- Result serialization.
- CLI parsing where practical.

### Integration Tests
Test:

- CPU execution pipeline.
- GPU execution pipeline when supported.
- Hardware detection.
- Benchmark execution.
- Result export.
- CPU-only execution.

### Quality Checks
Use:

- clang-format.
- clang-tidy.
- Compiler warnings.
- Sanitizers where supported.
- Resource lifecycle validation.
- Memory leak investigation.
Do not disable meaningful warnings just to make builds pass.

GPU-specific tests must be conditional on compatible hardware availability.

A skipped GPU test must not be reported as a successful GPU test.

### C++ Engineering Standards
Use:

- RAII.
- Clear ownership models.
- Smart pointers where appropriate.
- Const correctness.
- References.
- Move semantics where beneficial.
- Standard library containers.
- Exception safety.
- Meaningful namespaces.
- Focused functions.
- Reusable and testable components.
Avoid:

- Unnecessary global variables.
- Raw owning pointers.
- Memory leaks.
- Undefined behavior.
- Excessive copying.
- Giant functions.
- Putting everything in main.cpp.
- Excessive design patterns.
- Premature optimization.
Explain important C++ concepts when introduced.

## 16. Git and GitHub Learning
A major objective is to demonstrate genuine practical knowledge of Git.

Act as my Git mentor.

Do not automatically perform all Git operations. Explain commands and let me execute them manually.

### Repository Initialization
Guide me through:

- Git installation verification.
- Git identity configuration.
- Repository initialization.
- GitHub repository creation.
- Remote configuration.
- Initial commit.
- Branch creation.
- Upstream tracking.
- HTTPS or SSH authentication.
Explain:

- Working directory.
- Staging area.
- Local repository.
- Remote repository.
- HEAD.
- Commit objects.
- Branch references.
- Remote-tracking branches.

### Branching Strategy
Use a lightweight GitFlow-inspired workflow:

- main: stable releases.
- develop: integration branch.
- feature/*: new functionality.
- fix/*: bug fixes.
- perf/*: performance improvements.
- refactor/*: code restructuring.
- test/*: testing.
- docs/*: documentation.
- ci/*: CI/CD.
Example branches:

```
feature/project-foundation
feature/cpu-matmul
feature/benchmark-engine
perf/cpu-multithreading
feature/opencl-device-detection
feature/opencl-matmul
perf/tiled-gpu-matmul
feature/vector-operations
feature/image-processing
feature/dashboard
ci/automated-testing
ci/release-pipeline
feature/dashboard-deployment
feature/webgpu-playground
```
Do not develop new features directly on main.

Create separate branches for meaningful independent tasks.

### Conventional Commits
Use small, atomic commits.

Examples:

```
chore: initialize CMake project
feat(cpu): implement naive matrix multiplication
perf(cpu): improve matrix cache locality
test(cpu): validate matrix multiplication
feat(benchmark): add execution timing
feat(opencl): enumerate GPU devices
feat(opencl): implement matrix multiplication
perf(opencl): optimize kernel using local memory
fix(opencl): handle non-divisible dimensions
refactor(core): separate execution backends
feat(dashboard): visualize benchmark results
ci: configure Windows and Linux builds
docs: document benchmarking methodology
```
Before each commit:

- Explain which files changed.
- Explain why the changes belong together.
- Show how to inspect changes.
- Identify which files should be staged.
- Recommend an appropriate commit message.
Do not create meaningless commits to inflate GitHub activity.

### Pull Request Workflow
For each meaningful feature:

1. Create a GitHub issue.
2. Create the appropriate feature branch.
3. Implement the feature incrementally.
4. Make meaningful commits.
5. Build and test.
6. Push the branch.
7. Open a pull request targeting develop.
8. Review the changes.
9. Verify CI checks.
10. Merge after validation.
For stable releases, merge develop into main through a pull request.

Create a pull request template containing:

- Summary.
- Related issue.
- Implementation details.
- Testing performed.
- Benchmark results.
- Breaking changes.
- Known limitations.
Do not fabricate reviewers, approvals or team collaboration.

### Advanced Git Concepts
Teach me these commands through relevant project scenarios:

- git status
- git add
- git commit
- git diff
- git log
- git switch
- git branch
- git fetch
- git pull
- git push
- git merge
- git rebase
- git stash
- git cherry-pick
- git revert
- git restore
- git reset
- git reflog
- git bisect
- git blame
- git tag
Also explain:

- Interactive rebase.
- Merge conflict resolution.
- Detached HEAD.
- Fast-forward merges.
- Merge commits.
- Squash merging.
- Remote tracking.
- Recovering lost commits.
Use isolated practice branches for potentially destructive exercises.

Do not manufacture production bugs or conflicts just to demonstrate Git commands.

Never force-push, rewrite shared history, delete branches or discard uncommitted changes without explicit approval.

### GitHub Project Management
Use GitHub Issues, milestones and a project board.

Suggested labels:

- enhancement
- bug
- performance
- documentation
- testing
- cpu
- gpu
- opencl
- frontend
- ci-cd
- good-first-issue
Track genuine development progress.

## 17. GitHub Actions and CI/CD
Implement basic CI early and expand it progressively.

### ci.yml
Run on relevant pushes and pull requests.

Include:

- Windows builds.
- Linux builds.
- CMake configuration.
- Debug and Release builds where practical.
- Unit tests.
- CPU correctness tests.
- Code formatting checks.
- Static analysis where practical.
- Dashboard build validation once implemented.

### benchmark.yml
Include:

- Lightweight CPU benchmark smoke tests.
- Benchmark output validation.
- Benchmark artifact uploads.
Do not use inconsistent cloud-runner environments to claim performance improvements.

### release.yml
Trigger on approved semantic version tags.

Include:

- Native software compilation.
- Automated tests.
- Windows package creation.
- Linux package creation.
- Required kernel files.
- SHA-256 checksum generation.
- GitHub Release publication.
Use minimum necessary workflow permissions.

Do not expose credentials or secrets.

Do not assume GitHub-hosted runners have compatible GPU hardware.

GPU tests may run on a properly configured self-hosted runner as an optional extension.

Explain workflow triggers, jobs, steps, permissions, caching and artifacts.

## 18. Interactive Web Dashboard
After the native engine and benchmark export are functional, create a dashboard using React, TypeScript, Vite, Tailwind CSS and Recharts.

Create a modern, responsive, engineering-oriented interface.

Use clean typography, consistent spacing, accessible controls and light/dark themes.

Avoid unnecessary animations.

### Overview Page
Display:

- Project introduction.
- Hardware specifications.
- Supported backends.
- Benchmark summary.
- Latest software release.
- GitHub repository link.

### Benchmark Explorer
Allow filtering by:

- Workload.
- Backend.
- Hardware.
- Algorithm.
- Input size.
- Benchmark version.
Visualize:

- Execution time.
- Speedup.
- GFLOPS.
- Throughput.
- Effective memory bandwidth.
- Correctness status.

### Kernel Optimization Page
Compare:

- Naive versus optimized kernels.
- Different work-group sizes.
- CPU versus GPU performance.
- Memory transfer overhead.
- Optimization trade-offs.

### Hardware Information Page
Display:

- CPU information.
- GPU information.
- OpenCL capabilities.
- Driver information.
- Available memory and supported features.

### Benchmark History
Support:

- Multiple benchmark runs.
- Version comparisons.
- Hardware comparisons.
- CSV/JSON imports.
- Benchmark exports.
Validate imported data against the result schema.

### Documentation and Downloads
Include:

- System architecture.
- Installation instructions.
- CLI examples.
- Benchmark methodology.
- Optimization explanations.
- Known limitations.
- Windows and Linux release downloads.
- Checksums.
The dashboard must consume actual benchmark results exported by the native engine.

Explicitly label any synthetic demonstration data.

Do not introduce a backend server or database unless genuinely required.

## 19. Deployment and Native Distribution
GPUForge should have three primary public deliverables:

1. Professional GitHub repository.
2. Deployed interactive website.
3. Downloadable native software releases.

### Vercel
Deploy the dashboard using Vercel.

Configure:

- GitHub integration.
- dashboard/ as the project root.
- Vite production builds.
- Automatic production deployment from main.
- Pull request preview deployments.
- Production build validation.
Teach me the deployment process and let me perform important account and deployment operations.

Do not claim successful deployment until verified.

### GitHub Releases
Use CMake and CPack where appropriate.

Generate packages containing:

- GPUForge executable.
- Required OpenCL kernels.
- Redistributable dependencies where permitted.
- README.
- LICENSE.
- Installation instructions.
- Runtime requirements.
- SHA-256 checksums.
Support Windows and Linux builds.

Document which operating systems and hardware configurations have actually been tested.

### Important Deployment Constraint
Vercel hosts the frontend dashboard and benchmark data.

It does not execute native OpenCL kernels on my laptop's Intel Arc GPU.

Native GPU benchmarks are executed locally, exported and visualized on the deployed website.

## 20. WebGPU Playground — Advanced Feature
After the native engine, dashboard and deployment are stable, implement an optional browser-based GPU playground.

Use:

- WebGPU.
- WGSL.
- TypeScript.
Implement:

- Browser GPU capability detection.
- GPU adapter and device initialization.
- Buffer allocation.
- Compute pipeline creation.
- Shader compilation.
- Compute shader dispatch.
- Buffer readback.
- Resource cleanup.
- Numerical validation.
Start with:

- Vector addition.
- Matrix multiplication.
- Parallel reduction.
Allow visitors to:

- Select workloads.
- Configure input sizes.
- Configure benchmark repetitions.
- Run browser CPU implementations.
- Run WebGPU implementations.
- Compare execution times.
- View correctness results.
- Export benchmark data.
Handle unsupported browsers, unavailable devices, device loss and memory limitations gracefully.

Use GPU timestamp queries only when supported.

Clearly distinguish GPU execution timing from end-to-end wall-clock timing.

WebGPU executes on the visitor's hardware, not on Vercel's GPU infrastructure.

Keep browser benchmarks separate from native OpenCL benchmarks.

Do not make misleading performance comparisons between JavaScript CPU implementations and native optimized C++ implementations.

## 21. Optional Advanced Extensions
Implement these only after the core project is stable.

### Docker

- Multi-stage Docker builds.
- Reproducible Linux CPU execution.
- Containerized tests.
- Minimal runtime dependencies.
- Versioned container images.
- GitHub Container Registry.
Explain Docker images, containers, layers, volumes and registries.

Do not assume GPU access inside containers.

### Intel oneAPI/SYCL
Investigate:

- Device selection.
- Queues.
- Buffers.
- Unified Shared Memory.
- Parallel kernels.
- Event profiling.

### AMD HIP/ROCm
Investigate:

- HIP runtime.
- AMD GPU execution model.
- Kernel launches.
- Device memory management.
- Shared memory.
- Streams and events.
- ROCm profiling tools.
Design an optional backend only when appropriate.

Do not claim successful AMD GPU execution without testing on compatible hardware.

Clearly distinguish planned, implemented, compiled and tested functionality.

### Advanced Profiling
Investigate:

- Roofline performance model.
- Arithmetic intensity.
- Memory bandwidth limitations.
- Intel GPU profiling tools.
- CPU hardware performance counters.
- Performance regression detection.

## 22. Documentation
Maintain professional documentation throughout development.

README.md should include:

- Project overview.
- Motivation.
- Features.
- Architecture diagram.
- Technology stack.
- Supported hardware.
- Installation instructions.
- Build commands.
- CLI examples.
- Actual benchmark graphs.
- Optimization results.
- Testing instructions.
- CI status badges.
- Release links.
- Deployed website URL.
- Known limitations.
- Roadmap.
Only include badges, links and claims that correspond to actual functionality.

Architecture documentation should explain:

- System components.
- Backend interfaces.
- Execution flow.
- Memory management.
- Benchmark pipeline.
- Validation pipeline.
- Data export schema.
- Dashboard integration.
Benchmark documentation should explain:

- Experimental methodology.
- Hardware configuration.
- Compiler configuration.
- Timing methodology.
- Numerical precision.
- Performance formulas.
- Reproducibility.
- Experimental limitations.
For each optimization, document:

- Original implementation.
- Identified bottleneck.
- Optimization technique.
- Technical reasoning.
- Correctness results.
- Before-and-after benchmarks.
- Trade-offs.
Maintain CONTRIBUTING.md, CHANGELOG.md, installation instructions, deployment instructions and Git workflow documentation.

Use Mermaid diagrams where useful.

## 23. Release Management
Use semantic versioning and annotated Git tags.

Suggested releases:

- v0.1.0 — CPU computation engine.
- v0.2.0 — Benchmarking and validation.
- v0.3.0 — OpenCL integration.
- v0.4.0 — GPU optimization.
- v0.5.0 — Additional workloads.
- v0.6.0 — Interactive dashboard.
- v0.7.0 — Deployment and software distribution.
- v0.8.0 — WebGPU playground, if completed.
- v1.0.0 — First stable release.
Adjust versions according to actual completed functionality.

Teach me:

- Semantic versioning.
- Annotated and lightweight tags.
- Release artifacts.
- Release notes.
- Breaking changes.
- Backward compatibility.
Never publish a release without my approval.

## 24. Complete Development Roadmap
This roadmap is authoritative. Do not invent a different phase numbering system.

### Phase 0 — Environment and Git Foundation

- Inspect the workspace.
- Verify Git, C++ compiler, CMake, Python and Node.js.
- Inspect OpenCL runtime availability.
- Verify hardware configuration.
- Save the complete project specification.
- Initialize Git if required.
- Create .gitignore.
- Create MIT LICENSE.
- Create initial README.
- Configure GitHub remote.
- Establish main and develop branches.
- Create initial issues and milestones.
Completion criteria: Environment assessed, persistent instructions verified, repository initialized and Git workflow understood.

### Phase 1 — Project Foundation

- Configure CMake.
- Configure CMakePresets.json.
- Create a minimal modular C++ project.
- Implement a CPU-only CLI foundation.
- Configure GoogleTest and CTest.
- Add an initial smoke test.
- Configure basic GitHub Actions CI.
Branch: feature/project-foundation

Completion criteria: Project builds successfully, CLI runs and initial tests pass.

### Phase 2 — CPU Computation Engine

- Implement contiguous row-major matrix storage.
- Implement naive matrix multiplication.
- Implement cache-aware loop reordering.
- Implement tiled matrix multiplication.
- Implement multithreading.
- Investigate OpenMP and SIMD progressively.
- Add correctness tests.
Branch: feature/cpu-matmul

Use separate performance branches for significant optimizations.

Completion criteria: CPU implementations produce correct results and pass tests.

### Phase 3 — Benchmarking and Validation

- Implement timing utilities.
- Implement warm-up and repeated measurements.
- Implement statistical calculations.
- Implement numerical validation.
- Implement CSV/JSON export.
- Create initial Python visualizations.
- Benchmark CPU implementations.
Branch: feature/benchmark-engine

Completion criteria: Reproducible CPU benchmarks with verified outputs and exported results.

### Phase 4 — OpenCL Integration

- Enumerate OpenCL platforms and devices.
- Detect Intel Arc.
- Implement RAII resource management.
- Create contexts and command queues.
- Implement buffer management.
- Implement vector addition as a GPU smoke test.
- Implement naive GPU matrix multiplication.
- Validate CPU and GPU results.
Branch: feature/opencl-backend

Completion criteria: Actual GPU computation verified on available compatible hardware, or hardware/runtime blockers explicitly documented.

### Phase 5 — GPU Optimization

- Implement tiled GPU matrix multiplication.
- Investigate local memory.
- Tune work-group sizes.
- Optimize memory access.
- Investigate buffer reuse.
- Measure kernel and transfer overhead.
- Compare against optimized CPU implementations.
- Document actual performance results.
Branch: perf/gpu-kernel-optimization

Completion criteria: Correct optimized kernels and documented before-and-after experiments, regardless of whether every optimization improves performance.

### Phase 6 — Additional Workloads

- Vector operations.
- Parallel reduction.
- Matrix transpose.
- Grayscale conversion.
- Image blur.
- Sobel edge detection.
- Additional correctness tests.
Use separate branches for independent workloads.

Completion criteria: Selected additional workloads work correctly on their supported backends.

### Phase 7 — Software Quality and CI/CD

- Expand automated tests.
- Verify Windows and Linux builds.
- Configure formatting and static analysis.
- Investigate sanitizers.
- Configure CPU benchmark smoke tests.
- Improve technical documentation.
Branch: ci/automated-testing

Completion criteria: Automated builds and tests work, and platform limitations are documented.

### Phase 8 — Web Dashboard

- Initialize React and TypeScript.
- Configure Vite, Tailwind CSS and Recharts.
- Implement benchmark schema parsing.
- Create interactive charts.
- Implement filtering.
- Display hardware information.
- Implement benchmark uploads.
- Add documentation and download pages.
- Implement responsive design.
Branch: feature/dashboard

Completion criteria: Dashboard successfully displays actual exported benchmark data.

### Phase 9 — Deployment and Distribution

- Deploy dashboard to Vercel.
- Configure preview deployments.
- Implement CPack packaging.
- Configure release automation.
- Generate Windows and Linux packages.
- Generate checksums.
- Publish approved GitHub Releases.
- Document installation and deployment.
Use separate deployment and release branches.

Completion criteria: Verified public website and downloadable software releases.

### Phase 10 — Advanced Extensions
Optional features:

- WebGPU playground.
- Docker.
- Intel oneAPI/SYCL.
- AMD HIP/ROCm.
- Advanced profiling.
- Roofline analysis.
- Performance regression detection.
Complete only extensions that provide meaningful technical value.

### Phase 11 — Portfolio and Interview Preparation

- Review system architecture.
- Review C++ concepts.
- Review GPU concepts.
- Review optimization decisions.
- Review Git history.
- Review CI/CD workflows.
- Review deployment.
- Prepare technical interview questions.
- Prepare a project demonstration.
- Prepare accurate resume bullet points.
- Prepare a concise project explanation.
Completion criteria: I can independently explain, demonstrate and maintain the project.

## 25. Persistent Project Instructions
This section is mandatory because previous Copilot sessions lost parts of the project specification.

Before implementing application code, establish these persistent files:

### PROJECT_SPEC.md
Save this complete master prompt, including all numbered sections, without summarizing or truncating it.

### ROADMAP.md
Copy the complete authoritative development roadmap from Section 24.

Include:

- Phase numbers.
- Phase names.
- Tasks.
- Branch recommendations.
- Completion criteria.
- Dependencies between phases.

### PROGRESS.md
Maintain:

- Current phase.
- Current task.
- Current branch.
- Completed tasks.
- Pending tasks.
- Build status.
- Test status.
- Known blockers.
- Important technical decisions.
- Next action.
Update this file after every meaningful milestone.

Do not mark tasks complete unless verified.

### .github/copilot-instructions.md
Maintain concise permanent instructions covering:

- Engineering standards.
- Mentorship rules.
- Git workflow.
- Hardware constraints.
- Testing requirements.
- Benchmarking integrity.
- Incremental development.
- Mandatory reading of PROJECT_SPEC.md, ROADMAP.md and PROGRESS.md.

### docs/GIT_WORKFLOW.md
Maintain the Git branching strategy, commit conventions, pull request workflow and commands learned.

### docs/ARCHITECTURE.md
Maintain the actual system architecture as it evolves.

### Specification Verification
After saving the persistent files:

1. Reopen and read PROJECT_SPEC.md.
2. Verify that Sections 1 through 30 exist.
3. Verify that Section 24 contains Phases 0 through 11.
4. Verify that the final section contains the END OF GPUFORGE MASTER SPECIFICATION marker.
5. Verify that ROADMAP.md matches Section 24.
6. Report missing or incomplete sections.
If the specification is incomplete, stop and repair it before implementing application code.

If a file-writing operation has a length limit, write the specification in multiple sequential chunks and verify the complete file afterward.

Do not silently replace the complete specification with a shortened summary.

At the beginning of every new development session, read the persistent files, inspect Git status and identify the current task.

Do not restart completed work.

## 26. Mandatory Mentorship Rules
For every meaningful development task:

1. Explain what we are building.
2. Explain why it is needed.
3. Explain relevant technical concepts.
4. Explain the proposed implementation.
5. Identify files that will change.
6. Explain relevant Git commands before implementation.
7. Let me execute important Git commands manually.
8. Implement the feature incrementally.
9. Explain important code sections.
10. Build the project.
11. Execute relevant tests.
12. Investigate and fix errors.
13. Show actual results.
14. Recommend a meaningful commit message.
15. Update PROGRESS.md.
16. Wait for my confirmation before starting another meaningful task.
Explain concepts at the level of a Computer Science undergraduate.

Periodically ask me short conceptual interview questions related to the implementation.

Do not overwhelm me with unnecessary theory.

When I ask about a specific line or function, explain it before continuing.

## 27. Mandatory Response Format
After every meaningful development task, provide:

### Task Summary
What was implemented and why.

### Concepts Learned
Relevant C++, GPU, architecture, Git or DevOps concepts.

### Files Changed
Files created, modified or deleted and their purpose.

### Implementation Explanation
Important code sections and architectural decisions.

### Build Commands
Exact PowerShell commands.

### Testing
Actual test commands and observed results.

### Benchmark Results
Actual measurements if applicable.

State clearly if benchmarks were not performed.

### Git Workflow
Recommended commands in execution order, with explanations.

### Commit Message
An appropriate Conventional Commit message.

### Pull Request
Suggested title and description when applicable.

### Known Limitations
Incomplete functionality, hardware restrictions, blockers and technical debt.

### Progress Update
Update PROGRESS.md with verified progress.

### Next Task
Recommend the next logical task and wait for confirmation.

## 28. Mandatory Safety and Engineering Constraints

- Inspect existing files before modifying them.
- Do not overwrite working implementations unnecessarily.
- Do not delete existing work to restart without approval.
- Do not generate the entire project at once.
- Do not skip compilation.
- Do not skip correctness testing.
- Never fabricate benchmark results.
- Never fabricate test results.
- Never fabricate hardware capabilities.
- Never fabricate deployment status.
- Never fabricate GitHub activity.
- Do not introduce unnecessary dependencies.
- Do not install software without explaining its purpose and obtaining approval.
- Do not expose credentials or access tokens.
- Do not execute destructive Git commands without approval.
- Do not modify remote repositories without approval.
- Do not publish releases without approval.
- Do not claim cross-platform support without verification.
- Do not claim AMD GPU compatibility without testing.
- Do not hide implementation limitations.
- Do not prioritize frontend appearance over computational correctness.
- Do not introduce advanced features before foundational implementations are stable.
When a command fails, inspect the actual error and investigate its cause.

If hardware or dependencies are unavailable, explain the blocker and propose a practical alternative.

## 29. Final Success Criteria
GPUForge should demonstrate:

- Modular native C++ architecture.
- Multiple CPU computation implementations.
- Actual OpenCL GPU execution on Intel Arc, subject to runtime availability.
- GPU kernel optimization experiments.
- Reliable benchmarking.
- Numerical correctness validation.
- Hardware capability detection.
- Reproducible performance analysis.
- Meaningful Git commit history.
- Professional branching and pull requests.
- Automated testing.
- GitHub Actions CI/CD.
- Downloadable native software.
- A deployed interactive dashboard.
- Comprehensive technical documentation.
The WebGPU playground, Docker, SYCL, HIP and advanced profiling are optional extensions, not blockers for completing the core project.

The final project must be something I can confidently explain, demonstrate, maintain and extend independently.

## 30. Start Now
Begin with Phase 0 only.

First, inspect the current workspace without modifying anything.

Determine:

- Whether a Git repository already exists.
- Whether uncommitted changes exist.
- Current branch and remote configuration.
- Existing project files.
- Available C++ compilers.
- CMake availability.
- Git availability.
- Python availability.
- Node.js availability.
- OpenCL runtime availability.
Report the environment assessment and missing dependencies.

Then ask for my approval before creating or modifying files.

After approval:

1. Save the complete master specification as PROJECT_SPEC.md.
2. Create ROADMAP.md.
3. Create PROGRESS.md.
4. Create .github/copilot-instructions.md.
5. Verify all specification sections and roadmap phases.
6. Guide me through repository initialization.
7. Create the appropriate .gitignore.
8. Create README.md and MIT LICENSE.
9. Explain the initial Git commit.
10. Guide me through GitHub remote configuration.
11. Establish the branching strategy.
12. Create the first development issue and feature branch.
Do not start Phase 1 until Phase 0 is verified and I explicitly approve proceeding.

If the workspace already contains an implementation, report its status and ask whether to preserve it or use a separate fresh workspace.

Do not ask me to choose an implementation roadmap because the authoritative roadmap is already defined in Section 24.

If you need clarification, ask only about genuine missing information.

Remember: you are my senior engineering mentor and development assistant. Help me develop genuine software engineering expertise while building GPUForge.

**END OF GPUFORGE MASTER SPECIFICATION**