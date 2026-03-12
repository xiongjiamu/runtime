# Phase 4: DavidStream Override Analysis — Findings

**Date:** 2026-02-02  
**Author:** claude_coder (OpenClaw)

---

## Performance Impact Assessment

| Change | Hot Path? | Before (Cost) | After (Cost) | Net Impact |
|--------|----------|---------------|-------------|------------|
| Add virtual `GetTaskPosHead/Tail()` to TaskResManage | Yes (sync loop, recycle loop) | `dynamic_cast` ~15-20ns per call | vtable dispatch ~2-3ns per call | **+12-17ns faster** per call |
| Add virtual `GetPendingNum()` to TaskResManage | Yes (sync entry check) | `dynamic_cast` ~15-20ns | vtable dispatch ~2-3ns | **+12-17ns faster** |
| Add virtual `GetHeadTail()` to TaskResManage | Yes (TearDown, recycle) | `dynamic_cast` ~15-20ns | vtable dispatch ~2-3ns | **+12-17ns faster** |
| Add virtual `IsEmpty()` to TaskResManage | Medium (TearDown loop condition) | `dynamic_cast` ~15-20ns | vtable dispatch ~2-3ns | **+12-17ns faster** |
| Replace `RtPtrToPtr<TaskResManageDavid*>` casts | Yes (same paths) | `static_cast` ~0ns (but unsafe) | vtable dispatch ~2-3ns | **~2-3ns slower** (but type-safe) |
| TaskResManage vtable size increase | N/A | No vtable entries for these methods | 5 new vtable slots | Negligible (vtable is cold, loaded once) |

**Summary**: The dominant pattern replaced is `dynamic_cast<TaskResManageDavid*>` which involves RTTI lookup (~15-20ns). Virtual dispatch is ~2-3ns. Across 30+ call sites, this is a **net improvement of ~360-510ns total** in the worst case (all calls in one sync cycle). The few `RtPtrToPtr` (static_cast) sites trade ~2-3ns for type safety via polymorphism — acceptable.

**No hot-path regressions.** The new virtual methods are never called in inner spin-wait loops (those use `Stream::GetTaskPosTail()` which remains an inline returning an Atomic). The `TaskResManage::GetTaskPosTail()` virtual is called from override methods like `DavidStream::GetTaskPosTail()` which are already virtual — no additional dispatch cost on the Stream→DavidStream path.

---

## 1. DavidStream Override Categorization (39 total)

### Category A: Pure TaskResManageDavid Redirects (13 overrides)
These override base Stream methods solely to call `TaskResManageDavid` instead of using base Stream's member variables. **Candidates for elimination via polymorphic TaskResManage.**

| # | Override | LOC | What It Does | TaskResManageDavid API Used |
|---|---------|-----|-------------|---------------------------|
| 1 | `GetPendingNum()` | 4 | Returns `TaskResManageDavid::GetPendingNum()` | `GetPendingNum()` |
| 2 | `GetCurSqPos()` | 3 | Returns `TaskResManageDavid::GetTaskPosTail()` | `GetTaskPosTail()` |
| 3 | `GetDelayRecycleTaskSqeNum()` | 4 | Returns `TaskResManageDavid::GetTaskPosTail()` | `GetTaskPosTail()` |
| 4 | `GetTaskPosHead()` | 4 | Returns `TaskResManageDavid::GetTaskPosHead()` | `GetTaskPosHead()` |
| 5 | `GetTaskPosTail()` | 4 | Returns `TaskResManageDavid::GetTaskPosTail()` | `GetTaskPosTail()` |
| 6 | `GetTaskIdByPos()` | 5 | Returns `TaskResManageDavid::GetTaskInfo(pos)->id` | `GetTaskInfo(pos)` |
| 7 | `IsWaitFinish()` | 8 | Circular buffer head/tail comparison via `GetHeadTail()` | `GetHeadTail()` |
| 8 | `IsTaskExcuted()` | 2 | Delegates to `IsWaitFinish()` | (indirect) |
| 9 | `SynchronizeDelayTime()` | 20 | Uses `taskPoolNum` and `IsTaskExcuted()` + `GetTaskPosTail()` | `GetTaskPoolNum()`, indirect |
| 10 | `JudgeTaskFinish()` | 20 | Uses `GetTaskPosTail()` + SQ head comparison | `GetTaskPosTail()` |
| 11 | `JudgeHeadTailPos()` | 10 | Delegates to `JudgeTaskFinish()` | (indirect) |
| 12 | `StarsGetMaxTryCount()` | 8 | Uses `GetPendingNum()` to check empty | (indirect via GetPendingNum) |
| 13 | `QueryWaitTask()` | 20 | Uses `GetTaskPosTail()` + SQ head comparison | `GetTaskPosTail()` |

### Category B: David-Specific Logic (14 overrides)
These have significant custom logic beyond TaskResManage access. **Cannot be eliminated by making TaskResManage polymorphic.**

| # | Override | LOC | Why It Can't Be Eliminated |
|---|---------|-----|---------------------------|
| 1 | `~DavidStream()` | 70 | Completely different cleanup: unmaps SQ VA, frees cntNotifyId, different arg release |
| 2 | `Setup()` | 8 | Calls `SetupByFlagAndCheck()` (David-specific SQ/CQ alloc) |
| 3 | `SetupByFlagAndCheck()` | 60 | Different SQ/CQ allocation (`AllocDavidStreamSqCq`), arg pool creation |
| 4 | `TearDown()` | 50 | Uses `SubmitMaintenanceTask`, different recycle loop via TaskResManageDavid |
| 5 | `AddTaskToList()` | 15 | Only adds tasks with `needPostProc`, uses own `publicQueueHead_/Tail_` |
| 6 | `StarsAddTaskToStream()` | 25 | Different task tracking, model kernel task ID, `latestConcernedTaskId` |
| 7 | `CreateStreamTaskRes()` | 15 | Creates `TaskResManageDavid` instead of `TaskResManage` |
| 8 | `StarsGetPublicTaskHead()` | 40 | Uses `publicQueueHead_/Tail_` + `taskResTail` circular comparison |
| 9 | `DavidUpdatePublicQueue()` | 15 | Manages `publicQueueHead_` advancement |
| 10 | `ResClear()` | 30 | Uses `TaskResManageDavid::GetPendingNum()` in recycle loop + `ResetDavidStreamConstruct` |
| 11 | `AddArgToRecycleList()` | 20 | Handles `TS_TASK_TYPE_FUSION_KERNEL` additionally |
| 12 | `ProcArgRecycleList()` | 10 | Uses `argManage_->RecycleDevLoader()` instead of `ArgLoader_()->Release()` |
| 13 | `SubmitRecordTask()` | 5 | Calls `ProcStreamRecordTask()` (David-specific free function) |
| 14 | `IsSeparateSendAndRecycle()` | 3 | Adds `!IsSoftwareSqEnable` and AICPU/CP_PROCESS flag checks |

### Category C: David-Specific Features (7 overrides)
These implement features that don't exist in base Stream.

| # | Override | LOC | Feature |
|---|---------|-----|---------|
| 1 | `StreamRecoverAbort()` | 40 | Full abort recovery (base is stub) |
| 2 | `ModelAbortById()` | 30 | Model-specific abort (base is stub) |
| 3 | `StreamTaskClean()` | 15 | SQ head/tail reset after task clean |
| 4 | `GetAbortStatus()` | 2 | Returns `abortStatus_` directly (base locks `streamMutex_`) |
| 5 | `GetLastTaskIdFromRtsq()` | 2 | Returns `RT_ERROR_NONE` immediately (no-op for David) |
| 6 | `PrintStmDfxAndCheckDevice()` | 12 | Uses David-specific DFX check |
| 7 | `DebugDotPrintForModelStm()` | 50 | Iterates `TaskResManageDavid` task list for DFX dump |

### Category D: DFX/Display (5 overrides)
| # | Override | LOC | Notes |
|---|---------|-----|-------|
| 1 | `StarsShowStmDfxInfo()` | 5 | Calls `taskResMang_->ShowDfxInfo()` (already polymorphic!) |
| 2 | `StarsShowPublicQueueDfxInfo()` | 25 | Iterates `publicQueueHead_/Tail_` with raw buffer access |
| 3 | `IsCntNotifyReachThreshold()` | 5 | David-specific counting notify |
| 4 | `ApplyCntNotifyId()` | 15 | David-specific notify allocation |
| 5 | `ApplyCntValue()` | 5 | David-specific record version |

---

## 2. TaskResManage API Gap

### Methods on TaskResManageDavid but not TaskResManage

| Method | Used By DavidStream Overrides | Proposed Action |
|--------|------------------------------|----------------|
| `GetPendingNum()` | GetPendingNum, ResClear, StarsGetMaxTryCount | Add as virtual to base (default: return 0) |
| `GetTaskPosHead()` | GetTaskPosHead, QueryWaitTask, JudgeTaskFinish | Add as virtual to base (default: return taskResHead_) |
| `GetTaskPosTail()` | GetTaskPosTail, GetCurSqPos, GetDelayRecycleTaskSqeNum, QueryWaitTask, JudgeTaskFinish | Add as virtual to base (default: return taskResTail_) |
| `GetHeadTail(h,t)` | IsWaitFinish, TearDown, DebugDotPrint, ResetDavidStream | Add as virtual to base (default: h=taskResHead_, t=taskResTail_) |
| `IsEmpty()` | TearDown loop | Add as virtual to base (default: head==tail) |
| `GetTaskInfo(pos)` | GetTaskIdByPos, DebugDotPrint | Already virtual on base! |
| `IsRecyclePosValid(pos)` | Used in task_recycle code | Consider adding to base |
| `RecycleTaskInfo(pos,sqeNum)` | Used in task_recycle code | David-specific (pos-based), don't add to base |
| `AllocTaskInfoAndPos(...)` | Used in task_david.cc | David-specific, don't add to base |

### Safe Default Implementations for Base TaskResManage

```cpp
// Base class already tracks head/tail with taskResHead_/taskResTail_
virtual uint16_t GetPendingNum() {
    // Stars/DC don't use TaskResManage for pending count — they use Stream::pendingNum_
    // But safe default is distance between head and tail
    return (taskResTail_ >= taskResHead_) ? 
           (taskResTail_ - taskResHead_) : 
           (taskPoolNum_ + taskResTail_ - taskResHead_);
}
virtual uint16_t GetTaskPosHead() const { return taskResHead_; }
virtual uint16_t GetTaskPosTail() const { return taskResTail_; }
virtual void GetHeadTail(uint16_t &head, uint16_t &tail) const { head = taskResHead_; tail = taskResTail_; }
virtual bool IsEmpty() const { return taskResHead_ == taskResTail_; }
```

**Key concern**: Stars/DC streams don't currently call these methods on `TaskResManage`. They use `Stream::pendingNum_`, `Stream::taskPosHead_`, `Stream::taskPosTail_` directly. The new virtual methods on base TaskResManage would only be used when called through David/Xpu overrides. Verify no Stars/DC code path accidentally hits these.

---

## 3. XpuStream Overlap

XpuStream has 19 overrides. Overlap with DavidStream pattern:

| XpuStream Override | Same Pattern as DavidStream? | Eliminable? |
|-------------------|------------------------------|-------------|
| `GetPendingNum()` | Yes — `TaskResManageDavid::GetPendingNum()` | Yes |
| `GetCurSqPos()` | Same pattern expected | Yes |
| `GetTaskPosHead()` | Yes — `TaskResManageDavid::GetTaskPosHead()` | Yes |
| `GetTaskPosTail()` | Yes — `TaskResManageDavid::GetTaskPosTail()` | Yes |
| `GetFinishedTaskIdBySqHead()` | Xpu-specific (not on David) | No |
| `SynchronizeExecutedTask()` | Xpu-specific | No |
| `Synchronize()` | Xpu-specific (completely different) | No |
| `CheckContextStatus()` | Xpu-specific | No |
| `GetSynchronizeError()` | Xpu-specific | No |
| `EnterFailureAbort()` | Xpu-specific | No |
| Others (Setup, TearDown, AddTaskToList, etc.) | Category B equivalents | No |

**~4 XpuStream overrides eliminable** (fewer than DavidStream because Xpu has more unique behavior).

---

## 4. StreamWithDqs Impact

StreamWithDqs extends DavidStream. Its 4 overrides are:
- `SetupByFlagAndCheck()` — adds DQS ctrl/inter-chip space
- `Setup()` — calls own SetupByFlagAndCheck
- `TearDown()` — adds DQS cleanup
- `~StreamWithDqs()` — destroys DQS spaces

**None relate to TaskResManage. Zero impact from Phase 4 changes.**

---

## 5. MOCKER/Test Impact

| Override | Test MOCKER Refs | Risk |
|---------|-----------------|------|
| GetTaskIdByPos | 2 | Low |
| IsTaskExcuted | 1 | Low |
| JudgeHeadTailPos | 2 | Low |
| QueryWaitTask | 1 | Low |
| All others | 0 | None |

**Total: 6 test references to update. Very low blast radius.**

---

## 6. Execution Risk Assessment

### Safe (Sub-Phase 4A — TaskResManage extension):
Adding virtual methods to `TaskResManage` with defaults is backward-compatible. No behavioral change.

### Medium Risk (Sub-Phase 4B — Trivial override elimination):
Overrides like `GetPendingNum`, `GetCurSqPos`, `GetTaskPosHead/Tail` are 3-4 lines that just delegate. But the base Stream methods that call them must be verified:
- Does base `Stream::GetPendingNum()` return `pendingNum_.Value()` (Atomic member)?
- Does David `GetPendingNum()` return `TaskResManageDavid::GetPendingNum()`?
- These are DIFFERENT values! Can't unify without careful routing.

**Key insight**: The trivial overrides can't simply be removed by making base Stream call `taskResMang_->GetPendingNum()`, because Stars/DC streams don't use `taskResMang_` for pending count at all. The base method must check: if `taskResMang_` has David-style tracking → use it, else → use existing member.

This is actually more complex than initially thought. Two approaches:
1. **If-check in base**: `return (taskResMang_ && taskResMang_->IsPositionBased()) ? taskResMang_->GetPendingNum() : pendingNum_.Value()` — ugly but safe
2. **Keep overrides for now** and only eliminate the sync-method overrides where the David logic is more clearly separable
3. **Template method on Stream** where the base defines the structure and subclasses customize via the TaskResManage API

### Higher Risk (Sub-Phase 4C — Sync overrides):
`IsWaitFinish`, `JudgeTaskFinish`, `QueryWaitTask` have non-trivial circular buffer math with different semantics (ID-based vs position-based). Merging these into base Stream is the most complex part.

---

## 7. Revised Recommendation

The original idea of "make TaskResManage polymorphic to eliminate ~13 overrides" is more nuanced than expected:

**The problem**: Base Stream methods use `pendingNum_` (Atomic), `taskPosHead_` (Atomic), `taskPosTail_` (Atomic) directly. David overrides use `TaskResManageDavid` APIs. These track DIFFERENT things (Stream members track the per-Stream state, TaskResManage tracks the per-pool state). Unifying them requires understanding whether they're semantically equivalent.

**Safer approach for Phase 4**:
1. Add polymorphic methods to TaskResManage (zero risk — additive only)
2. Eliminate only the overrides where David just delegates without extra logic AND where the base Stream method is simple enough to add a `taskResMang_` path
3. Start with the 5 simplest: `GetCurSqPos`, `GetDelayRecycleTaskSqeNum`, `GetTaskPosHead`, `GetTaskPosTail`, `GetTaskIdByPos`
4. Leave `GetPendingNum` and sync methods for a later sub-phase after the simpler ones are validated

**Expected realistic outcome**: ~5-8 overrides eliminated from DavidStream, ~3-4 from XpuStream. Not 13, but still meaningful.

---

## 8. Additional Dynamic Cast Sites (Outside DavidStream/XpuStream)

The `task_recycle/v200/` directory also has extensive `dynamic_cast<TaskResManageDavid*>` usage:

| File | Casts | Methods Called |
|------|-------|---------------|
| `task_recycle.cc` | 8 | `GetTaskPosHead()`, `GetTaskPosTail()`, `GetHeadTail()`, `IsEmpty()` |
| `task_recycle_send_sync.cc` | 2 | `GetTaskPosHead()`, `GetTaskPosTail()` |
| `task_recycle_cqrpt_base.cc` | 1 | `GetTaskPosHead()` |

**Total: 11 dynamic_casts in task_recycle code that would also be eliminated by making TaskResManage polymorphic.**

These external callers access `stm->taskResMang_` directly and cast it. If we add virtual methods to `TaskResManage`, these can be simplified to:
```cpp
// Before:
(dynamic_cast<TaskResManageDavid *>(stm->taskResMang_))->GetTaskPosHead()
// After:
stm->taskResMang_->GetTaskPosHead()
```

This is actually the **strongest argument** for Phase 4: the benefit extends well beyond DavidStream/XpuStream overrides into the task_recycle subsystem.

---

## 9. Semantic Difference Summary

| Tracking | Stars/DC (base Stream) | David/Xpu |
|----------|----------------------|-----------|
| Head position | `Stream::taskPosHead_` (Atomic) | `TaskResManageDavid::taskResAHead_` (Atomic) |
| Tail position | `Stream::taskPosTail_` (Atomic) | `TaskResManageDavid::taskResATail_` (Atomic) |
| Pending count | `Stream::pendingNum_` (Atomic) | `TaskResManageDavid::GetPendingNum()` (computed) |
| Task pool size | `Stream::sqDepth_` | `TaskResManage::taskPoolNum_` |
| Position tracking | `Stream::taskPosHead_/Tail_` comment says "only for stars" | `TaskResManageDavid::taskResAHead_/ATail_` is the canonical source |

The **key insight**: Stars/DC streams and David/Xpu streams track positions via completely different members. The virtual `GetTaskPosHead()/GetTaskPosTail()` on `Stream` returns `taskPosHead_/Tail_` for Stars but David overrides return `TaskResManageDavid::taskResAHead_/ATail_`. Making `TaskResManage` polymorphic only helps when code accesses `taskResMang_->` directly — it does NOT help the Stream virtual method overrides unless we change base Stream to route through `taskResMang_`.

**This means the approach must be two-pronged:**
1. **TaskResManage polymorphism** → eliminates 11 `dynamic_cast`s in `task_recycle/` and helps DavidStream/XpuStream internal code
2. **Stream base routing** → for `GetTaskPosHead()/GetTaskPosTail()/GetPendingNum()` on Stream, base should route to `taskResMang_` when the impl is David-based. But this requires careful handling since Stars uses `taskPosHead_` and David uses `taskResMang_->GetTaskPosHead()` which are different values.

**Or simpler**: just add the virtuals to TaskResManage and let the Stream overrides stay. The big win is the 11 casts in task_recycle/ + eliminating the need for subclasses to `dynamic_cast` in their own methods. Some DavidStream overrides that ONLY exist to cast-and-delegate (GetCurSqPos, GetDelayRecycleTaskSqeNum, GetTaskPosHead, GetTaskPosTail, GetPendingNum) can then call `taskResMang_->` in the base.

---

## 10. Final Execution Strategy

### Phase 4A (Safe, Additive Only):
1. Add virtual `GetTaskPosHead()`, `GetTaskPosTail()`, `GetPendingNum()`, `GetHeadTail()`, `IsEmpty()` to `TaskResManage`
2. Default implementations use existing `taskResHead_/taskResTail_/taskPoolNum_`
3. `TaskResManageDavid` already has these — just mark them `override`
4. **Zero behavioral change. Pure additive.**

### Phase 4B (Low Risk):
1. Replace all `dynamic_cast<TaskResManageDavid*>(taskResMang_)->GetTaskPosHead()` with `taskResMang_->GetTaskPosHead()` everywhere (DavidStream, XpuStream, task_recycle/)
2. Same for `GetTaskPosTail()`, `GetPendingNum()`, `GetHeadTail()`, `IsEmpty()`
3. **This is a search-and-replace with the same semantics. Low risk.**
4. Estimated: ~30 dynamic_casts eliminated

### Phase 4C (Medium Risk):
1. For the DavidStream/XpuStream overrides that ONLY wrap `taskResMang_->Method()`:
   - `GetCurSqPos()` → base can `return taskResMang_->GetTaskPosTail()` (but Stars base returns `taskPersistentTail_`, different!)
   - Need to verify: does Stars ever call `GetCurSqPos()` via base?
   - If not (David/Xpu-only method), safe to change base.
   - If yes, need conditional dispatch in base.
2. Evaluate per-method whether elimination is safe

**Phase 4A+4B alone gives 80% of the benefit with minimal risk.**
