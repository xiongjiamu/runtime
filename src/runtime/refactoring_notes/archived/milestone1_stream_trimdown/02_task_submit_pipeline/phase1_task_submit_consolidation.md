# Phase 1: Task Submit Path Consolidation — Detailed Plan

**Date:** 2026-01-30  
**Status:** Phase 1a COMPLETE — dead code removed

---

## 1. Why This Is Needed

### The Problem

There are **three separate task submit paths** that do essentially the same thing — allocate a task slot, construct an SQE, and send it to hardware via `halSqTaskSend()`. They exist in two files with significant code duplication:

| Function | File | LOC | Used By |
|----------|------|-----|---------|
| `AllocTaskAndSendDc()` | `v100/task_submit.cc` | ~180 | v100 DC path (obsolete) |
| `AllocTaskAndSendStars()` | `v100/task_submit.cc` | ~200 | v100 Stars path → `Engine::SubmitTask` |
| `AllocTaskAndSendDavid()` | `v200/task_david.cc` | ~130 | v200 David path (NOT via engine) |

Additionally:
- `SubmitTaskDavid()` in `v200/task_david.cc` is **dead code** — declared but never called from any engine or API path
- `StarsEngine::SendTask()` (80 LOC) in `stars_engine.cc` duplicates 70% of `AllocTaskAndSendStars()` — same recycle-wait-alloc-SQE-send pattern
- The dispatch between DC and Stars happens at runtime via `stm->Device_()->IsStarsPlatform()` in a single `if/else` inside `AllocTaskAndSend()`

### What This Causes

1. **Bug risk**: A fix applied to one path but not the others (e.g., error handling in DC path vs Stars path)
2. **Confusion**: Developers don't know which submit path is actually active — `SubmitTaskDavid` looks like it matters but is dead
3. **Test burden**: Three paths × multiple task types = combinatorial test explosion
4. **Merge conflicts**: Two files touching the same logical operation

### The Actual Call Graph Today

```
Engine::SubmitTask()                    StarsEngine::SubmitSend()
    │                                        │
    ▼                                        ▼
Engine::SubmitTaskNormal()              StarsEngine::SendTask()
    │                                   [alloc, SQE, send inline]
    ▼                                        │
AllocTaskAndSend()                           ▼
    │                                   StarsEngine::AddTaskToStream()
    ├─ IsStarsPlatform? ──yes──► SubmitTaskStars()          │
    │                              └─► AllocTaskAndSendStars()   ▼
    │                                   [alloc, SQE, halSqTaskSend]   stm->StarsAddTaskToStream()
    │
    └─ no ──► SubmitTaskDc()
               └─► AllocTaskAndSendDc()
                    [alloc, cmd, halSqMsgSend]

DEAD: SubmitTaskDavid() → AllocTaskAndSendDavid()  [never called]
```

Key insight: **v100 and v200 use completely different engine paths**. The `AllocTaskAndSend()` dispatch only matters for v100. For v200 (David/Stars with `StarsEngine`), the submit goes through `StarsEngine::SendTask()` which has its own inline alloc+send logic.

---

## 2. Scope Evaluation

### What Changes

| Item | Action | Risk |
|------|--------|------|
| `v200/task_david.cc`: `SubmitTaskDavid()`, `AllocTaskAndSendDavid()` | Delete (dead code) | **None** — verified never called |
| `v200/task_david.cc`: `DavidSendTask()` | Keep — used by DavidStream separately |
| `v200/task_david.cc`: helper functions | Keep — `AllocTaskInfo`, `CheckTaskCanSend`, etc. are used |
| `v100/task_submit.cc`: `AllocTaskAndSendDc()` | Keep for now (v100 path still active) |
| `v100/task_submit.cc`: `AllocTaskAndSendStars()` | Keep for now (v100 Stars path still active) |
| `inc/task/task_david.hpp`: `SubmitTaskDavid` declaration | Delete |

### What Does NOT Change

- `StarsEngine::SendTask()` — untouched (it's the v200 path, works independently)
- `Engine::SubmitTask()` — untouched  
- `stream.cc` / `stream_david.cc` — untouched
- All SQE construction — untouched
- All test files — only dead code removed, no behavior change

### Lines Changed

- **Deleted**: ~150 LOC (`SubmitTaskDavid` + `AllocTaskAndSendDavid` + declaration)
- **Added**: 0 LOC
- **Net**: -150 LOC

### Commit Size

One commit. ~150 lines deleted across 2 files. Reviewable in 5 minutes.

---

## 3. Detailed Steps

### Step 1: Verify `SubmitTaskDavid` Is Dead Code

```bash
grep -rn "SubmitTaskDavid" src/ tests/ --include="*.cc" --include="*.hpp" --include="*.h"
```

Expected: only the declaration in `task_david.hpp` and definition in `task_david.cc`. No callers.

### Step 2: Verify `AllocTaskAndSendDavid` Is Dead Code

```bash
grep -rn "AllocTaskAndSendDavid" src/ tests/ --include="*.cc" --include="*.hpp" --include="*.h"
```

Expected: only the definition in `task_david.cc` and call from `SubmitTaskDavid` (which is itself dead).

### Step 3: Remove Dead Code

**File: `src/runtime/feature/src/task/task_submit/v200/task_david.cc`**
- Delete `AllocTaskAndSendDavid()` (static function, lines ~247-340)
- Delete `SubmitTaskDavid()` (lines ~463-476)

**File: `src/runtime/feature/inc/task/task_david.hpp`**
- Delete `rtError_t SubmitTaskDavid(...)` declaration

### Step 4: Build

```bash
cmake --build build -j8
```

Must compile cleanly. If anything references the deleted functions, the build will fail and we'll know we missed a caller.

### Step 5: Run UT

```bash
bash tests/build_ut.sh -u
```

All 6,610 tests must still pass with 0 failures.

---

## 4. Testability

This change is **trivially testable**:
- It removes dead code only
- The build itself is the primary test — if anything depended on the deleted code, linking will fail
- All existing UTs continue to pass unchanged
- No new tests needed (we're removing code, not adding behavior)

---

## 5. What Comes After (Preview Only — Not Part of This Commit)

Once dead code is cleaned up, the next micro-commit would be:

**Phase 1b**: Extract common `halSqTaskSend` retry logic into a shared helper  
Both `AllocTaskAndSendStars()` (v100) and `StarsEngine::SendTask()` (v200) have identical retry loops:
```cpp
while (unlikely(drvRet != DRV_ERROR_NONE)) {
    // log warning
    // check device status
    // retry halSqTaskSend
}
```
This can be extracted into `SendSqeWithRetry()` (~30 LOC) used by both paths.

**Phase 1c**: Extract common task-alloc-and-send pattern  
Both `AllocTaskAndSendStars()` and `StarsEngine::SendTask()` follow:
1. Try recycle → 2. Wait if limited → 3. Lock stream → 4. Alloc task slot → 5. Load args → 6. Save task info → 7. Construct SQE → 8. Add to stream → 9. Send via hal → 10. Unlock

Each micro-step is a small, testable, reviewable commit.

---

## 6. Risk Assessment

| Risk | Probability | Impact | Mitigation |
|------|-------------|--------|------------|
| Deleted code was actually used | Very Low (grep confirms) | Build fails | Build is the gate |
| Test references deleted symbols | Very Low | UT build fails | Build is the gate |
| Behavioral regression | None | N/A | No behavior change — only dead code removal |
