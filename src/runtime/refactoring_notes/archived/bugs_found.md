# Bugs Found During Refactoring

Pre-existing bugs discovered during M2 override reduction analysis.  
These bugs were NOT introduced by the refactoring — they existed in the original codebase.

---

## BUG-001: IsTaskExcuted false positive for task IDs ≥ 32767

**Discovered:** 2026-02-04, during Phase 2B.2 IsTaskExcuted override investigation  
**Fixed in:** commit TBD (Phase 2B.2, IsTaskExcuted elimination)  
**Severity:** Medium — latent correctness issue in sync hot path  
**Affected path:** Stars streams only (David was not affected)

### The Bug

`Stream::IsTaskExcuted()` used `TASK_ID_GEQ(executeEndTaskid, taskId)` to determine
whether a task had completed execution. When `executeEndTaskid` was at the sentinel value
`MAX_UINT16_NUM` (0xFFFF = 65535), meaning "no task has been executed yet," the function
returned **true** (task executed) for any `taskId ≥ 32767` — a false positive covering
**half the valid task ID space**.

### Root Cause

The `TASK_ID_*` macros use `int16_t` circular arithmetic for wraparound comparison:

```cpp
#define TASK_ID_LEQ(lsh, rsh) (static_cast<int16_t>(static_cast<uint16_t>(lsh) - static_cast<uint16_t>(rsh)) <= 0)
#define TASK_ID_GEQ(lsh, rsh) TASK_ID_LEQ((rsh), (lsh))
```

These macros are designed for comparing two **valid** task IDs in a circular space
(where ID 65534 wraps to 0). They are NOT designed to handle the sentinel value 65535.

When `executeEndTaskid = 0xFFFF` and `taskId = 40000`:
```
TASK_ID_GEQ(0xFFFF, 40000):
  TASK_ID_LEQ(40000, 0xFFFF):
    (int16_t)(uint16_t(40000) - uint16_t(65535))
    = (int16_t)(uint16_t(-25535))
    = (int16_t)(40001)       // wraps in uint16_t
    = -25535                 // reinterpret as int16_t: negative
    → -25535 <= 0 → true
  GEQ = true  ← WRONG: nothing has executed yet
```

For `taskId < 32767`, the subtraction stays positive and the result is correct (false).
For `taskId ≥ 32767`, `int16_t` wraps negative and the result is incorrect (true).

### Task ID Space

Task IDs are allocated in the range **0–65534** (verified in `task_allocator.cc:49`):
```cpp
// find available lastId_ 0~65534. 65535 is reserved for special use
```

The value 65535 (`MAX_UINT16_NUM`) is reserved as a sentinel meaning "invalid/uninitialized."
Both `executeEndTaskid_` and `recycleEndTaskId_` are initialized to this sentinel.

Task IDs **cycle**: after reaching 65534, the next ID wraps to 0. So any long-running
stream will naturally have tasks with IDs in the upper range (32767–65534).

### Impact

**Affected call sites (3 in `Stream::SynchronizeExecutedTask` and `WaitConcernedTaskRecycled`):**

1. **`SynchronizeExecutedTask` line 1542** (sync hot path):
   ```cpp
   if ((IsTaskExcuted(GetExecuteEndTaskId(), taskId)) || (sqHead == GetTaskPosTail())) {
       return RT_ERROR_NONE;  // ← premature return: claims task done
   }
   ```
   If `executeEndTaskid_` is at sentinel (no task executed yet) and `taskId ≥ 32767`,
   sync returns immediately — **the caller proceeds as if the task completed, but it hasn't**.

2. **`SynchronizeExecutedTask` line 1558** (after GetFinishedTaskIdBySqHead):
   ```cpp
   COND_PROC((error != RT_ERROR_NONE || finishedId == MAX_UINT16_NUM), continue);  // guard
   if (IsTaskExcuted(finishedId, taskId)) {  // finishedId is from driver, not sentinel
   ```
   This call site is **guarded** — the `COND_PROC` skips the check when `finishedId` is
   at sentinel. So this site is NOT affected by the bug.

3. **`WaitConcernedTaskRecycled` line 1577**:
   ```cpp
   if (IsTaskExcuted(recycleEndTaskId_.Value(), taskId)) {
       return RT_ERROR_NONE;  // ← premature return
   }
   ```
   Same bug pattern with `recycleEndTaskId_` (also initialized to sentinel).

### Why David Was Not Affected

`DavidStream::IsTaskExcuted` delegated to `IsWaitFinish()`, which uses a completely
different algorithm — it checks TaskResManage head/tail positions and **ignores the
first parameter entirely**. The sentinel value never participates in David's comparison.

### The Fix

Changed `Stream::IsTaskExcuted` from:
```cpp
bool Stream::IsTaskExcuted(const uint32_t executeEndTaskid, const uint32_t taskId)
{
    return TASK_ID_GEQ(executeEndTaskid, taskId);
}
```

To:
```cpp
bool Stream::IsTaskExcuted(const uint32_t executeEndTaskid, const uint32_t taskId)
{
    return IsWaitFinish(executeEndTaskid, taskId);
}
```

`Stream::IsWaitFinish` already handles the sentinel correctly:
```cpp
bool Stream::IsWaitFinish(const uint32_t finishedTaskId, const uint32_t submittedTaskId)
{
    return (finishedTaskId != UINT16_MAX) && TASK_ID_GEQ(finishedTaskId, submittedTaskId);
}
```

The `finishedTaskId != UINT16_MAX` check rejects the sentinel before the circular
comparison runs. For valid task IDs (0–65534), behavior is identical to the original.

This also eliminates the `DavidStream::IsTaskExcuted` override (which was already
calling `IsWaitFinish`), reducing DavidStream overrides from 30 to 29.

### Practical Exploitability

**Timing window:** The bug is reachable when:
1. A stream has cycled through enough task IDs to reach the upper range (≥ 32767)
2. The stream is reset (`ResetStreamConstruct` sets `executeEndTaskid_` back to sentinel)
3. A sync call arrives before the first post-reset task completes

This is a **narrow but real** window. In production, stream resets happen during
`ResClear` (abort recovery) and `ResetStreamConstruct`. The most likely trigger is
an abort-then-immediate-sync sequence on a long-running stream.

### Related Finding: SynchronizeDelayTime Has Same Pattern

`Stream::SynchronizeDelayTime` directly uses `TASK_ID_GEQ(executeEndTaskid_.Value(), taskId)`
(line 1510) without going through `IsTaskExcuted` or `IsWaitFinish`. This has the same
sentinel false-positive bug. However, David overrides `SynchronizeDelayTime` with its own
implementation, so only Stars is affected. This is documented but not fixed in this commit
(separate override, separate change).

```cpp
// Stream::SynchronizeDelayTime (Stars path) — SAME BUG, not yet fixed:
if (TASK_ID_GEQ(executeEndTaskid_.Value(), taskId) || sqHead == GetTaskPosTail()) {
    return true;  // ← false positive when executeEndTaskid_ is sentinel
}
```
