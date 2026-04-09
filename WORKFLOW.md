# runtime — Workflow

## Implementation Cycle

Every code change follows this cycle. No shortcuts.

### Lite Cycle

`READ -> DESIGN -> TEST-WRITE (RED) -> IMPLEMENT (GREEN) -> TEST-RUN -> REVIEW`

1. **READ**: Read the target runtime code, neighboring call sites, and current tests before changing anything.
2. **DESIGN**: If the change alters structure or invariants, write/update the rationale in `design/` first.
3. **TEST-WRITE (RED)**: For behavior changes or bug fixes, add a failing test or reproducer first. For strict refactors, rely on existing tests and add coverage only where the refactor exposes a gap.
4. **IMPLEMENT (GREEN)**: Change the code until the intended tests pass.
5. **TEST-RUN**: Run local unit validation with `/test-unit`.
6. **REVIEW**: Run `/review recent` before commit or milestone handoff.
7. **STATE-UPDATE**: Record completed tests and both review passes in the repo-native workflow state commands.

## Principles

1. **Understanding > Speed**: read before editing.
2. **Tests are the spec**: do not delete or weaken tests to make a refactor pass.
3. **Save everything**: if a decision or bug pattern matters next session, write it down.
4. **Multi-round review by default**: fix findings and re-run review until stable.
5. **Evidence beats confidence**: build logs, grep results, and diffs outrank intuition.

## Skill Triggers

| Trigger | Invoke |
|---------|--------|
| Session start / compaction | `/resume` |
| Source edited | `/test-unit` |
| Ready for review | `/review recent` |
| Runtime design or behavior unclear | `/research <topic>` |
| Docs or memory may have drifted | `/sync-docs` |
| Milestone close or harness friction | `/optimize-harness quick\|full` |

## Review Protocol

`/review` is mandatory before commit.

| Who | What | How |
|-----|------|-----|
| +1 | Independent self-review | Fresh subagent using `agents/reviewer.md` |
| +2 | External review | `codex review --uncommitted`, or a second reviewer agent if unavailable |

If findings are fixed, re-run review on the updated diff.
After each review pass, record it natively:
- `scripts/harness/record-review.sh self recent <round>`
- `scripts/harness/record-review.sh external recent <round>`

## Project Planning

See `.claude/workflow/planning.md` for milestone structure and expectations.

## Hook Enforcement

Git-native enforcement lives in `.githooks/pre-commit`.
See `.claude/workflow/hooks-detail.md` for the workflow state file and enforcement details.

## Memory Sync Rule

Repo `memory/` is the source of truth for this setup. When Tier 0 or Tier 1 files change, keep `memory/` and all references current in the same session.
