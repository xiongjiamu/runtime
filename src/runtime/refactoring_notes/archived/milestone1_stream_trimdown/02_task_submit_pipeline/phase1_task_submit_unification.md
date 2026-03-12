# Phase 1: Extract Task Submit into Unified Interface — Detailed Design

**Date:** 2026-01-30  
**Status:** DESIGN ONLY — no code changes yet  
**Depends on:** Phase 2 (SQE builder extraction) should be complete first  
**Risk:** Medium — changes the submit path; mitigate with feature flag

---

## 1. Problem Statement

There are **three separate task submit paths** handling the same conceptual operation (allocate task → build command → send to hardware). They are scattered across two files in two version directories, with significant code duplication:

| Function | File | LOC | Hardware Path |
|----------|------|-----|---------------|
| `SubmitTaskDc` + `AllocTaskAndSendDc` | `v100/task_submit.cc` | ~320 | DaVinci Cloud (DC) — v100 |
| `SubmitTaskStars` + `AllocTaskAndSendStars` | `v100/task_submit.cc` | ~280 | Stars/David — v200 (confusingly in v100 dir) |
| `DavidSendTask` + `AllocTaskInfo` | `v200/task_david.cc` | ~260 | David — v200 fast-launch path |

**Confusing naming:** The v100 file (`task_submit.cc`) contains `SubmitTaskStars()` — a Stars/v200 function living in the v100 directory. This is a historical artifact of incremental development.

**Duplication analysis:** The three paths share ~80% of their logic structure:
1. Validate stream/context state
2. Try to recycle completed tasks (make room)
3. Spin-wait if task queue is full
4. Allocate a TaskInfo slot
5. Load argument info (args → device memory)
6. Save task info, assign task ID
7. Build the command (SQE for Stars/David, TsCmdBuf for DC)
8. Add task to stream's task list
9. Send command to hardware via `halSqMsgSend` (DC) or `halSqTaskSend` (Stars/David)
10. Handle post-send sync/flip-task logic

---

## 2. Current Architecture Analysis

### 2.1 Entry Point: `Engine::SubmitTask()`

```
Engine::SubmitTask(workTask, flipTaskId, timeout)
  ├── if taskResMang_ == nullptr:
  │     └── Engine::SubmitTaskNormal(workTask, flipTaskId)  // old non-fast path
  │           └── Engine::SubmitSend(workTask, flipTaskId)  // virtual, dispatched by engine type
  │                 ├── StarsEngine::SubmitSend()  → Stars v200 path
  │                 ├── DirectHwtsEngine::SubmitSend()
  │                 └── AsyncHwtsEngine::SubmitSend()
  └── else:
        └── AllocTaskAndSend(workTask, stm, flipTaskId, timeout)  // fast-launch path
              ├── if IsStarsPlatform():
              │     └── SubmitTaskStars() → AllocTaskAndSendStars()   [v100/task_submit.cc]
              └── else:
                    └── SubmitTaskDc() → AllocTaskAndSendDc()         [v100/task_submit.cc]
```

**Key observation:** The `v200/task_david.cc` path (`DavidSendTask`) is called from `StarsEngine::SubmitSend()` → `StarsEngine::SendTask()`, which is the **non-fast-launch** path for v200. Meanwhile `AllocTaskAndSendStars` in `v100/task_submit.cc` is the **fast-launch** path for v200. Two submit paths for the same hardware generation!

### 2.2 DC Path (v100) — `AllocTaskAndSendDc()`

**File:** `v100/task_submit.cc`, lines 131–232

Flow:
1. Validate stream (not coprocessor, valid ID)
2. `engine->TryRecycleTask(stm)` — proactive reclaim
3. Spin-wait while `stm->IsTaskLimited()` with `engine->SendingWait()`
4. Get SQ memory via `halSqMemGet()` with mutex-based locking (`stmSqCqManage->GetSqMutex(sqId)`)
5. Retry `halSqMemGet()` in a loop if command is null
6. Allocate TaskInfo via `stm->taskResMang_->AllocTaskInfoByTaskResId()`, retry with reclaim
7. `LoadArgsInfo()` — load kernel/aicpu args
8. `SaveTaskInfo()`, assign profiling flag, update flip num
9. `ToCommand()` — build DC-format command (TsCmdBuf)
10. `engine->TryAddTaskToStream()` — add to stream task list
11. `engine->ProcessTaskWait()` — handle task dependencies
12. `halSqMsgSend()` — send to hardware

**Unique to DC:**
- Uses `halSqMemGet/halSqMsgSend` (SQ memory-mapped interface)
- Mutex-based SQ locking via `StreamSqCqManage`
- DC command format (`rtTsCmdSqBuf_t`)
- No stream-level lock (uses SQ mutex instead)

### 2.3 Stars Path (v100) — `AllocTaskAndSendStars()`

**File:** `v100/task_submit.cc`, lines 367–554

Flow:
1. `engine->TryRecycleTask(stm)` — proactive reclaim
2. Spin-wait while `stm->GetLimitFlag()` with `engine->SendingWaitProc()`
3. `stm->StreamLock()` — stream-level locking (not SQ mutex)
4. Check `stm->abortStatus_`
5. Allocate TaskInfo via `stm->taskResMang_->AllocTaskInfoByTaskResId()`, retry with reclaim
6. `LoadArgsInfo()` — load args
7. `SaveTaskInfo()`, profiling, flip num
8. `ToConstructSqe()` — build Stars SQE format
9. `engine->AddTaskToStream()` — update head/tail
10. `halSqTaskSend()` with retry loop
11. `stm->StreamUnLock()`

**Unique to Stars (vs DC):**
- Uses `halSqTaskSend` (task-based send, not memory-mapped)
- Stream-level lock (not SQ mutex)
- Stars SQE format (`rtStarsSqe_t`)
- Software SQ support path (`IsSoftwareSqEnable`)
- Different flow-control (`GetLimitFlag` vs `IsTaskLimited`)

### 2.4 David Path (v200) — `DavidSendTask()`

**File:** `v200/task_david.cc`, lines 241–309

Flow:
1. Build SQE from `sqBaseAddr` or stack buffer
2. `ToConstructDavidSqe()` — build David SQE format
3. `AddTaskToPublicQueue()` → `stm->StarsAddTaskToStream()`
4. `halSqTaskSend()` with retry loop
5. `SetFlipTaskNum()`

**Note:** This function does NOT include task allocation — that happens upstream in `AllocTaskInfo()` (same file, lines 199–239) which uses `TaskResManageDavid` (position-based allocation, different from v100's `AllocTaskInfoByTaskResId`).

**Unique to David:**
- David SQE format (`rtDavidSqe_t`) — 64-byte SQE
- Position-based task ID (task ID = SQ position)
- `TaskResManageDavid` with `AllocTaskInfoAndPos()`
- Public queue for task ordering
- Capture mode support (`AllocCaptureTaskInfo`, `AllocTaskInfoForCapture`)
- Separate `CheckTaskCanSend()` validation
- Different post-proc: `SubmitTaskPostProc()` with separate-send-and-recycle path

---

## 3. Duplication Analysis

### 3.1 Shared Logic (extractable to common base)

| Step | DC | Stars | David | Duplication % |
|------|-----|-------|-------|--------------|
| Context/abort check | `CheckContextTaskSend` | `stm->abortStatus_` check | `CheckTaskCanSend` | ~90% same intent |
| Try recycle | `engine->TryRecycleTask` | `engine->TryRecycleTask` | `TryToReclaimTask` | ~80% |
| Wait for capacity | `IsTaskLimited` + `SendingWait` | `GetLimitFlag` + `SendingWaitProc` | `AllocTaskInfo` retry loop | ~70% (different APIs) |
| Task allocation | `AllocTaskInfoByTaskResId` | `AllocTaskInfoByTaskResId` | `AllocTaskInfoAndPos` | ~50% (different managers) |
| Load args | `LoadArgsInfo` | `LoadArgsInfo` | (handled by caller) | 100% same function |
| Save task info | `SaveTaskInfo` | `SaveTaskInfo` | `SaveTaskCommonInfo` | ~85% |
| Build command | `ToCommand` | `ToConstructSqe` | `ToConstructDavidSqe` | 0% — completely different formats |
| Add to stream | `TryAddTaskToStream` | `AddTaskToStream` | `AddTaskToPublicQueue` | ~60% |
| Hardware send | `halSqMsgSend` | `halSqTaskSend` | `halSqTaskSend` | ~70% (Stars+David same API) |
| Retry on failure | Mutex + SQ memory retry | halSqTaskSend retry loop | halSqTaskSend retry loop | ~80% (Stars+David) |
| Post-send sync | `SyncTask` + `AllocAndSendFlipTask` | `SyncTask` + `AllocAndSendFlipTask` | `SubmitTaskPostProc` | ~60% |

### 3.2 Key Differences (must remain in version-specific code)

1. **Locking strategy:** DC uses SQ mutex; Stars uses stream lock; David uses stream lock + capture lock
2. **Task ID scheme:** DC/Stars use sequential `taskId % taskPool`; David uses SQ position
3. **TaskRes manager:** DC/Stars use `TaskResManage`; David uses `TaskResManageDavid`
4. **Command format:** `rtTsCmdSqBuf_t` (DC) vs `rtStarsSqe_t` (Stars) vs `rtDavidSqe_t` (David)
5. **Send API:** `halSqMsgSend` (DC) vs `halSqTaskSend` (Stars/David)
6. **Capture mode:** Only David supports stream capture
7. **Software SQ:** Only Stars has `IsSoftwareSqEnable` path

---

## 4. Proposed Design

### 4.1 Why NOT use the plan's `TaskSubmitter` interface as-is

The original plan proposed:
```cpp
class TaskSubmitter {
public:
    virtual rtError_t Submit(TaskInfo *task, Stream *stm, int32_t timeout) = 0;
};
```

**Problem:** The three paths differ not just in "how to submit" but also in:
- How to allocate tasks
- How to lock
- How to build commands
- How to handle post-submit actions

A single `Submit()` virtual method would still require each implementation to duplicate the full flow. We need a **template method pattern** instead, where the shared skeleton lives in the base and only the varying steps are virtual.

### 4.2 Revised Design: `TaskSubmitPipeline`

```cpp
// New file: src/runtime/feature/inc/task/task_submit_pipeline.hpp

class TaskSubmitPipeline {
public:
    virtual ~TaskSubmitPipeline() = default;

    // Main entry — template method pattern
    rtError_t Submit(TaskInfo *submitTask, Stream *stm, uint32_t *flipTaskId, int32_t timeout);

protected:
    // --- Steps that vary by hardware version ---

    // Step 1: Pre-validation (context/abort/device state)
    virtual rtError_t ValidateState(TaskInfo *submitTask, Stream *stm);

    // Step 2: Make room — try reclaim + wait for capacity
    virtual rtError_t EnsureCapacity(TaskInfo *submitTask, Stream *stm);

    // Step 3: Acquire lock appropriate for this path
    virtual void AcquireLock(Stream *stm) = 0;
    virtual void ReleaseLock(Stream *stm) = 0;

    // Step 4: Allocate task slot
    virtual rtError_t AllocTask(TaskInfo *submitTask, Stream *stm,
                                TaskInfo **taskInfo, uint32_t &pos, uint32_t sqeNum) = 0;

    // Step 5: Build hardware command
    virtual rtError_t BuildCommand(TaskInfo *taskInfo, Stream *stm, void *cmdBuffer) = 0;

    // Step 6: Add to stream task list
    virtual rtError_t AddToStream(TaskInfo *taskInfo, Stream *stm, uint32_t sqeNum) = 0;

    // Step 7: Send to hardware
    virtual rtError_t HardwareSend(TaskInfo *taskInfo, Stream *stm, void *cmdBuffer, uint32_t sqeNum) = 0;

    // Step 8: Post-send processing (sync, flip task, reclaim)
    virtual rtError_t PostSubmit(TaskInfo *submitTask, Stream *stm,
                                 uint32_t pos, uint32_t *flipTaskId, int32_t timeout);

    // --- Shared helpers (non-virtual, in base) ---
    rtError_t LoadAndPrepareArgs(TaskInfo *submitTask, Stream *stm, uint16_t taskResId);
    void SaveTaskState(TaskInfo *taskInfo, TaskInfo *submitTask, Stream *stm);
    rtError_t RetryHardwareSend(Stream *stm, uint32_t devId, struct halTaskSendInfo *sendInfo);
};
```

### 4.3 Concrete Implementations

```cpp
// DcSubmitPipeline — v100 DaVinci Cloud
class DcSubmitPipeline : public TaskSubmitPipeline {
protected:
    void AcquireLock(Stream *stm) override;     // SQ mutex via StreamSqCqManage
    void ReleaseLock(Stream *stm) override;
    rtError_t AllocTask(...) override;           // AllocTaskInfoByTaskResId
    rtError_t BuildCommand(...) override;        // ToCommand (TsCmdBuf format)
    rtError_t AddToStream(...) override;         // TryAddTaskToStream
    rtError_t HardwareSend(...) override;        // halSqMemGet + halSqMsgSend
};

// StarsSubmitPipeline — v100/v200 Stars (fast-launch)
class StarsSubmitPipeline : public TaskSubmitPipeline {
protected:
    void AcquireLock(Stream *stm) override;     // stm->StreamLock()
    void ReleaseLock(Stream *stm) override;     // stm->StreamUnLock()
    rtError_t AllocTask(...) override;           // AllocTaskInfoByTaskResId
    rtError_t BuildCommand(...) override;        // ToConstructSqe (Stars format)
    rtError_t AddToStream(...) override;         // AddTaskToStream
    rtError_t HardwareSend(...) override;        // halSqTaskSend with retry
};

// DavidSubmitPipeline — v200 David (non-fast-launch, position-based)
class DavidSubmitPipeline : public TaskSubmitPipeline {
protected:
    rtError_t ValidateState(...) override;       // CheckTaskCanSend + device state
    void AcquireLock(Stream *stm) override;     // stm->StreamLock()
    void ReleaseLock(Stream *stm) override;     // stm->StreamUnLock()
    rtError_t AllocTask(...) override;           // AllocTaskInfoAndPos via TaskResManageDavid
    rtError_t BuildCommand(...) override;        // ToConstructDavidSqe (David format)
    rtError_t AddToStream(...) override;         // AddTaskToPublicQueue
    rtError_t HardwareSend(...) override;        // halSqTaskSend with retry
    rtError_t PostSubmit(...) override;          // SubmitTaskPostProc + flip task
};
```

### 4.4 Pipeline Registration — Factory at Device Init

```cpp
// In Device or RawDevice initialization:
void RawDevice::InitSubmitPipeline() {
    if (isDavidPlatform()) {
        submitPipeline_ = std::make_unique<DavidSubmitPipeline>();
    } else if (isStarsPlatform()) {
        submitPipeline_ = std::make_unique<StarsSubmitPipeline>();
    } else {
        submitPipeline_ = std::make_unique<DcSubmitPipeline>();
    }
}
```

**Why runtime factory, not compile-time?**
- Currently, `v100/task_submit.cc` contains BOTH DC and Stars code, dispatched at runtime by `IsStarsPlatform()`
- The version directories (`v100`, `v200`) don't map cleanly to hardware versions
- A runtime factory makes the dispatch explicit and testable

### 4.5 Integration with Engine::SubmitTask

```cpp
// Before (current):
rtError_t Engine::SubmitTask(TaskInfo *workTask, uint32_t *flipTaskId, int32_t timeout) {
    if (workTask->stream->taskResMang_ == nullptr) {
        ret = SubmitTaskNormal(workTask, flipTaskId);  // old path
    } else {
        ret = AllocTaskAndSend(workTask, workTask->stream, flipTaskId, timeout);  // fast path
    }
}

// After (Phase 1):
rtError_t Engine::SubmitTask(TaskInfo *workTask, uint32_t *flipTaskId, int32_t timeout) {
    ret = workTask->stream->CheckContextTaskSend(workTask);
    ERROR_RETURN(ret, "context abort");

    TaskSubmitPipeline *pipeline = device_->GetSubmitPipeline();
    ret = pipeline->Submit(workTask, workTask->stream, flipTaskId, timeout);
}
```

**Note:** The `SubmitTaskNormal` → `SubmitSend` path (old non-fast-launch) would also be consolidated. `StarsEngine::SubmitSend()` currently calls into the David path; with the pipeline, it would delegate to `DavidSubmitPipeline::Submit()`.

---

## 5. File Changes — Detailed Manifest

### 5.1 New Files

| File | Purpose | Estimated LOC |
|------|---------|---------------|
| `inc/task/task_submit_pipeline.hpp` | Base class + interface declaration | ~80 |
| `src/task/task_submit_pipeline.cc` | Base class shared logic (`Submit` template method, `LoadAndPrepareArgs`, `SaveTaskState`, `RetryHardwareSend`) | ~200 |
| `src/task/task_submit/dc_submit_pipeline.hpp` | DC implementation header | ~30 |
| `src/task/task_submit/dc_submit_pipeline.cc` | DC-specific steps extracted from `AllocTaskAndSendDc` | ~180 |
| `src/task/task_submit/stars_submit_pipeline.hpp` | Stars implementation header | ~30 |
| `src/task/task_submit/stars_submit_pipeline.cc` | Stars-specific steps extracted from `AllocTaskAndSendStars` | ~200 |
| `src/task/task_submit/david_submit_pipeline.hpp` | David implementation header | ~30 |
| `src/task/task_submit/david_submit_pipeline.cc` | David-specific steps extracted from `DavidSendTask` + `AllocTaskInfo` | ~250 |

### 5.2 Modified Files

| File | Change | Justification |
|------|--------|---------------|
| `v100/task_submit.cc` | Remove `AllocTaskAndSend`, `AllocTaskAndSendDc`, `AllocTaskAndSendStars`, `SubmitTaskDc`, `SubmitTaskStars`. Keep `LoadArgsInfo`, `LoadArgsInfoForAicoreKernelTask`, `AllocAndSendFlipTask` (still used). | Functions migrated to pipeline classes |
| `v200/task_david.cc` | Remove `DavidSendTask`, `AllocTaskInfo`, `AllocCaptureTaskInfo`, `CheckTaskCanSend`, `SaveTaskCommonInfo`, `SubmitTaskPostProc`. Keep `TaskRollBack`, `ProcAicpuTask`, capture helpers, profiling utilities. | Functions migrated to DavidSubmitPipeline |
| `inc/task/task_submit.hpp` | Remove declarations for `SubmitTaskDc`, `SubmitTaskStars`, `AllocTaskAndSend`, `AllocTaskAndSendDc`, `AllocTaskAndSendStars`. Add `#include "task_submit_pipeline.hpp"`. | Header cleanup |
| `inc/task/task_david.hpp` | Remove declarations for `DavidSendTask`, `AllocTaskInfo`, `AllocTaskInfoForCapture`, `CheckTaskCanSend`, `SaveTaskCommonInfo`, `SubmitTaskPostProc`. | Header cleanup |
| `engine/engine.cc` | `Engine::SubmitTask()` delegates to `TaskSubmitPipeline::Submit()` instead of branching between `SubmitTaskNormal`/`AllocTaskAndSend`. | Single dispatch point |
| `engine/stars/stars_engine.cc` | `StarsEngine::SubmitSend()` delegates to pipeline. Eventually becomes pass-through or removed. | Unified submit path |
| `device/raw_device.cc` (or equivalent) | Add `submitPipeline_` member, `InitSubmitPipeline()`, `GetSubmitPipeline()`. | Pipeline ownership |
| CMakeLists.txt (runtime feature) | Add new `.cc` files to compile targets. | Build integration |

### 5.3 Files NOT Changed (and why)

| File | Reason to keep unchanged |
|------|-------------------------|
| `v200_base/stars_david.cc` | SQE construction — handled by Phase 2 (separate concern) |
| `stream.cc` / `stream_david.cc` | Stream management — handled by Phase 3 |
| `engine/hwts/*.cc` | HWTS engines — out of scope (different submit mechanism) |
| `task_submit/xpu/task_xpu.cc` | XPU path — out of scope per plan |

---

## 6. Migration Strategy

### 6.1 Feature Flag Approach

```cpp
// In runtime config or macro:
#define RT_USE_SUBMIT_PIPELINE  // Enable new path

rtError_t Engine::SubmitTask(TaskInfo *workTask, uint32_t *flipTaskId, int32_t timeout) {
#ifdef RT_USE_SUBMIT_PIPELINE
    TaskSubmitPipeline *pipeline = device_->GetSubmitPipeline();
    return pipeline->Submit(workTask, workTask->stream, flipTaskId, timeout);
#else
    // Original path preserved during transition
    if (workTask->stream->taskResMang_ == nullptr) {
        return SubmitTaskNormal(workTask, flipTaskId);
    } else {
        return AllocTaskAndSend(workTask, workTask->stream, flipTaskId, timeout);
    }
#endif
}
```

**Justification:** The feature flag allows:
- A/B testing between old and new paths
- Quick rollback if regressions found
- Incremental migration (enable per-platform)

### 6.2 Execution Steps (in order)

1. **Create `TaskSubmitPipeline` base class** — define interface, implement `Submit()` template method and shared helpers
2. **Create `DcSubmitPipeline`** — extract from `AllocTaskAndSendDc`, test DC path
3. **Create `StarsSubmitPipeline`** — extract from `AllocTaskAndSendStars`, test Stars path
4. **Create `DavidSubmitPipeline`** — extract from `DavidSendTask` + `AllocTaskInfo`, test David path
5. **Wire into `Engine::SubmitTask`** behind feature flag
6. **Run full UT** — verify 6,610 tests, 0 regressions
7. **Remove feature flag** once stable
8. **Clean up old code** — remove migrated functions from `v100/task_submit.cc` and `v200/task_david.cc`

---

## 7. Risks and Mitigations

| Risk | Impact | Mitigation |
|------|--------|------------|
| Locking semantics differ between paths | Race conditions if lock/unlock not exactly preserved | Each pipeline implements its own lock strategy; unit test concurrent submit |
| David capture mode is complex | Capture task allocation has special flow | `DavidSubmitPipeline` overrides `AllocTask` to handle capture; existing capture tests validate |
| Post-submit sync logic differs subtly | Stream sync/flip-task behavior could regress | Each pipeline overrides `PostSubmit`; test sync-requiring task types specifically |
| Software SQ path (Stars only) | May break if not preserved in StarsSubmitPipeline | Explicitly handle in `StarsSubmitPipeline::HardwareSend()` |
| Performance regression from virtual dispatch | Extra indirection on hot path | Pipeline is created once per device, not per submit; vtable cost is negligible vs hardware send |

---

## 8. Consistency with Overall Refactoring Plan

| Plan element | This design | Consistent? |
|-------------|-------------|-------------|
| "Single kernel launch entry point" | `TaskSubmitPipeline::Submit()` | ✅ |
| "`TaskSubmitter` interface" | Renamed to `TaskSubmitPipeline` (template method > single virtual) | ✅ (improved) |
| "DcTaskSubmitter, StarsTaskSubmitter, DqsTaskSubmitter" | `DcSubmitPipeline`, `StarsSubmitPipeline`, `DavidSubmitPipeline` | ✅ (DQS inherits David) |
| "Extract common logic into TaskSubmitterBase" | Base class `TaskSubmitPipeline` with shared helpers | ✅ |
| "Register via factory at device init" | `RawDevice::InitSubmitPipeline()` | ✅ |
| "~1,800 LOC refactored" | ~1,113 LOC in submit files + ~260 LOC in engine = ~1,370 LOC affected | ✅ (close) |
| Phase 5 compatibility (unified engine path) | Pipeline replaces `SubmitSend` virtual — Phase 5 becomes removing old engine dispatch | ✅ |

---

## 9. Open Questions (to resolve before implementation)

1. **DQS (v201) path:** `StreamWithDqs` inherits from `DavidStream`. Does it need its own pipeline, or does `DavidSubmitPipeline` handle it? → Need to verify if DQS has any submit-level differences.

2. **HWTS engines:** `DirectHwtsEngine::SubmitSend()` and `AsyncHwtsEngine::SubmitSend()` also have submit logic. Should they get pipelines too, or remain separate? → Plan says Phase 5 handles this.

3. **`AllocAndSendFlipTask`:** Used by both DC and Stars post-submit. Should it move into the base class `PostSubmit`, or stay as a shared utility? → Recommend keeping as utility, called from `PostSubmit` override.

4. **Performance baseline:** Should we capture submit latency benchmarks before/after? → Recommend: yes, via the existing `TIMESTAMP_BEGIN/END` macros.

---

## 10. Metrics

| Metric | Before | After |
|--------|--------|-------|
| Task submit functions | 3 (`SubmitTaskDc` + `SubmitTaskStars` + `DavidSendTask`) | 1 (`TaskSubmitPipeline::Submit`) |
| Duplicated alloc+send logic | ~800 LOC across 3 functions | ~200 LOC in base class (shared) |
| Version-confused files | `v100/task_submit.cc` contains Stars code | Each pipeline in its own file, named by hardware |
| Entry points in Engine | 2 (`SubmitTaskNormal` + `AllocTaskAndSend`) | 1 (`pipeline->Submit`) |
| Testability | Must test through full Engine path | Each pipeline step testable via mock Stream/Device |
