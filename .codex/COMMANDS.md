# CANN Runtime Procedure Manifest

Native procedure router for Codex.

## Native Surfaces

| Surface | Path / Mechanism |
|---------|------------------|
| Resident rules | `AGENTS.md` |
| Procedure directory | `.codex/commands/` |
| Workflow state | `.codex/workflow_state.json` |
| Native helpers | `.codex/git-hooks/` |
| Commit enforcement | `.codex/git-hooks/pre-commit` and `.codex/git-hooks/prepare-commit-msg` |

## Mandatory Procedures

| Procedure | Native file / command | Purpose | Allowed helpers |
|-----------|-----------------------|---------|-----------------|
| `/resume` | `.codex/commands/resume.md` | Session restart, state recalculation, and workflow mode report | `.codex/git-hooks/recalculate-state.cjs`, `.codex/git-hooks/set-workflow-mode.cjs` |
| `/workflow` | `.codex/commands/workflow.md` | Pause, activate, or inspect workflow enforcement on explicit user request | `.codex/git-hooks/set-workflow-mode.cjs` |
| `/test-unit` | `.codex/commands/test-unit.md` | Run relevant UT command and stamp authoritative evidence | `.codex/git-hooks/mark-test-pass.cjs` |
| `/review` | `.codex/commands/review.md` | Complete self-review and external review policy | `.codex/git-hooks/pre-commit --print-review-scope`, `.codex/git-hooks/mark-review-pass.cjs` |
| `/commit` | `.codex/commands/commit.md` | Repo-hygienic commit flow | `.codex/git-hooks/pre-commit` |
| `/optimize-harness` | `.codex/commands/optimize-harness.md` | Harness memory/workflow maintenance | `.codex/git-hooks/check-memory-integrity.cjs` |

## Conditional Procedures

| Procedure | Status | Activation condition |
|-----------|--------|----------------------|
| `/sync-memory` | omitted | REPO-ONLY memory mode has no auto-memory sync target |
| `/bypass-gate` | omitted | No active bypass-token consumer is enabled |
| `/test-router` | omitted | Multiple native test procedures are not active |
| `/test-perf` | omitted | Perf threshold workflow was deferred |
| `/test-audit` | omitted as command | Gate file `.codex/gates/test-audit.md` remains active as manual STOP gate |
| `/research` | omitted as command | Gate file `.codex/gates/research.md` remains active as manual STOP gate |
| `/sync-docs` | omitted | Documentation sync command was deferred to avoid premature infrastructure |

## STOP Gate References

| Trigger | Gate file / command | Native action | Active when |
|---------|---------------------|---------------|-------------|
| Unfamiliar Runtime subsystem | `.codex/gates/proactive-review.md` | Read docs, tests, memory, and existing patterns before implementation | always |
| Test code modified or non-unit tests ran | `.codex/gates/test-audit.md` | Arrange isolated test-quality audit or document limitation | test changes |
| New external library, ABI, FFI, raw bytes, or weak-typed integration | `.codex/gates/integration.md` | Inspect API, document gap, and design before implementation | integration changes |
| Fix did not work or domain behavior is uncertain | `.codex/gates/research.md` | Stop guessing and gather evidence | complex fixes |
| `git commit` | `/commit` and `.codex/gates/commit.md` | Run repo-hygienic commit flow through native git gate | always |

## Inactive Or Omitted Procedures

| Procedure | Status | Reason / replacement |
|-----------|--------|----------------------|
| `/bypass-gate` | omitted | Native enforcement can support bypass tokens only after explicit policy acceptance; no runnable bypass procedure is installed. |
| `/sync-memory` | omitted | REPO-ONLY memory is canonical in `memory/`; no second store exists. |

## Verification Checklist

- Every mandatory procedure file exists in `.codex/commands/`.
- Every active helper exists in `.codex/git-hooks/`.
- `AGENTS.md` links this manifest.
- `memory/MEMORY_INDEX.md` links this manifest.
- STOP gates referenced by `AGENTS.md` are listed here.
