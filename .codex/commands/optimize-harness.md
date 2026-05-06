---
description: "Maintain harness memory, procedures, and gates."
---

# Optimize Harness

Use `quick` for routine cleanup and `full` at milestone boundaries.

## Quick

1. Read `memory/memory_consolidation.md`.
2. Run the memory integrity helper:

```bash
MEMORY_INTEGRITY_SOURCE=worktree \
node ".codex/git-hooks/check-memory-integrity.cjs"
```

3. Check `memory/MEMORY_INDEX.md` for stale pointers.
4. Merge duplicate gotchas and lessons.
5. Verify `.codex/COMMANDS.md` matches `.codex/commands/`.

## Full

Also review `WORKFLOW.md`, `AGENTS.md`, `PROJECT.md`, `dev_notes/captains_log.md`, and `dev_notes/session_state.md`. Keep procedures small and remove inactive-looking commands that have no enforcement consumer.
