# Gate 5: Proactive Review Before Unfamiliar Territory

Triggered when you are about to write code in a runtime subsystem you have not read this session or do not understand well.

## Action Required

1. Read the relevant code and nearby tests.
2. Read `src/runtime/ARCHITECTURE.md`.
3. Search `memory/gotchas.md` for relevant keywords.
4. If the change is structural, read `design/decisions.md`.
5. Only then start implementation.

## Why This Exists

Most refactor regressions come from misunderstanding surrounding invariants, not from syntax mistakes.
