# GPUForge Git Workflow

## Branches

- `main`: stable, reviewed state.
- `develop`: integration state for completed features.
- `feature/*`: new features and workloads.
- `perf/*`: performance optimization experiments.
- `ci/*`: build and automation improvements.
- `fix/*`, `test/*` and `docs/*`: corrections, tests and documentation.

CI runs on pushes to these branches and pull requests targeting `develop`
or `main`. Phases 6 and 7 share `feature/additional-workloads` by approval.

## Commit convention

Use Conventional Commits:

- `feat: ...`
- `fix: ...`
- `docs: ...`
- `test: ...`
- `perf: ...`
- `ci: ...`
- `chore: ...`

## Pull request flow

1. Create a branch from `develop`.
2. Implement and test one focused change.
3. Review the diff and update documentation.
4. Open a pull request into `develop`.
5. Merge only after CI and verification.

## Protected commands

Do not use `git reset --hard`, force-push, or destructive cleanup without
explicit approval.
