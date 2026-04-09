# Skill Template: resume
# Pattern: Procedure
#
# PORTING INSTRUCTIONS:
# 1. Replace ALL {placeholder} variables with project-specific values
# 2. Adapt hook health check for your platform (Claude Code, git hooks, CI)
# 3. Save to .claude/commands/resume.md (or platform equivalent)
#
# FIXED NAMES (do not rename):
#   MEMORY.md, MEMORY_INDEX.md, captains_log.md, session_state.md
#
# This template is NOT ready to use as-is. It must be adapted.

---
description: "Start every session here. Recovers context, verifies environment, sets direction."
---
# Resume — Session Continuity

Recover working context after session start or context compaction. Three phases:
context recovery, environment verification, direction setting.

## Arguments
$ARGUMENTS — Optional: "compact" (after compaction — skip build/test, focus on context)

---

## Phase 1: Context Recovery

### Step 1: Load State
Read the latest entries from the two fixed narrative files:

- **`{dev_notes}/session_state.md`** (first ~60 lines) — current milestone, latest 1-2 sessions.
  Newest entries at top. Extract: phase, what's done, what's next.
- **`{dev_notes}/captains_log.md`** (first ~30 lines) — latest entry header + key facts only.
  Do NOT load the full log. MEMORY_INDEX.md has topic pointers for deeper dives.

### Step 2: Load Memory Context
The 5-tier memory system is how this harness preserves knowledge across sessions:

| Tier | File | Action |
|------|------|--------|
| T0 | `MEMORY.md` | If auto-loaded by platform, scan for status. Otherwise, read from `{memory}/MEMORY.md`. |
| T1 | Files listed in MEMORY.md | Note which are relevant for upcoming work. |
| T0 | `MEMORY_INDEX.md` | Read topic index. Identify which T1-T4 files to preload based on what's next (from Step 1). |

Don't load everything — load what's relevant. The index IS the query layer.
On platforms without auto-memory, start by reading `{memory}/MEMORY.md` manually.

---

## Phase 2: Environment Verification

### Step 3: Git State
```bash
git status -s | head -20
git log --oneline -5
```
Note: uncommitted changes, WIP branches, recent commits.

### Step 4: Build
```bash
{build_command}
```
If build fails: fix before proceeding. Stale build = stale mental model.
Skip if `$ARGUMENTS` = "compact".

### Step 5: Test Baseline
```bash
{test_command}
```
Confirm all tests pass before new work. A red baseline means the last session left debt.
Skip if `$ARGUMENTS` = "compact".

### Step 6: Tooling Health
Verify the enforcement layer is functional. A broken enforcement layer fails silently —
everything looks normal while nothing is enforced.

{hook_health_check}

**If any check fails: fix IMMEDIATELY before any other work.**

### Step 6b: Clear Stale State
Check workflow state file for stale data from a prior session:
```bash
# Check if workflow state has stale edit tracking from a previous session
if [ -f ".claude/workflow_state.json" ]; then
  python3 -c "
import json, datetime
state = json.load(open('.claude/workflow_state.json'))
last = state.get('last_edit', '')
if last:
    age = (datetime.datetime.now() - datetime.datetime.fromisoformat(last.replace('Z','+00:00').replace('+00:00',''))).total_seconds()
    if age > 7200:  # older than 2 hours
        print('STALE: workflow state is from a prior session — resetting')
        state.update({'dirty': False, 'edit_count': 0, 'review_pending': False, 'test_code_pending_audit': False, 'remote_test_pending_audit': False, 'perf_source_dirty': False})
        json.dump(state, open('.claude/workflow_state.json','w'), indent=2)
    else:
        print('OK: workflow state is current')
"
fi
```
Stale state causes false blocks: commit gate rejects because `review_pending` was set
in a prior session that ended before review happened.

---

## Phase 3: Direction

### Step 7: Set Direction
Report to user:
1. Current milestone and phase
2. What was done last session (from session_state.md)
3. Uncommitted work or pending items
4. Relevant memory files to preload for next task
5. Proposed direction

Wait for user confirmation before proceeding.

---

## Output Format

```
## Session Recovery

**Phase**: [milestone/phase]
**Last session**: [number] — [one-line summary]
**Status**: [test counts, all passing?]
**Build**: [OK / BROKEN]
**Uncommitted**: [N files modified] or [clean]
**Next**: [proposed direction]
**Preload**: [relevant memory files from MEMORY_INDEX.md]
```

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Skipping resume at session start | Always run — lost context = wasted work |
| Build broken from prior session | Fix build FIRST, then proceed |
| Broken enforcement layer (hooks/CI) | Test before any work — silent failure is worst failure |
| Loading too much memory | Use MEMORY_INDEX.md to target — don't read everything |
| Stale session_state.md | Cross-check against captains_log.md — log is usually fresher |
