---
description: "Mandatory code review. Use +1 fresh review plus +2 external or equivalent."
---
# Review — Code Review Protocol

Structured review for runtime changes. Multi-round until stable.

## Arguments
$ARGUMENTS — Scope such as `recent`, `milestone M1`, or `design design/decisions.md`

## Step 1: Determine Scope and Load Context

- `recent` means `git diff HEAD`
- `milestone M1` means the diff for that milestone's range
- `design ...` means review the design doc itself

Load:
- `PROJECT.md`
- `src/runtime/ARCHITECTURE.md`
- `design/decisions.md` when structure changed
- relevant tests under `tests/ut/`

## Step 2: +1 Fresh Review

Use a fresh subagent with `agents/reviewer.md` and the files under review.

## Step 3: +2 External Review

Preferred:
```bash
codex review --uncommitted
```

Fallback: run a second independent reviewer agent with the same scope.

## Step 4: Triage

Fix correctness, invariant, and coverage findings immediately. Defer only low-value style items with justification.

## Step 5: Re-Review

If the diff changed materially after fixes, re-run review.

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Reviewing without runtime context | Load architecture, design, and tests first |
| Treating one pass as enough | Re-review after meaningful fixes |
| Skipping external review | Use `codex review --uncommitted` or a second reviewer agent |
