# M2 Phase 2B: Override Reduction — Revised Plan

**Date:** 2026-02-03  
**Status:** Ready for execution  
**Starting override count:** 36 (after Phase 2A: eliminated 3)  
**Author:** claude_coder (OpenClaw)

---

## Lessons from Phase 2A

1. **Things that look trivial on paper can have edge cases** — IsTaskExcuted had a UINT16_MAX sentinel issue; StarsShowStmDfxInfo turned out to be KEEP not DELEGATE.
2. **Verify every assumption against source** before committing to an approach.
3. **Limit commit scope** — the 2-override commit worked well; 1-3 overrides per commit is the sweet spot.

---

## Phase 2B Scope

Phase 2B combines:
- The original "runtime branch" items (position/pending routing through TaskResManage)
- Remaining actionable items rolled forward from Phase 2A (counting notify, factories, hooks)
- The IsSeparateSendAndRecycle merge

**Conservative target: 8 eliminated (36 → 28)**  
**Stretch target: 12 eliminated (36 → 24)**

---

## Group 1: Position/Pending — Route Through TaskResManage (5 overrides)

The dual tracking system (Stream atomics vs TaskResManageDavid) is the root cause of these overrides. Both `TaskResManage` (Stars) and `TaskResManageDavid` already implement `GetTaskPosHead()`, `GetTaskPosTail()`, and `GetPendingNum()` as virtual methods. The base Stream methods just need to route through `taskResMang_` when it exists.

| # | Override | Base impl | David impl | Merge strategy |
|---|----------|-----------|------------|----------------|
| 33 | `GetTaskPosHead()` | `taskPosHead_.Value()` | `taskResMang_->GetTaskPosHead()` | `return taskResMang_ ? taskResMang_->GetTaskPosHead() : taskPosHead_.Value()` |
| 34 | `GetTaskPosTail()` | `taskPosTail_.Value()` | `taskResMang_->GetTaskPosTail()` | Same pattern |
| 13 | `GetCurSqPos()` | `taskPersistentTail_.Value()` | `taskResMang_->GetTaskPosTail()` | Follows GetTaskPosTail after merge |
| 22 | `GetDelayRecycleTaskSqeNum()` | `taskPersistentTail_.Value()` | `taskResMang_->GetTaskPosTail()` | Same as GetCurSqPos |
| 5 | `GetPendingNum()` | `pendingNum_.Value()` | `taskResMang_->GetPendingNum()` | Same routing pattern |

**Verification result (2026-02-03):** Stars and David track DIFFERENT data through TaskResManage:
- Stars `TaskResManage::taskResHead_/Tail_` = **resource pool slot indices** (which TaskRes[] entry)
- Stars `Stream::taskPosHead_/Tail_` = **SQ position** (where in the submission queue)
- David `TaskResManageDavid::taskResAHead_/Tail_` = **combined position + resource tracking** (Atomics)
- These are NOT the same values. Routing Stars through `taskResMang_->GetTaskPosHead()` returns wrong data.

**Viable approach:** Runtime branch using platform check:
```cpp
virtual uint32_t GetTaskPosHead() const {
    if (taskResMang_ != nullptr && !device_->IsStarsPlatform()) {
        return static_cast<uint32_t>(taskResMang_->GetTaskPosHead());
    }
    return taskPosHead_.Value();
}
```
This also eliminates XpuStream's identical overrides (bonus).

**Risk:** Low. ~2ns branch prediction cost per call in hot path. Acceptable (baseline sync is microseconds).

**Special case — GetCurSqPos and GetDelayRecycleTaskSqeNum:**
- Base returns `taskPersistentTail_`, David returns `taskResMang_->GetTaskPosTail()`
- These are NOT the same as GetTaskPosTail on base (which returns `taskPosTail_`)
- `taskPersistentTail_` vs `taskPosTail_` — need to understand the difference before merging
- If they're semantically equivalent for David, the merge is clean
- If not, these two may need a different approach

**Commit plan:** 
- Commit 1: GetTaskPosHead + GetTaskPosTail (most fundamental, others depend on them)
- Commit 2: GetPendingNum (independent)
- Commit 3: GetCurSqPos + GetDelayRecycleTaskSqeNum (only if taskPersistentTail equivalence verified)

---

## Group 2: IsSeparateSendAndRecycle (1 override)

| # | Override | Base impl | David impl |
|---|----------|-----------|------------|
| 10 | `IsSeparateSendAndRecycle()` | `IsStarsPlatform && ChipSupport && !BindDvpp && !SoftwareSq` | Same + `&& !(Flags & (AICPU \| CP_PROCESS))` |

David adds an extra check: `(Flags() & (RT_STREAM_AICPU | RT_STREAM_CP_PROCESS_USE)) == 0U`.

**Merge strategy:** Add the flag check to base. Stars streams don't use these flags, so the extra check is a no-op for Stars — it's strictly a tightening of the condition.

**Risk:** Very low. The extra condition can only make `IsSeparateSendAndRecycle` return `false` in more cases (never `true` in new cases). Need to verify no Stars stream uses `RT_STREAM_AICPU` or `RT_STREAM_CP_PROCESS_USE` flags.

**Commit plan:** Single commit, 1-line change to base.

---

## Group 3: Counting Notify Feature (4 overrides)

| # | Override | Base impl | David impl |
|---|----------|-----------|------------|
| 15 | `IsCntNotifyReachThreshold()` | `return false` | Lock, check `cntNotifyId_ != MAX && recordVersion_ >= THRESHOLD` |
| 16 | `ApplyCntNotifyId()` | `return RT_ERROR_FEATURE_NOT_SUPPORT` | Allocate notify ID via driver, store in `cntNotifyId_` |
| 17 | `GetCntNotifyId()` | No-op | Return `cntNotifyId_` (or MAX_INT32 if not allocated) |
| 18 | `ApplyCntValue()` | `return RT_ERROR_FEATURE_NOT_SUPPORT` | Increment `recordVersion_`, return value |

**Data to move from DavidStream → Stream:**
- `cntNotifyId_` (`uint32_t`, init to `MAX_UINT32_NUM`) — the notify ID
- `cntNotifyInfoLock_` (`std::mutex`) — protects notify state
- `recordVersion_` (`Atomic<uint32_t>`, init to 0) — version counter

**Merge strategy:** Move these 3 members to Stream base, initialized to inactive state (`cntNotifyId_ = MAX_UINT32_NUM`). Base methods check `cntNotifyId_ != MAX_UINT32_NUM` as the "feature enabled" gate. When inactive, behavior matches current base (return false/error/no-op). When active (David allocates the ID), methods use the data.

**Risk:** Medium.
- Adds 3 data members to Stream (~16 bytes + mutex). Every stream gets them.
- Need to verify `cntNotifyId_` cleanup in destructor — currently only `~DavidStream` frees it. If moved to Stream, `~Stream` needs conditional cleanup.
- `ApplyCntNotifyId` calls driver to allocate — should only happen on David. Need to verify no Stars code path calls it.

**Blast radius concern:** Luke's guideline was "don't add useless APIs to Stream that only David uses." These 3 members + mutex are David-only features. Moving them adds ~48 bytes (with mutex alignment) to every Stream for a feature only David uses.

**Alternative:** Keep as virtual overrides. They're already clean hooks (base = no-op, David = real impl). The question is whether 4 clean virtual overrides are worse than 48 bytes on every Stream.

**Recommendation:** Keep as virtual overrides unless Luke explicitly wants them moved. The blast radius trade-off is unfavorable.

**Commit plan:** If proceeding: single commit moving all 4 together (they share data).

---

## Group 4: CreateStreamTaskRes (1 override)

| # | Override | Base impl | David impl |
|---|----------|-----------|------------|
| 8 | `CreateStreamTaskRes()` | `new TaskResManage` (with FAST_LAUNCH/platform check) | `new TaskResManageDavid()` (unconditional) |

**Key difference:** Base has an early-return (`if not FAST_LAUNCH and not StarsPlatform: return OK` — skips creation). David always creates. Also: base creates `TaskResManage`, David creates `TaskResManageDavid`.

**Merge strategy:** This is a factory pattern. Options:
1. **Virtual factory method on Stream:** `virtual TaskResManage* CreateTaskResManager()` returns the right type. Single `CreateStreamTaskRes` on base calls the factory. David overrides only the factory.
   - Problem: This replaces one override with another. Net: 0 reduction.
2. **Platform check in base:** `if (isDavid) new TaskResManageDavid; else new TaskResManage`
   - Works but adds platform awareness to Stream base.
3. **Template method:** Base does the creation flow (check → create → init → error handle), subclass provides the type via virtual factory.
   - Same as option 1 — just moves the override.

**Recommendation:** This override is already clean and well-scoped (15 LOC). Eliminating it trades one override for either a platform check or a factory method override. Net improvement is negligible. **Skip — keep as override.**

---

## Group 5: StreamTaskClean (1 override)

| # | Override | Base impl | David impl |
|---|----------|-----------|------------|
| 27 | `StreamTaskClean()` | GetSqEnable check → `RecycleModelDelayRecycleTask()` → SetSqTail(0) → SetSqHead(0) | GetSqEnable check → `ModelTaskClean()` → SetSqTail(0) → SetSqHead(0) |

**Key difference:** Base calls `RecycleModelDelayRecycleTask()`, David calls `ModelTaskClean()`. The SQ head/tail reset is identical.

**Merge strategy:** Make base call a virtual hook for the "clean tasks" step:
```cpp
rtError_t Stream::StreamTaskClean() {
    // ... GetSqEnable check (shared) ...
    CleanTasksBeforeSqReset();  // virtual: base = RecycleModelDelayRecycleTask, David = ModelTaskClean
    // ... SetSqTail(0), SetSqHead(0) (shared) ...
}
```

**Problem:** This replaces the `StreamTaskClean` override with a `CleanTasksBeforeSqReset` override. Net: 0 override reduction, but the shared SQ reset logic is no longer duplicated.

**Recommendation:** The duplication is only 4 lines (GetSqEnable + SetSqTail + SetSqHead). Not worth adding a new virtual method. **Skip — keep as override.**

---

## Group 6: Deferred from Phase 2A (2 overrides)

| # | Override | Issue | Reassessment |
|---|----------|-------|--------------|
| 35 | `IsTaskExcuted` | UINT16_MAX edge case | Need to check: does `executeEndTaskId` ever actually equal UINT16_MAX at runtime? If it's only used as a sentinel that means "no task executed yet," then the edge case is unreachable. Investigate before deciding. |
| 25 | `GetLastTaskIdFromRtsq` | Has dedicated test | David returns `RT_ERROR_NONE` (no-op). Base reads SQ head via driver. Could add `if (!hasRtsq()) return RT_ERROR_NONE` to base. Simple once we identify the right flag. |

**These remain deferred unless investigation reveals they're safe.**

---

## Revised Phase 2B Summary

| Group | Overrides | Target Elimination | Risk | Priority |
|---|---|---|---|---|
| 1. Position/Pending routing | 5 | 3-5 (depends on verification) | Low-Med | **HIGH** |
| 2. IsSeparateSendAndRecycle | 1 | 1 | Very Low | **HIGH** |
| 3. Counting notify | 4 | 0 (recommend keep as hooks) | Med | LOW — skip unless Luke says otherwise |
| 4. CreateStreamTaskRes | 1 | 0 (recommend keep) | — | SKIP |
| 5. StreamTaskClean | 1 | 0 (recommend keep) | — | SKIP |
| 6. Deferred (IsTaskExcuted, GetLastTaskIdFromRtsq) | 2 | 0-2 (needs investigation) | Med | LOW |

**Conservative plan: 4-6 overrides eliminated (36 → 30-32)**  
**Stretch (if all position methods + deferred items work): 8 (36 → 28)**

---

## Execution Order

1. **Verify TaskResManage routing feasibility** — read Stars' `TaskResManage::GetTaskPosHead/Tail/PendingNum` implementations
2. **Commit 2B.1:** IsSeparateSendAndRecycle merge (1 override, very safe, quick win)
3. **Commit 2B.2:** GetTaskPosHead + GetTaskPosTail routing (2 overrides, foundational)
4. **Commit 2B.3:** GetPendingNum routing (1 override)
5. **Commit 2B.4:** GetCurSqPos + GetDelayRecycleTaskSqeNum (2 overrides, only if taskPersistentTail equivalence confirmed)
6. **Commit 2B.5 (optional):** IsTaskExcuted + GetLastTaskIdFromRtsq (2 overrides, only if edge cases resolved)

---

## Post-Phase 2B Evaluation

After 2B, expected override count: **~30-32** (down from 39).

Remaining overrides will be categorized for Phase 2C evaluation:
- **Lifecycle (3):** ~DavidStream, Setup, TearDown — inherently platform-specific
- **Task management (5):** AddTaskToList, StarsAddTaskToStream, StarsGetPublicTaskHead, DavidUpdatePublicQueue, ResClear
- **Sync/Wait (3-5):** SynchronizeDelayTime, QueryWaitTask, JudgeTaskFinish, IsWaitFinish, (StarsGetMaxTryCount)
- **Abort/Recovery (3):** StreamRecoverAbort, ModelAbortById, StreamTaskClean
- **DFX (3):** StarsShowStmDfxInfo, StarsShowPublicQueueDfxInfo, DebugDotPrintForModelStm
- **Arg management (2):** AddArgToRecycleList, ProcArgRecycleList
- **Features (4-5):** SubmitRecordTask, counting notify × 4
- **Other (0-2):** CreateStreamTaskRes, GetTaskIdByPos

Decision point: accept remaining ~30 as clean documented overrides, or pursue further composition (StreamPlatformOps strategy object).
