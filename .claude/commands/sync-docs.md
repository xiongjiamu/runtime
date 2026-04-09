---
description: "Check and repair consistency across runtime code, design notes, and memory files."
---
# Sync Docs — Document Consistency

Check and fix consistency across the active document layers in `PROJECT.md`.

## Arguments
$ARGUMENTS — `full`, `sweep`, or a specific layer such as `design`

## Step 1: Establish Truth Baseline
- Read the relevant diff or current code state
- Read `dev_notes/session_state.md`
- Read `tests/ut/TEST_PLAN.md`

## Step 2: Check Each Layer

| Layer | Check |
|-------|-------|
| Implementation | `src/runtime/ARCHITECTURE.md` still matches the code |
| Knowledge | `memory/` and `MEMORY_INDEX.md` still point to real files |
| Narrative | `captains_log.md` and `session_state.md` match the latest work |
| Design | `design/decisions.md` still matches the current structure |

## Step 3: Fix Inconsistencies
1. Treat code and test results as authoritative
2. Update stale docs completely, not with append-only patches
3. Verify links and paths after edits

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Updating docs without reading the code | Re-check the implementation first |
| Letting session notes drift | Update `captains_log.md` and `session_state.md` in the same session |
