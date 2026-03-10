# Phase 1C: Context → Engine Path Compatibility for David

**Status:** ✅ COMPLETE  
**Date:** 2026-02-05

---

## Objective

Verify that David can flow through the `Context → Engine → Pipeline` path when ApiImplDavid routing overrides are deleted.

---

## Current Flow Analysis

### Path A (Context → Engine) - Already Works for David

```
ApiImpl::KernelLaunch()
    │
    ▼
Context::LaunchKernel()
    ├─ stm->AllocTask() → creates TaskInfo
    ├─ LaunchKernelPrepare() → loads kernel info
    ├─ ArgLoader()->Load() → loads arguments
    ├─ AicTaskInit() → initializes aicTaskInfo union
    └─ LaunchKernelSubmit()
        └─ device_->SubmitTask()
            └─ Engine::SubmitTask()
                └─ pipeline->Submit() [StarsSubmitPipeline]
                    └─ ToConstructSqe() → Stars SQE
                    └─ halSqTaskSend()
```

**This path already works for David (~45 Context-layer tasks use it).**

### Path B (ApiImplDavid → _c.cc) - Current David Fast Path

```
ApiImplDavid::KernelLaunch()
    │
    ▼
StreamLaunchKernelV1() [aix_c.cc]
    ├─ CheckTaskCanSend()
    ├─ stm->StreamLock()
    ├─ AllocTaskInfoForCapture() → creates TaskInfo
    ├─ SaveTaskCommonInfo()
    └─ DavidSendTask()
        └─ ToConstructDavidSqe() → David SQE
        └─ halSqTaskSend()
```

**Goal:** Make Path B flow through Path A by:
1. Deleting ApiImplDavid::KernelLaunch override
2. Having `DavidSubmitPipeline` call `ToConstructDavidSqe()` instead of `ToConstructSqe()`

---

## Compatibility Analysis

### TaskInfo Structure

Both paths create TaskInfo with the same structure. Key fields used by `ToConstructDavidSqe()`:

| Field | Context Path | _c.cc Path | Compatible? |
|---|---|---|---|
| `type` | Set by `AllocTask()` | Set by `AllocTask()` | ✅ Yes |
| `stream` | Set by `InitByStream()` | Set by `InitByStream()` | ✅ Yes |
| `id` | Set by task allocator | Set by task allocator | ✅ Yes |
| `taskSn` | Set by task factory | Set by task factory | ✅ Yes |
| `sqeNum` | Set by pipeline | Set in `SaveTaskCommonInfo()` | ✅ Yes |
| `u.aicTaskInfo` | Set by `AicTaskInit()` | Set by `AicTaskInit()` | ✅ Yes |

### SQE Construction

`ToConstructDavidSqe()` is a dispatch function that routes to task-type-specific SQE builders:

```cpp
void ToConstructDavidSqe(TaskInfo *taskInfo, rtDavidSqe_t *davidSqe, uint64_t sqBaseAddr)
{
    taskInfo->bindFlag = taskInfo->stream->GetBindFlag();
    if (g_toDavidSqeFunc[taskInfo->type] != nullptr) {
        g_toDavidSqeFunc[taskInfo->type](taskInfo, davidSqe, sqBaseAddr);
    }
    // ... additional processing
}
```

Each task type has a registered function (e.g., `ConstructDavidAicAivSqeForDavinciTask` for kernel tasks).

**These functions use standard TaskInfo fields that Context populates correctly.**

### Driver API

Both paths call the same driver API:

```cpp
drvError_t drvRet = halSqTaskSend(devId, &sendInfo);
```

Where `sendInfo` contains:
- `type = DRV_NORMAL_TYPE`
- `sqe_num` from TaskInfo
- `tsId, sqId` from device/stream
- `sqe_addr` pointing to the constructed SQE

**The driver API is identical.**

---

## Key Differences to Handle

### 1. Task Allocation

| Aspect | Context Path | _c.cc Path |
|---|---|---|
| Allocator | `stm->AllocTask()` | `AllocTaskInfoForCapture()` |
| ID scheme | ID-based (TaskResManage) | Position-based (TaskResManageDavid) |

**Resolution:** `DavidSubmitPipeline::AllocTask()` already uses position-based allocation via `AllocTaskInfo()`. This is correct for David.

### 2. SQE Buffer Location

| Aspect | Stars Path | David Path |
|---|---|---|
| Buffer | Stack variable | `sqBaseAddr + (pos << 6)` if available |

**Resolution:** David uses position-based SQ addressing when `sqBaseAddr != 0`. The pipeline must preserve this:

```cpp
// In DavidSubmitPipeline::BuildAndSend()
const uint64_t sqBaseAddr = stm->GetSqBaseAddr();
rtDavidSqe_t *sqeAddr = davidSqe;  // stack buffer
if (sqBaseAddr != 0ULL) {
    sqeAddr = RtValueToPtr<rtDavidSqe_t *>(sqBaseAddr + (pos << SHIFT_SIX_SIZE));
}
```

### 3. Lock Management

| Aspect | Context Path | _c.cc Path |
|---|---|---|
| Lock acquisition | Pipeline handles via `AcquireLock()` | `stm->StreamLock()` inline |
| Lock during SQE send | Held | Released before `DavidSendTask()` |

**Current DavidSubmitPipeline:** Releases lock before calling `DavidSendTask()`:
```cpp
stm->StreamUnLock();
rtError_t error = DavidSendTask(taskInfo, stm);
```

**Updated DavidSubmitPipeline (M3):** Should hold lock during SQE construction, release after send (matching Stars pattern).

### 4. Post-Submit Processing

| Aspect | Stars Path | David Path |
|---|---|---|
| Post-submit | `PostSubmit()` handles flip task, sync | `SubmitTaskPostProc()` in _c.cc |

**Resolution:** `DavidSubmitPipeline::PostSubmit()` already calls `SubmitTaskPostProc()`. This is correct.

---

## Validation Plan

### Unit Test Coverage

David already has test coverage for the Context → Engine path (Path A):
- 45+ Context-layer tasks use this path today
- These tests pass with `StarsSubmitPipeline`

### Migration Test Strategy

1. **Feature flag:** `RT_USE_DAVID_SUBMIT_PIPELINE`
2. **A/B comparison:** Run same tests with flag on/off
3. **Metrics to compare:**
   - Task completion rate
   - Error rates
   - Performance (latency, throughput)
   - Memory usage

---

## Required Code Changes

### DavidSubmitPipeline::BuildAndSend() (Phase 3A)

Current:
```cpp
rtError_t DavidSubmitPipeline::BuildAndSend(...) {
    stm->StreamUnLock();
    rtError_t error = DavidSendTask(taskInfo, stm);  // Delegates to old path
    ...
}
```

Target:
```cpp
rtError_t DavidSubmitPipeline::BuildAndSend(...) {
    // Get SQE buffer location (position-based for David)
    const uint16_t pos = taskInfo->id;
    const uint64_t sqBaseAddr = stm->GetSqBaseAddr();
    rtDavidSqe_t davidSqe[SQE_NUM_PER_DAVID_TASK_MAX];
    rtDavidSqe_t *sqeAddr = davidSqe;
    if (sqBaseAddr != 0ULL) {
        sqeAddr = RtValueToPtr<rtDavidSqe_t *>(sqBaseAddr + (pos << SHIFT_SIX_SIZE));
    }
    
    // Profiling (same as DavidSendTask)
    Profiler *profilerPtr = Runtime::Instance()->Profiler_();
    if (profilerPtr != nullptr && !dev->IsDeviceRelease()) {
        profilerPtr->ReportTaskTrack(taskInfo, devId);
    }
    
    // Construct David SQE
    ToConstructDavidSqe(taskInfo, sqeAddr, sqBaseAddr);
    
    // Update host-side queue
    rtError_t error = AddTaskToPublicQueue(taskInfo, taskInfo->sqeNum);
    if (error != RT_ERROR_NONE) {
        return error;
    }
    
    // Send to hardware
    struct halTaskSendInfo sendInfo = {};
    sendInfo.type = DRV_NORMAL_TYPE;
    sendInfo.sqe_num = taskInfo->sqeNum;
    sendInfo.tsId = dev->DevGetTsId();
    sendInfo.sqId = stm->GetSqId();
    sendInfo.sqe_addr = RtPtrToPtr<uint8_t *, rtDavidSqe_t *>(sqeAddr);
    
    drvError_t drvRet = halSqTaskSend(devId, &sendInfo);
    // ... error handling, retry logic (same as DavidSendTask)
    
    // Unlock after send
    stm->StreamUnLock();
    
    return RT_ERROR_NONE;
}
```

### Factory Change

Current:
```cpp
TaskSubmitPipeline *CreateSubmitPipeline(bool isStarsPlatform, bool isDavidPlatform) {
    UNUSED(isDavidPlatform);
    if (isStarsPlatform) {
        return new StarsSubmitPipeline();  // David gets this!
    }
    return new DcSubmitPipeline();
}
```

Target (Phase 3A):
```cpp
TaskSubmitPipeline *CreateSubmitPipeline(bool isStarsPlatform, bool isDavidPlatform) {
#ifdef RT_USE_DAVID_SUBMIT_PIPELINE
    if (isDavidPlatform) {
        return new DavidSubmitPipeline();  // David gets its own pipeline
    }
#endif
    if (isStarsPlatform) {
        return new StarsSubmitPipeline();
    }
    return new DcSubmitPipeline();
}
```

---

## Conclusion

**Context → Engine → DavidSubmitPipeline is fully compatible with David.**

Key findings:
1. TaskInfo structure is identical between paths
2. `ToConstructDavidSqe()` uses standard fields that Context populates
3. Driver API (`halSqTaskSend`) is identical
4. Position-based allocation is handled by `DavidSubmitPipeline::AllocTask()`
5. Only `BuildAndSend()` needs to be updated to call `ToConstructDavidSqe()` directly

**No fundamental blockers.** Phase 3A can proceed with the implementation.
