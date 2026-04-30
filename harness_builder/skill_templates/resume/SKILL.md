<!--
Skill Template: resume
Pattern: Procedure

PORTING INSTRUCTIONS:
1. Replace ALL {placeholder} variables with project-specific values
2. Adapt hook health check for your platform (Claude Code, git hooks, CI)
3. Replace {state_reconcile_helper} with the selected conservative state
   cleanup helper. Native git gate uses {native_helper_dir}/recalculate-state.cjs;
   Claude Code ports that adopt the shipped Claude hooks use their installed
   reconcile-state.cjs helper.
4. Save to the selected native procedure directory.

FIXED NAMES (do not rename):
  MEMORY.md, MEMORY_INDEX.md, captains_log.md, session_state.md

This template is NOT ready to use as-is. It must be adapted.
-->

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

If either file is missing (fresh project, pre-M0 state): note the absence in your
report rather than erroring out. A fresh init should still produce a valid
`/resume` output — empty state is a valid state. Surface which files were absent
so the user can decide whether to create them now or proceed without.

### Step 2: Load Memory Context
The tiered memory system is how this harness preserves knowledge across sessions:

| Tier | File | Action |
|------|------|--------|
| T0 | `MEMORY.md` | If auto-loaded by platform, scan for status. Otherwise, read from `{memory}/MEMORY.md`. |
| T0 | `MEMORY_INDEX.md` | Read topic index. Identify which T1 files to preload based on what's next (from Step 1). |
| T1 | Files listed in MEMORY.md §Tier 1 | Note which are relevant for upcoming work. |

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
Conservatively recalculate/reconcile edit-tracking state with the actual git working tree:
```bash
if [ -f "{workflow_state_path}" ] && [ -f "{state_reconcile_helper}" ]; then
  WORKFLOW_STATE_PATH="{workflow_state_path}" \
  node "{state_reconcile_helper}"
fi
```
Stale edit-tracking state causes false blocks after `git stash`, checkout, or
manual revert. This step may clear `dirty`, `edit_count`, and `files_changed`
when git proves those edits are gone.

It must NOT clear `review_pending`, audit flags, perf flags, plan-pivot debt, or
memory-drift debt. Time passing is not evidence that those gates were satisfied.
If the selected platform uses a stronger native reconcile helper, substitute
that helper during porting and preserve the same conservative clearing boundary.

### Step 6c: Report Workflow Enforcement Mode

If the native workflow-mode helper exists, report the current mode without
changing it:

```bash
if [ -f "{native_helper_dir}/set-workflow-mode.cjs" ]; then
  WORKFLOW_STATE_PATH="{workflow_state_path}" \
  node "{native_helper_dir}/set-workflow-mode.cjs" status
fi
```

If mode is `paused`, say that user-controlled advisory workflow-debt gates are
paused, while commit-scope freshness is not paused: staged
verification-relevant files still require unit/review proof and memory integrity
remains active. Do not activate it unless the user explicitly asks.

---

## Phase 3: Direction

### Step 7: Set Direction
Report to user:
1. Current milestone and phase
2. What was done last session (from session_state.md)
3. Uncommitted work or pending items
4. Relevant memory files to preload for next task
5. Workflow enforcement mode
6. Proposed direction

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
**Workflow enforcement**: [active / paused + reason]
**Next**: [proposed direction]
**Preload**: [relevant memory files from MEMORY_INDEX.md]
```

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Skipping resume at session start | Always run — lost context = wasted work |
| Build broken from prior session | Fix build FIRST, then proceed |
| Broken enforcement layer (hooks/CI) | Test before any work — silent failure is worst failure |
| Reactivating workflow during resume | Report mode only; use `/workflow activate` on explicit user request |
| Loading too much memory | Use MEMORY_INDEX.md to target — don't read everything |
| Stale session_state.md | Cross-check against captains_log.md — log is usually fresher |
