# Runtime Memory Index

Use this file as the retrieval router. Match task keywords to the smallest useful memory file.

| Cue | Read | Why |
|-----|------|-----|
| startup, resume, current state, compaction | `memory/MEMORY.md`, `dev_notes/session_state.md`, `dev_notes/captains_log.md` | Recover active context |
| procedure, command, gate, helper, workflow state | `.codex/COMMANDS.md`, `WORKFLOW.md`, `.codex/workflow_state.json` | Know the active harness surface |
| build, package, compile | `PROJECT.md`, `README.md`, `build.sh` | Build commands and outputs |
| unit test, UT, gtest, coverage | `tests/ut/TEST_PLAN.md`, `tests/build_ut.sh`, `README.md` | Test command and module mapping |
| API behavior, ACL, runtime docs | `docs/`, `include/external/acl/`, `src/acl/` | Public contract and implementation |
| memory, stream, event, task, device, context | `docs/02_dev_guide/`, `docs/03_api_ref/`, `src/runtime/` | Runtime domain behavior |
| examples, usage, quickstart | `example/`, `docs/01_quick_start/` | User-facing usage evidence |
| gotcha, repeated failure, pitfall | `memory/gotchas.md` | Prevention rules |
| memory layout, memory rules, indexing | `memory/architecture.md`, `memory_system.md` | Retrieval and write policy |
| content type, feedback, privacy | `memory/content_contracts.md`, `memory/feedback_README.md` | Decide where durable notes belong |
| harness cleanup, consolidation, optimization | `memory/memory_consolidation.md`, `.codex/commands/optimize-harness.md` | Keep memory small and useful |

When adding a new durable memory file, add a row here in the same commit.

## Topic: Runtime API Surface

Keywords: `acl`, `aclrt`, `include/external/acl/`, `src/acl/`, `docs/03_api_ref/`

Read `include/external/acl/`, `src/acl/`, and `docs/03_api_ref/` before changing public ACL runtime behavior.

## Topic: Unit Test Routing

Keywords: `UT`, `gtest`, `tests/build_ut.sh`, `ut_path_map`, `ascendcl_utest`

Read `tests/ut/TEST_PLAN.md` and `tests/build_ut.sh` before selecting a unit-test command.

## Topic: Harness Gate State

Keywords: `.codex/workflow_state.json`, `pre-commit`, `mark-test-pass.cjs`, `mark-review-pass.cjs`

Read `.codex/COMMANDS.md` and `.codex/commands/` before updating workflow state or gate behavior.
