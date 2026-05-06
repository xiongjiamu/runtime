# CANN Runtime - Project Context

Shared context for coding agents. Facts live here; operating rules live in
`AGENTS.md`, `WORKFLOW.md`, and `.codex/COMMANDS.md`.

## Project Identity

- **What**: Runtime is the CANN runtime component for Ascend NPU user-facing ACL runtime APIs and core runtime implementation.
- **Language**: C/C++ with CMake and Bash build scripts; Python is used for build/sign/document helpers.
- **Success**: Code builds with `bash build.sh`, relevant UT commands pass, API/docs/examples stay aligned, and review/test evidence is recorded before commit.
- **Reference**: No separate reference codebase is selected. Use in-repo `docs/`, `include/`, `src/`, `tests/`, and `example/` as the authoritative references.

## Project Paths

### Harness

| Role | Path | Native? | Purpose |
|------|------|---------|---------|
| Resident rules | `AGENTS.md` | yes | Codex auto-loaded standing directives plus existing Runtime repo guidance |
| Workflow | `WORKFLOW.md` | project | Full implementation cycle and review/test policy |
| Shared context | `PROJECT.md` | project | Project facts and path taxonomy |
| Procedures | `.codex/commands/` | yes | Codex-native procedure discovery |
| Procedure manifest | `.codex/COMMANDS.md` | yes | Router for procedures, helpers, and STOP gates |
| Workflow state | `.codex/workflow_state.json` | yes | Repo-local gate state written by helper scripts |
| Enforcement | `.codex/git-hooks/` | yes | Native git gate plus preserved Git LFS hooks |
| Runtime hooks | none | no | Codex runtime hooks are not enabled because no native firing proof is available |
| Memory | `memory/MEMORY.md` | project | REPO-ONLY memory pointer and retrieval index |

### Collision Plan

- `AGENTS.md` existed before init. Harness content is appended under a marked section; existing Runtime guidance is preserved.
- `.codex/` was missing before init and is harness-owned.
- `.opencode/` and `.claude/` existed before init. They are preserved byte-for-byte unless a later explicit task targets them.
- `.git/hooks` contained Git LFS hooks. The active hook path is `.codex/git-hooks/`, and the LFS hook scripts are copied there so checkout, merge, commit, and push behavior remains available.

### Document Taxonomy

| Document | Path | Write When |
|----------|------|------------|
| Product and API docs | `docs/` | Public behavior, API reference, developer guide, examples |
| Source code | `src/`, `include/`, `pkg_inc/` | Runtime implementation and public/internal headers |
| Examples | `example/` | User-facing sample workflows |
| Unit tests | `tests/ut/` | Module-level behavior and regression coverage |
| Test plan | `tests/ut/TEST_PLAN.md` | UT inventory, commands, and evidence expectations |
| Design notes | `design/` | Cross-module rationale and future design decisions |
| Memory | `memory/` | Durable facts, gotchas, and retrieval index |
| Session notes | `dev_notes/` | Activation records, current state, test logs, review evidence |

## Key Metrics

- **Tests**: UT modules are mapped in `tests/build_ut.sh`; exact count is maintained per test run in `tests/ut/TEST_PLAN.md`.
- **Milestones**: M0 harness foundation.

## Enforcement Capability

| Layer | Runtime Coverage | Trust Boundary |
|-------|------------------|----------------|
| Real-time hook | none active for Codex | No prompt/tool/compact event was proven in this runtime |
| Commit-time gate | `.codex/git-hooks/pre-commit` and `.codex/git-hooks/prepare-commit-msg` | Enforces staged-scope unit evidence, +1/+2 review evidence, memory integrity, and protected-surface regexes |
| Procedure-only checks | `.codex/commands/*.md` | Depend on the agent invoking the procedure; commit gate verifies the evidence for protected staged content |

Local Git hooks cannot stop a user who rewires `core.hooksPath` before running Git. That is a local-trust boundary; use protected branches, CI, or server-side hooks for stronger enforcement.

## Code Conventions

- Follow Google-style C++ formatting through the repository `.clang-format`.
- Keep CANN Runtime public API stability in `include/external/acl/`.
- Tests are the spec. Do not weaken existing tests to pass; add new regression tests for behavior changes.
- Build: `bash build.sh`.
- Default UT template: `CANN_3RD_LIB_PATH=output/third_party bash tests/build_ut.sh --ut=acl --target=ascendcl_utest -c --cann_3rd_lib_path=output/third_party`.
