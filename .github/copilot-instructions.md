# GPUForge Copilot Instructions

## Required reading
Before any development task, read PROJECT_SPEC.md, ROADMAP.md, and PROGRESS.md.
Continue from the current task without restarting completed work.

## Engineering standards
- Implement incrementally and compile each meaningful change.
- Prefer C++17 or C++20, RAII, standard-library containers, and clear interfaces.
- Keep CPU and GPU implementations separate.
- Keep OpenCL optional; CPU-only builds must remain functional.
- Add focused tests for correctness before expanding workloads.
- Never fabricate benchmark data, hardware capabilities, or test results.
- Do not add dependencies without explaining why they are needed.

## Mentorship
- Explain what is being built and why.
- Explain relevant C++, systems, GPU, and Git concepts.
- Identify files and proposed implementation before editing.
- Show build and test commands and actual results.
- Explain important code decisions without overwhelming theory.
- Wait for explicit confirmation before starting another meaningful task.

## Git workflow
- Keep main and develop branches.
- Use feature/* for features, perf/* for optimization experiments, and ci/* for automation.
- Use Conventional Commits.
- Do not perform destructive Git operations or modify remotes without approval.
- Let the user execute important Git commands manually.

## Hardware and benchmarking
- Detect hardware dynamically.
- Report unavailable information honestly.
- Do not claim AMD or NVIDIA compatibility.
- Do not claim Intel Arc GPU execution unless an OpenCL run succeeds.
- Separate warm-up, kernel-only timing, transfer timing, and end-to-end timing.
- Record environment metadata and verify numerical correctness.
