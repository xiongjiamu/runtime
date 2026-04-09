---
description: "Start every session here. Recover context, verify environment, and set direction."
---
# Resume — Session Continuity

Recover working context after session start or compaction.

## Arguments
$ARGUMENTS — Optional: `compact` to skip build/test and focus on context only

## Phase 1: Context Recovery

### Step 1: Load State
- Read `dev_notes/session_state.md` first.
- Read the latest section header and bullets from `dev_notes/captains_log.md`.

### Step 2: Load Memory Context
- Read `memory/MEMORY.md`.
- Read `memory/MEMORY_INDEX.md`.
- Preload only the files relevant to the next task.

## Phase 2: Environment Verification

### Step 3: Git State
```bash
git status -s | head -20
git log --oneline -5
```

### Step 4: Build
Skip when `$ARGUMENTS` is `compact`.

```bash
bash build.sh --cann_3rd_lib_path=third_party
```

### Step 5: Test Baseline
Skip when `$ARGUMENTS` is `compact`.

```bash
bash tests/build_ut.sh --ut=runtime -c --cann_3rd_lib_path=third_party
```

### Step 6: Tooling Health
```bash
for f in .claude/hooks/workflow/*.cjs; do node -c "$f"; done
```

If `.claude/workflow_state.json` is stale, reset it before starting new code work.

## Phase 3: Direction

Report:
1. Current milestone and phase
2. What was completed last session
3. Uncommitted state
4. Memory files to preload
5. Proposed next step

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Skipping resume | Always start here after a break |
| Treating a broken build as normal | Fix or record it before new work |
| Loading all memory files | Use `MEMORY_INDEX.md` to target reading |
