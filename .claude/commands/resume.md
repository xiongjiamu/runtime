# Resume Session — Stream Refactoring

Recover context after session start or context compaction.

## Steps

1. Read `MEMORY.md` (always-loaded tier 0)
2. Read `dev_notes/session_state.md` (current milestone and phase)
3. Read `dev_notes/captains_log.md` (last ~50 lines for recent narrative)
4. Confirm build works: run a quick build check
5. State current situation and ask for direction

## Context Recovery After Compaction

If you just experienced context compaction:
1. Do NOT try to remember what you were doing — read the files
2. The files are the ground truth, not your memory
3. Check `dev_notes/captains_log.md` for the most recent entry
4. Resume from the last documented state

## Previous Project Reference

If you need to understand the stream architecture or prior refactoring decisions,
consult `src/runtime/refactoring_notes/` — especially:
- `MASTER_PLAN.md` for the vision
- `FINAL_PROJECT_SUMMARY.md` for what was achieved
- `PENDING_QUESTIONS.md` for open questions
