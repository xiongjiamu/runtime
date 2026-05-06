---
description: "Recover context, verify environment, and report next direction."
---

# Resume

Use this at session start or after context compaction.

## Steps

1. Read `dev_notes/session_state.md` and the latest entry in `dev_notes/captains_log.md`.
2. Read `memory/MEMORY.md` and `memory/MEMORY_INDEX.md`; load only memory files that match the current task.
3. Inspect git state:

```bash
git status -s | head -20
git log --oneline -5
```

4. Recalculate stale state without clearing review or memory debt:

```bash
if [ -f ".codex/workflow_state.json" ]; then
  WORKFLOW_STATE_PATH=".codex/workflow_state.json" \
  node ".codex/git-hooks/recalculate-state.cjs"
fi
```

5. Report workflow mode without changing it:

```bash
WORKFLOW_STATE_PATH=".codex/workflow_state.json" \
node ".codex/git-hooks/set-workflow-mode.cjs" status
```

6. Verify helper syntax when working on harness files:

```bash
for f in .codex/git-hooks/*.cjs; do node -c "$f"; done
```

## Output

Report milestone, last session, uncommitted work, matched memory pointers, workflow enforcement mode, and proposed direction. Wait for user confirmation before starting a new implementation task.
