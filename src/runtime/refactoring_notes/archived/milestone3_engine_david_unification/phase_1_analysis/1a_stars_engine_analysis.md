# Phase 1A: StarsEngine Override Analysis

**Status:** ✅ COMPLETE  
**Date:** 2026-02-05

---

## Objective

Understand what `StarsEngine` adds over base `Engine` and determine what can be folded vs. what must stay.

---

## StarsEngine Override Inventory

`StarsEngine` overrides 17 methods from base `Engine`:

| # | Override | Category | Description | Action |
|---|---|---|---|---|
| 1 | `Init()` | Lifecycle | Creates monitor/recycle threads | KEEP |
| 2 | `Start()` | Lifecycle | Starts threads | KEEP |
| 3 | `Stop()` | Lifecycle | Stops threads | KEEP |
| 4 | `Run()` | Thread | Monitor thread entry point | KEEP |
| 5 | `~StarsEngine()` | Lifecycle | Destructor | KEEP |
| 6 | `SyncTask()` | Sync | Stars-specific sync with CQ processing | KEEP |
| 7 | `DvppWaitGroup()` | Stars feature | DVPP group wait (Stars-only API) | KEEP |
| 8 | `TaskReclaim()` | Recycling | Task reclamation by stream ID | KEEP |
| 9 | `TaskReclaimByStm()` | Recycling | Per-stream reclamation | KEEP |
| 10 | `TaskReclaimAllForNoRes()` | Recycling | Reclaim when no resources | KEEP |
| 11 | `TryRecycleTask()` | Recycling | Opportunistic recycling | KEEP |
| 12 | `CheckMonitorThreadAlive()` | Health | Thread health check | KEEP |
| 13 | `WakeUpRecycleThread()` | Recycling | Wake recycle thread | KEEP |
| 14 | `RecycleThreadDo()` | Recycling | Recycle thread logic | KEEP |
| 15 | `RecycleSeparatedStmByFinishedId()` | Recycling | Separated stream recycling | KEEP |
| 16 | **`SendTask()`** | Submit | Task send with Stars SQE construction | EVALUATE |
| 17 | **`SubmitSend()`** | Submit | High-level submit wrapper | EVALUATE |

---

## Key Finding: Submit Path Architecture

### Current Flow (with Pipeline Active)

```
Engine::SubmitTask()
    │
    ├─ [RT_USE_SUBMIT_PIPELINE defined]
    │   └─ pipeline->Submit() or pipeline->SubmitNormal()
    │       └─ StarsSubmitPipeline::BuildAndSend()
    │           └─ ToConstructSqe() + halSqTaskSend()
    │
    └─ [Fallback if pipeline null]
        └─ AllocTaskAndSend() → eventually calls StarsEngine::SendTask()
```

### StarsEngine::SendTask() (791 LOC)

This method:
1. Calls `TryRecycleTask()` — recycling
2. Waits if stream is limited (`SendingWaitProc`)
3. Locks stream
4. Checks abort status
5. Allocates task ID
6. Reports profiling data
7. Calls `ToConstructSqe()` — builds Stars SQE
8. Calls `AddTaskToStream()` — updates host-side head/tail
9. Calls `SendCommand()` → `halSqTaskSend()` — sends to hardware
10. Unlocks stream

### StarsEngine::SubmitSend() (76 LOC)

This method:
1. Determines if stream sync is needed
2. Calls `SendTask()` — the method above
3. Adds pending count
4. If bind flag, processes task simulation
5. If sync needed, calls `SyncTask()`
6. Sends flip task

---

## Critical Discovery: Pipeline vs SendTask Overlap

**The pipeline (`StarsSubmitPipeline`) duplicates most of `SendTask()`'s logic:**

| Step | SendTask | StarsSubmitPipeline |
|---|---|---|
| Try recycle | `TryRecycleTask()` | `EnsureCapacity()` calls `TryRecycleTask()` |
| Wait if limited | `SendingWaitProc()` | `EnsureCapacity()` calls `SendingWaitProc()` |
| Lock stream | `StreamLock()` | `AcquireLock()` |
| Check abort | Check `abortStatus_` | `CheckAbortUnderLock()` |
| Alloc task | via `TaskFactory` | `AllocTask()` via `TaskResManage` |
| Build SQE | `ToConstructSqe()` | `BuildAndSend()` calls `ToConstructSqe()` |
| Send to HW | `halSqTaskSend()` | `BuildAndSend()` calls `halSqTaskSend()` |
| Unlock | `StreamUnLock()` | `ReleaseLock()` |
| Post-submit | — | `PostSubmit()` |

**Conclusion:** When `RT_USE_SUBMIT_PIPELINE` is defined:
- `Engine::SubmitTask()` dispatches to the pipeline
- The pipeline implements the same logic as `StarsEngine::SendTask()`
- `StarsEngine::SendTask()` and `StarsEngine::SubmitSend()` are only called via the fallback path

---

## Recommendation for Phase 2

### SendTask (Phase 2A)

**Decision: KEEP but clarify usage**

`StarsEngine::SendTask()` is still used for:
1. Fallback when pipeline is null
2. `SendFlipTask()` in base Engine (line 985)
3. Some edge cases in `SubmitSend()`

Since the pipeline is now active and stable, `SendTask()` becomes the fallback path. We should:
- Keep it for backward compatibility
- Document that pipeline is the primary path
- Consider deprecation in M5 (dead code cleanup)

### SubmitSend (Phase 2B)

**Decision: KEEP as delegation layer**

M2 Phase 3B already evaluated this and accepted the delegation pattern:
- Non-fast path needs Engine virtual dispatch (HWTS engines)
- Only 40% code overlap
- Template method bloat not justified

---

## Recommendation for Engine Hierarchy

**StarsEngine should remain as a subclass** for these reasons:

1. **Thread Management (6 overrides):** Monitor and recycle threads are Stars-specific
2. **Recycling Logic (7 overrides):** Stars has complex CQ-based recycling
3. **Stars-only Features (1 override):** `DvppWaitGroup` is Stars-specific
4. **Submit Path (2 overrides):** Needed as fallback and for edge cases

**What we CAN do in Phase 2:**
- Document that pipeline is primary submit path
- Clarify StarsEngine's role as lifecycle/recycling, not submit
- Consider moving some shared logic to base Engine if beneficial

---

## Implications for David Path Unification (Phase 3)

The key insight for Phase 3A (`DavidSubmitPipeline`):

**Current DavidSubmitPipeline (exists but unused):**
```cpp
BuildAndSend() {
    stm->StreamUnLock();
    error = DavidSendTask(taskInfo, stm);  // Delegates to old path!
}
```

**Target DavidSubmitPipeline (Phase 3A):**
```cpp
BuildAndSend() {
    ToConstructDavidSqe(taskInfo, sqeAddr, sqBaseAddr);  // Build David SQE directly
    halSqTaskSend(devId, &sendInfo);                      // Send to HW
}
```

The pattern is clear:
- `StarsSubmitPipeline` calls `ToConstructSqe()` → Stars SQE
- `DavidSubmitPipeline` should call `ToConstructDavidSqe()` → David SQE

Both then call `halSqTaskSend()` — the same driver API.

---

## Summary

| Component | Decision | Rationale |
|---|---|---|
| StarsEngine lifecycle (6) | KEEP | Thread management is Stars-specific |
| StarsEngine recycling (7) | KEEP | CQ-based recycling is Stars-specific |
| StarsEngine features (1) | KEEP | DvppWaitGroup is Stars-only |
| StarsEngine::SendTask | KEEP | Fallback path, flip task |
| StarsEngine::SubmitSend | KEEP | Delegation layer (M2 decision) |

**Phase 2 (Engine) is mostly about documentation and clarification, not major code changes.**

**Phase 3 (David) is the real unification work — updating `DavidSubmitPipeline` to construct David SQE directly.**
