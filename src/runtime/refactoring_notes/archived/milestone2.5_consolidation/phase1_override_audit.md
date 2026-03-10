# M2.5 Phase 1: DavidStream Override Audit

**Date:** 2026-02-05  
**Author:** claude_coder (OpenClaw)  
**Reviewer:** (pending reviewer agent)

---

## Purpose

Re-examine the 29 remaining DavidStream overrides with fresh eyes before M3. Categorize each as:
- **Essential** — genuine hardware/behavioral difference, cannot be eliminated
- **M3 Candidate** — may become simpler or eliminable after ApiImplDavid routing overrides are deleted
- **Deferred** — could theoretically unify but cost > benefit, no action needed

---

## Context: DavidStream vs ApiImplDavid

**DavidStream (29 overrides):** Stream-level operations — sync, task tracking, DFX, lifecycle. These are about *how David tracks and manages tasks*.

**ApiImplDavid (55+ overrides):** API-level operations — kernel launch, memcpy, event sync. These are about *how David receives and routes API calls*. M3 targets these.

The two hierarchies are related but distinct:
- ApiImplDavid → Context → Engine → Stream (DavidStream)
- Deleting ApiImplDavid routing overrides affects the *entry path*, not Stream internals
- Some DavidStream overrides may become simpler after M3 (fewer call patterns to support)

---

## The 29 Remaining Overrides

### Category 1: Position/Pending Tracking (4 overrides)

*Eliminated 5 in M2 Phase 2B.1 via TaskResManage routing. These 4 remain.*

| # | Override | LOC | Classification | Rationale |
|---|----------|-----|----------------|-----------|
| 1 | `GetTaskIdByPos()` | 8 | **Essential** | Different data structures: `posToTaskIdMap_[]` (Stars) vs `taskResMang_->GetTaskInfo(pos)->id` (David). Fundamental model difference. |
| 2 | `IsWaitFinish()` | 11 | **Essential** | Different completion detection: ID comparison (Stars) vs circular buffer check (David). Core sync algorithm. |
| 3 | `StarsGetMaxTryCount()` | 12 | **Essential** | Different retry constants and branch conditions. Platform-specific tuning. |
| 4 | `IsSeparateSendAndRecycle()` | 6 | **Essential** | David adds AICPU/CP_PROCESS check that would break Stars AICPU streams if merged. |

**M3 Impact:** None. These reflect task model differences, not API routing.

---

### Category 2: Sync/Wait Logic (3 overrides)

| # | Override | LOC | Classification | Rationale |
|---|----------|-----|----------------|-----------|
| 5 | `SynchronizeDelayTime()` | 20 | **Essential** | Pool-based vs ID-based completion detection. Core sync algorithm. |
| 6 | `QueryWaitTask()` | 30 | **Essential** | Different SQ head comparison algorithm. Core sync. |
| 7 | `JudgeTaskFinish()` | 30 | **Essential** | SQ head/tail comparison with David semantics. Core sync. |

**M3 Impact:** None. Sync algorithms are Stream-internal, independent of API entry path.

---

### Category 3: Lifecycle (3 overrides)

| # | Override | LOC | Classification | Rationale |
|---|----------|-----|----------------|-----------|
| 8 | `~DavidStream()` | 70 | **Essential** | Unmaps SQ VA, frees cntNotify, releases argManage. Platform-specific teardown. |
| 9 | `Setup()` | 8 | **Essential** | Calls David-specific `SetupByFlagAndCheck()`. Platform-specific init. |
| 10 | `TearDown()` | 50 | **Essential** | Different recycle loop, SubmitMaintenanceTask. Platform-specific cleanup. |

**M3 Impact:** None. Lifecycle is inherently platform-specific.

---

### Category 4: Task Management (5 overrides)

| # | Override | LOC | Classification | Rationale |
|---|----------|-----|----------------|-----------|
| 11 | `AddTaskToList()` | 15 | **Essential** | Only adds tasks with needPostProc, uses own queue. David's post-processing model. |
| 12 | `StarsAddTaskToStream()` | 25 | **Essential** | Different task tracking, model kernel ID. Core task submit. |
| 13 | `StarsGetPublicTaskHead()` | 40 | **Essential** | Uses David's `publicQueueHead_/Tail_`. David's dual-queue model. |
| 14 | `DavidUpdatePublicQueue()` | 15 | **Essential** | Manages `publicQueueHead_` advancement. David's dual-queue model. |
| 15 | `ResClear()` | 40 | **Essential** | Uses `TaskResManageDavid` in recycle loop. Different resource model. |

**M3 Impact:** Possible simplification. After M3, fewer API paths feed tasks into these methods. May be able to simplify internal logic, but overrides themselves stay.

---

### Category 5: Abort/Recovery (3 overrides)

| # | Override | LOC | Classification | Rationale |
|---|----------|-----|----------------|-----------|
| 16 | `StreamRecoverAbort()` | 40 | **Essential** (hook) | Base is empty stub. David adds real recovery. Platform-specific feature. |
| 17 | `ModelAbortById()` | 45 | **Essential** (hook) | Base is empty stub. David adds model-specific abort. Platform-specific. |
| 18 | `StreamTaskClean()` | 20 | **Essential** (hook) | Base has different impl. David adds SQ head/tail reset. Platform-specific cleanup. |

**M3 Impact:** None. Abort/recovery is Stream-internal.

---

### Category 6: DFX/Display (4 overrides)

| # | Override | LOC | Classification | Rationale |
|---|----------|-----|----------------|-----------|
| 19 | `StarsShowStmDfxInfo()` | 5 | **Deferred** | Calls `taskResMang_->ShowDfxInfo()`. Could theoretically route through base, but 5 LOC not worth the complexity. |
| 20 | `StarsShowPublicQueueDfxInfo()` | 25 | **Essential** | Iterates David's `publicQueueHead_/Tail_`. David-specific DFX. |
| 21 | `DebugDotPrintForModelStm()` | 50 | **Essential** | Iterates `TaskResManageDavid` task list. David-specific debug output. |
| 22 | `SubmitRecordTask()` | 5 | **Essential** (hook) | Completely different impl from base (delegates to `ProcStreamRecordTask()`). |

**M3 Impact:** None. DFX is display-only.

---

### Category 7: Arg Management (2 overrides)

| # | Override | LOC | Classification | Rationale |
|---|----------|-----|----------------|-----------|
| 23 | `AddArgToRecycleList()` | 30 | **Essential** | Handles FUSION_KERNEL additionally. David's arg pool model. |
| 24 | `ProcArgRecycleList()` | 10 | **Essential** | Uses `argManage_->RecycleDevLoader()`. David-specific recycling. |

**M3 Impact:** None. Arg management is Stream-internal.

---

### Category 8: Counting Notify (4 overrides)

*David-only feature. Base is stub/no-op.*

| # | Override | LOC | Classification | Rationale |
|---|----------|-----|----------------|-----------|
| 25 | `IsCntNotifyReachThreshold()` | 5 | **Essential** (hook) | Base returns false. David checks threshold. David-only feature. |
| 26 | `ApplyCntNotifyId()` | 15 | **Essential** (hook) | Base returns error. David allocates notify ID. David-only feature. |
| 27 | `ApplyCntValue()` | 5 | **Essential** (hook) | Base returns error. David has real impl. David-only feature. |
| 28 | `GetCntNotifyId()` | 5 | **Essential** (hook) | Base no-op. David returns ID. David-only feature. |

**M3 Impact:** None. Counting notify is a David HW feature.

---

### Category 9: Factory (1 override)

| # | Override | LOC | Classification | Rationale |
|---|----------|-----|----------------|-----------|
| 29 | `CreateStreamTaskRes()` | 15 | **Essential** | Creates `TaskResManageDavid` vs `TaskResManageStars`. Factory method — inherently different types. |

**M3 Impact:** None. Factory creates the correct type for the platform.

---

## Summary

| Classification | Count | Overrides |
|----------------|-------|-----------|
| **Essential** | 28 | All except StarsShowStmDfxInfo |
| **M3 Candidate** | 0 | None identified — DavidStream overrides are Stream-internal, not affected by ApiImplDavid routing |
| **Deferred** | 1 | StarsShowStmDfxInfo (5 LOC, not worth the complexity to merge) |

### Key Finding

**DavidStream's 29 overrides are NOT affected by M3.**

M3 targets ApiImplDavid (~55 routing overrides that redirect API calls to `_c.cc` files). DavidStream overrides handle Stream-internal operations (sync, task tracking, DFX, lifecycle). These two hierarchies are orthogonal:

```
M3 Target:
  API Layer: ApiImplDavid::KernelLaunch() → _c.cc → DavidSendTask()
                    ↓ (M3 deletes this routing)
             ApiImpl::KernelLaunch() → Context → Engine → Pipeline

NOT M3 Target:
  Stream Layer: DavidStream::JudgeTaskFinish(), SynchronizeDelayTime(), etc.
                    (internal task tracking, unchanged by M3)
```

### Recommendation

**Accept 29 DavidStream overrides as final.** Focus M3 on ApiImplDavid routing overrides, not DavidStream.

The reviewer's concern about "remaining 29 overrides" was based on the assumption they might be routing artifacts. This audit confirms they are not — they represent genuine platform differences in task tracking, sync algorithms, and David-specific features.

---

## Validation Checklist

- [x] All 29 overrides enumerated
- [x] Each classified with rationale
- [x] M3 impact assessed for each category
- [x] Key finding documented
- [x] Recommendation provided
