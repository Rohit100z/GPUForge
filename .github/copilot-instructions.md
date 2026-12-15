# GPUForge Copilot Instructions

## Required reading
- Before development, read PROJECT_SPEC.md, ROADMAP.md, and PROGRESS.md.
- Inspect the current branch, worktree status, and existing implementation before changing files.
- Continue from the current task; do not restart completed work.

## Accelerated development workflow
- Work autonomously through all milestones in the explicitly approved phase; do not stop for approval between routine tasks.
- Implement incrementally, review changes for correctness and maintainability, and build/test after each meaningful milestone.
- Investigate and resolve routine compilation, testing, and configuration failures; never skip tests or fabricate results.
- Keep PROGRESS.md updated with verified state, test results, commits, and blockers.
- Create atomic Conventional Commits after successful verification. Stage only files relevant to that commit.
- The user authorizes pushing the active feature branch. Monitor hosted CI when tools and permissions allow, and fix and reverify failures.
- Avoid repeating explanations of familiar Git, CMake, and testing concepts. Explain new technical concepts concisely in the final report.

## Approval boundaries
Stop and request user input only for a major architectural decision, destructive Git operation, system-wide installation/configuration, significant unresolved blocker, or phase completion.
- Never force-push, merge a pull request, delete branches, modify `main` directly, or begin a new phase without explicit approval.
- Do not commit unrelated or unverified work. Do not expose credentials or secrets.

## Engineering standards
- Prefer C++17, RAII, standard-library containers, clear interfaces, and const-correctness.
- Keep CPU and GPU implementations separate; OpenCL must remain optional.
- Add focused correctness tests before expanding functionality.
- Preserve existing behavior and architecture unless the approved task requires a change.
- Surface errors explicitly; avoid silent fallbacks and success-shaped failures.
- Do not add dependencies without explaining why they are necessary.

## Branch and Git workflow
- Keep `main` and `develop` stable; develop approved work on the selected feature branch.
- Use `feature/*` for functionality, `perf/*` for independent optimization experiments, and appropriate `fix/*`, `test/*`, `docs/*`, or `ci/*` branches.
- Use small, atomic Conventional Commits. Push only the active feature branch when authorized.
- Never rewrite shared history or perform destructive Git operations without explicit approval.

## Hardware and benchmarking
- Detect capabilities dynamically and report unavailable information honestly.
- Do not claim AMD/NVIDIA compatibility or Intel Arc execution without actual verification.
- Do not introduce benchmark infrastructure before its roadmap phase; never fabricate measurements.
- Separate correctness results from performance claims and record the actual tested environment.
