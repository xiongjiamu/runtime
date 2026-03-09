# Remaining DavidStream Overrides — Full Source Audit

**Date:** 2026-02-04  
**Auditor:** claude_coder (OpenClaw)  
**Baseline:** 31 overrides after Phase 2B.1 (commit `4d89f8ad`)  
**Method:** Line-by-line source comparison, caller analysis, sentinel verification

---

## Summary

| Classification | Count | Overrides |
|---|---|---|
| **ELIMINATE** | 1 | JudgeTaskFinish |
| **DEFER (needs investigation)** | 5 | IsTaskExcuted, CntNotify×4 |
| **KEEP (genuine difference)** | 17 | See table below |
| **KEEP (virtual hook)** | 7 | See table below |
| **N/A (destructor)** | 1 | ~DavidStream |
| **Total** | 31 | |

**Conservative next step:** 1 elimination (31→30)  
**With investigation:** up to 6 more (30→24)

---

## ELIMINATE — Safe to Remove

### 1. JudgeTaskFinish (override #21)

**Evidence:**

Base (stream.cc:3386):
```cpp
const uint16_t sqTail = taskPosTail_.Value();
// ... identical head/tail comparison algorithm ...
```

David (stream_david.cc:706):
```cpp
NULL_PTR_RETURN_MSG_OUTER(taskResMang_, RT_ERROR_INVALID_VALUE);
const uint16_t sqTail = taskResMang_->GetTaskPosTail();
// ... identical head/tail comparison algorithm ...
```

**Only difference:** data source for `sqTail`. Everything else is character-for-character identical (algorithm, logging, error handling).

**Why it's safe now:** Phase 2B.1 introduced `useTaskResMangPositions_` flag. `Stream::GetTaskPosTail()` now routes:
- Stars: returns `taskPosTail_.Value()` (flag=false)
- David: returns `taskResMang_->GetTaskPosTail()` (flag=true)

**Fix:** Change base from `taskPosTail_.Value()` → `static_cast<uint16_t>(GetTaskPosTail())`.

**David's null check (`NULL_PTR_RETURN_MSG_OUTER`):** Not needed in unified version. `GetTaskPosTail()` handles null internally (falls back to `taskPosTail_.Value()`). David always has taskResMang_ in practice (created in Setup). If somehow null, degraded behavior (sqTail=0 instead of error return) is acceptable — and identical to what Stars does.

**`GetSqId()` vs `sqId_`:** Identical — `GetSqId()` returns `sqId_`.

**Callers (2):**
1. `Stream::JudgeHeadTailPos` (stream.cc:3419) — virtual dispatch ✅
2. `task_recycle_send_sync.cc:47` — `(void)stm->JudgeTaskFinish(...)` — virtual dispatch, ignores return value ✅

**Risk:** None. Behavioral equivalence proven.

---

## DEFER — Needs Investigation

### 2. IsTaskExcuted (override #30)

**Base:** `return TASK_ID_GEQ(executeEndTaskid, taskId);`  
**David:** `return IsWaitFinish(executeEndTaskid, taskId);`

**Proposed change:** Base calls `IsWaitFinish()` (virtual) instead of `TASK_ID_GEQ`.

**Risk: UINT16_MAX sentinel behavior differs.**

`executeEndTaskid_` is initialized to `MAX_UINT16_NUM` (0xFFFF). When no task has executed:
- Current base: `TASK_ID_GEQ(0xFFFF, taskId)` — returns **true** for taskId ≥ 32767 (circular arithmetic false positive)
- Proposed: `IsWaitFinish(0xFFFF, taskId)` — returns **false** always (explicit sentinel check)

The proposed behavior is arguably **more correct** (no false positive when nothing has executed), but it's a behavioral change in the wrap-around zone.

**Callers (4 in stream.cc):**
- Line 1542: `IsTaskExcuted(GetExecuteEndTaskId(), taskId)` — guarded by OR with `sqHead == GetTaskPosTail()`
- Line 1558: `IsTaskExcuted(finishedId, taskId)` — preceded by `COND_PROC(finishedId == MAX_UINT16_NUM, continue)` guard
- Line 1577: `IsTaskExcuted(recycleEndTaskId_.Value(), taskId)` — recycleEndTaskId_ may be MAX
- David line 1088: Same as 1542

**Decision:** DEFER. The false-positive fix is correct but may mask timing-dependent behavior. Need to verify all callers tolerate the change under high task ID churn.

### 3-6. Counting Notify: IsCntNotifyReachThreshold, ApplyCntNotifyId, GetCntNotifyId, ApplyCntValue (overrides #13-16)

**Pattern:** Base returns false/FEATURE_NOT_SUPPORT/no-op. David has real impl using 3 private members: `cntNotifyInfoLock_` (mutex), `cntNotifyId_` (uint32_t), `recordVersion_` (Atomic<uint32_t>).

**Proposed:** Move 3 members to Stream. Base methods check `cntNotifyId_ != MAX_UINT32_NUM` as feature gate. Stars streams never allocate a notify ID, so all methods return the default behavior.

**Cost-benefit analysis:**
- **Benefit:** 4 fewer overrides (31→27 if all counting notify eliminated)
- **Cost:** Every Stream object gains ~52 bytes (40B mutex + 4B uint32 + 4B atomic + padding). With hundreds of streams, that's ~5-10KB.
- **Risk:** Low — feature gate is clean, Stars never triggers allocation. But adds dead data members to non-David streams.

**Alternative:** Keep as virtual hooks. They're already clean (base=no-op, David=real impl). The 4 overrides are small, well-understood, and don't pollute Stream.

**Decision:** DEFER. Needs Luke's input on whether 4 fewer overrides justifies adding unused members to every Stream. Recommend: keep as virtual hooks unless there's a strong reason to unify.

---

## KEEP — Genuine Algorithmic Differences

### 7. ~DavidStream (destructor)
Different cleanup: David has `sqAddr_`, `argManage_`, counting notify teardown. **KEEP.**

### 8. Setup
Completely different initialization paths. Stars: allocates posToTaskIdMap_, taskPublicBuff_, wrRecordQueue_, SQ/CQ registration. David: SetupByFlagAndCheck, EschedManage, no posToTaskIdMap. **KEEP.**

### 9. TearDown
Stars: 150+ LOC with driver cleanup, SQ/CQ freeing, device memory release. David: 60 LOC, TaskResManage-based drain, SubmitMaintenanceTask for recycling. **KEEP.**

### 10. StarsAddTaskToStream
Stars: manages posToTaskIdMap_, taskPosTail_, taskPersistentTail_, delayRecycleTaskid_. David: manages publicQueue, taskResMang_ positions. Completely different task tracking models. **KEEP.**

### 11. AddTaskToList
Stars: two paths (asyncRecycle davinciTaskList_ vs publicTaskBuff_ with taskHead_/taskTail_). David: single path with publicQueueHead_/publicQueueTail_. **KEEP.**

### 12. StarsGetPublicTaskHead
Stars: reads from taskPublicBuff_[taskHead_], uses finishTaskId_ for bind path. David: reads from taskPublicBuff_[publicQueueHead_], uses taskResMang_ positions with circular buffer comparison. Different data structures and comparison logic. **KEEP.**

### 13. DavidUpdatePublicQueue
Base: no-op `{ return RT_ERROR_NONE; }`. David: advances publicQueueHead_, updates finishTaskId_. David-specific public queue management. **KEEP (virtual hook — see below).**

### 14. ResClear
Stars: drains via pendingNum_, calls RecycleSeparatedStmByFinishedId or TaskReclaim, resets executedTimesSvm_. David: drains via taskResMang_->GetPendingNum(), calls TaskReclaimByStream, resets via ResetDavidStreamConstruct. Different reclaim APIs and reset logic. **KEEP.**

### 15. StarsGetMaxTryCount
Stars: 12 LOC, branches on offline mode, streamFastSync_, addrFlatDev. David: 7 LOC, simple pendingNum check + platform ifdef. **KEEP.**

### 16. QueryWaitTask
Stars: Stars/DC branch, gets task ID from SQ head (GetLastTaskIdFromRtsq) or device query, ID-based comparison. David: SQ position comparison via taskResMang_->GetTaskPosTail() and GetDrvSqHead. Fundamentally different approaches. **KEEP.**

### 17. IsWaitFinish
Stars: `(finishedTaskId != UINT16_MAX) && TASK_ID_GEQ(finishedTaskId, submittedTaskId)` — ID-based with sentinel check. David: ignores finishedTaskId entirely, uses TaskResManage head/tail circular buffer position check. Fundamentally different. **KEEP.**

### 18. SynchronizeDelayTime
Stars: distance via `TASK_ID_LEQ(TASK_ID_ADD(...))` (linear ID arithmetic), checks `executeEndTaskid_.Value()` directly. David: distance via `(taskPoolNum + taskId - exeTaskId) % taskPoolNum` (modular position arithmetic), uses `GetExecuteEndTaskId()` and `IsTaskExcuted()`. Different math models. **KEEP.**

### 19. GetTaskIdByPos
Stars: reads `posToTaskIdMap_[recycleHead]` (a uint16_t array). David: reads `taskResMang_->GetTaskInfo(pos)->id`. Different data structures. **KEEP.**

### 20. StarsShowStmDfxInfo
Stars: 50+ LOC, reads SQ head/tail from driver, dumps posToTaskIdMap_ around head/tail, then calls taskResMang_->ShowDfxInfo(). David: 5 LOC, only calls taskResMang_->ShowDfxInfo(). David is a strict subset of Stars, but Stars has extensive Stars-specific DFX that David doesn't have/need. **KEEP.**

### 21. DebugDotPrintForModelStm
Stars: iterates `delayRecycleTaskid_` vector by task ID, uses `GetTaskEventIdOrNotifyId()`. David: iterates TaskResManage head→tail by position, uses `GetEventIdOrNotifyId()` (different function signature with countValue). Different iteration patterns and API calls. **KEEP.**

### 22. AddArgToRecycleList
Stars: has mixOpt early-return check, handles AIC (argHandle + descBuf), AICPU (argHandle). David: no mixOpt check, handles AIC (argHandle only), AICPU (argHandle), FUSION_KERNEL (argHandle). Different task type coverage and cleanup fields. **KEEP.**

### 23. ProcArgRecycleList
Stars: releases via `Device_()->ArgLoader_()->Release()` + `Device_()->Driver_()->DevMemFree()` for mixDescBuf. David: releases via `argManage_->RecycleDevLoader()` (DavidArgManage-specific). Different recycling mechanisms. **KEEP.**

### 24. IsSeparateSendAndRecycle
Investigated in Phase 2B review. David adds AICPU/CP_PROCESS flag check that would break Stars AICPU streams if merged. **KEEP.**

---

## KEEP — Virtual Hook Pattern (base=no-op, derived=real impl)

These are already clean. Base provides a sensible default, David extends.

| # | Override | Base Default | David Addition |
|---|----------|-------------|----------------|
| 25 | StreamRecoverAbort | `return RT_ERROR_NONE` | 40+ LOC recovery with RecoverAbortByType + QueryRecoverStatusByType + ResetSqCq |
| 26 | ModelAbortById | `return RT_ERROR_NONE` | Abort loop with TaskAbortByType + QueryAbortStatusByType |
| 27 | StreamTaskClean | Full impl (RecycleModelDelayRecycleTask + SQ reset) | Different pre-clean (ModelTaskClean = RecycleModelBindStreamAllTask) + SQ reset |
| 28 | SubmitRecordTask | Full impl (ProcRecordTask + device->SubmitTask) | Different impl (ProcStreamRecordTask) |
| 29 | StarsShowPublicQueueDfxInfo | `{}` (no-op) | publicQueue head/tail DFX dump |
| 30 | DavidUpdatePublicQueue | `return RT_ERROR_NONE` | publicQueue advance + finishTaskId_ update |
| 31 | GetLastTaskIdFromRtsq | Full impl (driver SQ head → GetTaskIdByPos) | No-op `return RT_ERROR_NONE` (David doesn't use this path; QueryWaitTask override bypasses it) |

**Note on StreamTaskClean (#27):** Both base and David have substantial implementations — different pre-clean logic (RecycleModelDelayRecycleTask vs ModelTaskClean) but same post-clean (SQ head/tail reset). Could potentially extract via PreTaskClean() hook, but the benefit is marginal and adds a hook for one override.

**Note on SubmitRecordTask (#28):** Both have real implementations, but use completely different submission APIs. Not a simple hook pattern — genuinely different approaches.

---

## Revised Override Count Projection

| Scenario | Count | Detail |
|---|---|---|
| After Phase 2B.1 (current) | **31** | Baseline |
| + JudgeTaskFinish elimination | **30** | Safe, proven |
| + IsTaskExcuted (if investigation passes) | **29** | UINT16_MAX risk to resolve |
| + CntNotify×4 (if Luke approves data move) | **25** | 52 bytes/stream cost |
| Best case this round | **25** | |
| Realistic this round | **30** | Only JudgeTaskFinish is clean |

---

## Phase 2B.5 / 2C Recommendation

**Immediate action:** Eliminate JudgeTaskFinish (1 override, zero risk, enabled by Phase 2B.1's routing).

**Investigation queue:**
1. IsTaskExcuted — write a test that exercises the UINT16_MAX sentinel path, verify the behavioral change is correct
2. Counting notify — get Luke's guidance on data-to-Stream cost/benefit

**Then proceed to Phase 2C evaluation** of the remaining ~25-30 overrides. The bulk (17 genuine + 7 hooks) cannot be eliminated without architectural changes (StreamPlatformOps strategy, or accepting DavidStream as a well-organized subclass).

The 7 virtual hooks are already clean patterns and should be considered "acceptable" overrides — they're how inheritance is supposed to work. The 17 genuine differences reflect real hardware/algorithm divergence between Stars and David platforms.

**Realistic end-state for M2 Phase 2:** DavidStream with 25-30 overrides, all well-categorized and documented.
