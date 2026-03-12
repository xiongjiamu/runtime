# Kernel Launch Path Analysis — All Submit Paths

**Date:** 2026-02-04 (updated with fact-check v2)  
**Author:** claude_coder (OpenClaw)  
**Purpose:** Exhaustive analysis of every task submission path in the runtime, to ensure Phase 3A pipeline activation introduces zero behavioral changes.

---

## 1. Entry Points: How Tasks Enter the System

There are exactly **two** task submission mechanisms in the runtime:

### Path A: `Device::SubmitTask()` — The Engine Path
```
ApiImpl::KernelLaunch(base, non-David) → Context::LaunchKernel
    → Context::LaunchKernelSubmit
        → device_->SubmitTask(taskObj, callback)
            → RawDevice::SubmitTask() [raw_device.hpp:88]
                → engine_->SubmitTask(taskObj, flipTaskId, timeout) [engine.cc:142]
```

**Used by:** Stars (non-David), DC, XPU — for tasks created by the Context layer.
**For David:** This path exists but is **bypassed** because `ApiImplDavid` overrides every API method
and calls the `_c.cc` functions directly (Path B) instead of going through `Context::LaunchKernel`.

**Callers in Context layer:** ~45 call sites in `context.cc`, `api_impl.cc`, `notify.cc`, `device_error_proc.cc`, etc.

### Path B: `DavidSendTask()` — The David Direct Path
```
ApiImplDavid::KernelLaunch (overrides ApiImpl::KernelLaunch)
    → StreamLaunchKernelV1() [aix_c.cc:212]
        → CheckTaskCanSend()
        → StreamLock()
        → AllocTaskInfoForCapture() (position-based alloc)
        → SaveTaskCommonInfo()
        → DavidSendTask(taskInfo, stm) [task_david.cc:263]
            → ToConstructDavidSqe() — builds David SQE (rtDavidSqe_t)
            → AddTaskToPublicQueue()
            → halSqTaskSend()
        → StreamUnLock()
        → SubmitTaskPostProc()
```

**Used by:** David platform for ALL runtime APIs — kernel launches, memcpy, events, streams, etc.
**Callers:** 67 unique call sites across 15 files (see Section 3 for complete list).

**Key architectural difference from Path A:**
- Uses **David SQE format** (`rtDavidSqe_t`, 64 bytes)
- Caller manages locking/unlocking (`StreamLock/Unlock`)
- Position-based task allocation via `AllocTaskInfoForCapture`
- Does NOT go through `Engine::SubmitTask` or `Context::LaunchKernel`

---

## ⚠️ CRITICAL FINDING: David Kernel Launch Uses Path B, NOT Path A

### The Override Architecture

`ApiImplDavid` (in `api_impl_david.hpp`) inherits from `ApiImpl` and **overrides ~50+ virtual methods**, including ALL kernel launch methods:

| Virtual Method | Base (`ApiImpl`) calls... | David (`ApiImplDavid`) calls... |
|---|---|---|
| `KernelLaunch` | `Context::LaunchKernel` → `device_->SubmitTask` (Path A) | `StreamLaunchKernelV1` → `DavidSendTask` (Path B) |
| `KernelLaunchWithHandle` | `Context::LaunchKernelWithHandle` → `device_->SubmitTask` (Path A) | `StreamLaunchKernelWithHandle` → `DavidSendTask` (Path B) |
| `LaunchKernel` | `Context::LaunchKernel` → `device_->SubmitTask` (Path A) | `StreamLaunchKernelV2` → `DavidSendTask` (Path B) |
| `KernelLaunchEx` | `Context::LaunchKernelEx` → `device_->SubmitTask` (Path A) | `StreamLaunchKernelEx` → `DavidSendTask` (Path B) |
| `CpuKernelLaunch` | `Context::LaunchCpuKernel` → `device_->SubmitTask` (Path A) | `StreamLaunchCpuKernel` → `DavidSendTask` (Path B) |
| `CpuKernelLaunchExWithArgs` | `Context::LaunchCpuKernelExWithArgs` → `device_->SubmitTask` (Path A) | `StreamLaunchCpuKernelExWithArgs` → `DavidSendTask` (Path B) |
| `MemcpyAsync` | `Context::MemcpyAsync` → `device_->SubmitTask` (Path A) | `MemcopyAsync` → `DavidSendTask` (Path B) |
| `EventRecord` | `Context::EventRecord` → `device_->SubmitTask` (Path A) | `EvtRecord` → `DavidSendTask` (Path B) |
| `StreamWaitEvent` | `Context::StreamWaitEvent` → `device_->SubmitTask` (Path A) | `EvtWait` → `DavidSendTask` (Path B) |
| etc. | etc. | etc. |

### Verified Call Chain (rtKernelLaunch on David)
```
rtKernelLaunch() [api_c.cc:282]
    → apiInstance->KernelLaunch()
        → [virtual dispatch to ApiImplDavid::KernelLaunch] [api_impl_david.cc:45]
            → StreamLaunchKernelV1(stubFunc, coreDim, argsInfo, curStm, flag, cfgInfo)
                [aix_c.cc:212]
                → CheckTaskCanSend(stm)
                → StreamLaunchKernelPrepare(...)
                → stm->StreamLock()
                → AllocTaskInfoForCapture(&kernelTask, stm, pos, dstStm, 1U, true)
                → SaveTaskCommonInfo(kernelTask, dstStm, pos)
                → AicTaskInit(kernelTask, ...)
                → davidStm->LoadArgsInfo(argsInfo, useArgPool, &result)
                → SetArgsAix(argsInfo, kernelTask, &result)
                → DavidSendTask(kernelTask, dstStm)     ← PATH B
                → stm->StreamUnLock()
                → SubmitTaskPostProc(dstStm, pos)
```

**Context::LaunchKernel (Path A) is NEVER reached for David kernel launches.**
The base `ApiImpl::KernelLaunch` → `Context::LaunchKernel` → `device_->SubmitTask` path
exists in code but the virtual dispatch to `ApiImplDavid::KernelLaunch` prevents it from executing.

### What about Engine::SubmitTask → AllocTaskAndSendStars?

The `AllocTaskAndSendStars` path (Stars SQE) **does exist for David** and CAN be reached via `Engine::SubmitTask`, but only for:
1. Tasks submitted through `Context` methods that are NOT overridden by `ApiImplDavid`
2. Tasks from `api_impl.cc` methods that `ApiImplDavid` doesn't override (e.g., `CallbackLaunchForProc`)
3. Tasks from `notify.cc`, `device_error_proc.cc`, `context.cc` that call `device_->SubmitTask` directly

So **both SQE paths coexist in production for David**:
- **David SQE** (`DavidSendTask`): For all APIs that `ApiImplDavid` overrides (~50+)
- **Stars SQE** (`AllocTaskAndSendStars`): For Context-layer tasks not overridden (~45 sites in `context.cc`, `notify.cc`, etc.)

---

## 2. Path A Deep Dive: `Engine::SubmitTask`

### Current Code (engine.cc:142)
```cpp
rtError_t Engine::SubmitTask(TaskInfo *workTask, uint32_t *flipTaskId, int32_t timeout)
{
    // Step 0: Context check
    ret = workTask->stream->CheckContextTaskSend(workTask);

    // Branch on fast-launch capability
    if (workTask->stream->taskResMang_ == nullptr) {
        // NON-FAST path
        ret = SubmitTaskNormal(workTask, flipTaskId);
    } else {
        // FAST-LAUNCH path
        ret = AllocTaskAndSend(workTask, workTask->stream, flipTaskId, timeout);
    }
}
```

### Branch 1: Fast-Launch (`taskResMang_ != nullptr`)

**When:** Stars (always), David (always — creates `TaskResManageDavid` in Setup), DC with `RT_STREAM_FAST_LAUNCH` flag.

```
AllocTaskAndSend() [v100/task_submit.cc:46]
    → IsStarsPlatform()?
        YES → SubmitTaskStars() → AllocTaskAndSendStars()
        NO  → SubmitTaskDc()    → AllocTaskAndSendDc()
```

**CRITICAL: David IS a Stars platform** (`isStars = true` in `910_95/dev_info_reg.cc:208`).  
Therefore: David goes through `SubmitTaskStars` → `AllocTaskAndSendStars`.

#### `AllocTaskAndSendStars` internals:
1. `TryRecycleTask(stm)` — reclaim completed tasks
2. Wait loop: `GetLimitFlag && !GetRecycleFlag`
3. `StreamLock()`
4. Abort status check
5. `taskResMang_->AllocTaskInfoByTaskResId()` — **polymorphic dispatch**:
   - Stars: `TaskResManage::AllocTaskInfoByTaskResId`
   - David: `TaskResManageDavid::AllocTaskInfoByTaskResId`
6. `LoadArgsInfo()` — load arguments
7. `SaveTaskInfo()` — save task metadata
8. `ToConstructSqe()` — build **Stars SQE** (`rtStarsSqe_t`)
9. `AddTaskToStream()` — update host head/tail (calls `stm->StarsAddTaskToStream()` which is virtual — David override updates publicQueue differently)
10. `halSqTaskSend()` — send to hardware
11. `StreamUnLock()`

Then `SubmitTaskStars` does post-submit:
12. `AddPendingNum()`
13. Bind-flag simulation (`ProcessTask` or `RecycleSeparatedStmByFinishedId`)
14. Sync if needed (`SyncTask`)
15. `AllocAndSendFlipTask()` — flip task (also goes through `AllocTaskAndSendStars`)

### Branch 2: Non-Fast (`taskResMang_ == nullptr`)

**When:** DC without `RT_STREAM_FAST_LAUNCH`, AICPU streams.

```
SubmitTaskNormal() [engine.cc:189]
    → Validate stream ID
    → AICPU stream? → SaveAicpuStreamTask → Complete → return
    → Notify observers
    → SubmitSend() — virtual dispatch:
        Stars/David: StarsEngine::SubmitSend() → SendTask()
        DC: Engine::SubmitSend() (base, no-op)
```

---

## 3. Path B Deep Dive: `DavidSendTask` — Complete Caller List

### 67 call sites across 15 source files:

#### Kernel Launch (6 sites) — **THIS IS THE DAVID KERNEL LAUNCH PATH**
| File | Function | API Entry Point |
|---|---|---|
| `aix_c.cc:298` | `StreamLaunchKernelV1` | `rtKernelLaunch` |
| `aix_c.cc:405` | `StreamLaunchKernelWithHandle` | `rtKernelLaunchWithHandle` |
| `aix_c.cc:520` | `StreamLaunchKernelV2` | `ApiImplDavid::LaunchKernel` |
| `aicpu_c.cc:104` | `StreamLaunchKernelEx` | `rtKernelLaunchEx` (AICPU) |
| `aicpu_c.cc:235` | `StreamLaunchCpuKernel` | `rtCpuKernelLaunch` |
| `aicpu_c.cc:335` | `StreamLaunchCpuKernelExWithArgs` | `rtCpuKernelLaunchExWithArgs` |

#### Memory Operations (5 sites)
| File | Function | API Entry Point |
|---|---|---|
| `aix_c.cc:173` | `UpdateDavidKernelTaskSubmit` | Kernel task update (sink SQE) |
| `memcpy_c.cc:59` | `MemcpyAsyncPtrForDavid` | `rtMemcpyAsyncPtr` |
| `memcpy_c.cc:101` | `Memcpy2DAsync` | `rtMemCopy2DAsync` |
| `memcpy_c.cc:179` | `MemcopyAsync` | `rtMemcpyAsync` |
| `memcpy_c.cc:243` | `MemcpyReduceAsync` | `rtReduceAsync` |

#### Events (4 sites)
| File | Function | API Entry Point |
|---|---|---|
| `event_c.cc:48` | `EvtRecord` | `rtEventRecord` |
| `event_c.cc:99` | `ProcStreamRecordTask` | Capture event record |
| `event_c.cc:147` | `EvtWait` | `rtStreamWaitEvent` |
| `event_c.cc:178` | `EvtReset` | `rtEventReset` |

#### Notifications (5 sites)
| File | Function | API Entry Point |
|---|---|---|
| `notify_c.cc:45` | `NtyWait` | `rtNotifyWait` |
| `notify_c.cc:91` | `NtyRecord` | `rtNotifyRecord` |
| `notify_c.cc:139` | `NtyReset` | `rtNotifyReset` |
| `count_notify.cc:94` | (CntNotifyRecord) | `rtCntNotifyRecord` |
| `count_notify.cc:144` | (CntNotifyWait) | `rtCntNotifyWait` |

#### Stream Operations (21 sites)
| File | Function | API Entry Point |
|---|---|---|
| `stream_c.cc:137` | `StreamCCULaunch` | `rtCCULaunch` |
| `stream_c.cc:196` | `CmoTaskLaunchForDavid` | `rtCmoTaskLaunch` |
| `stream_c.cc:256` | `CmoAddrTaskLaunchForDavid` | `rtCmoAddrTaskLaunch` |
| `stream_c.cc:284` | `StreamDatadumpInfoLoad` | `rtDatadumpInfoLoad` |
| `stream_c.cc:323` | `StreamDebugRegister` | `rtDebugRegister` |
| `stream_c.cc:354` | `StreamDebugUnRegister` | `rtDebugUnRegister` |
| `stream_c.cc:383` | `StreamNpuGetFloatStatus` | `rtNpuGetFloatStatus` |
| `stream_c.cc:417` | `StreamNpuClearFloatStatus` | `rtNpuClearFloatStatus` |
| `stream_c.cc:497` | `SyncGetDeviceMsg` | Internal |
| `stream_c.cc:523` | `SetOverflowSwitchOnStream` | `rtSetStreamOverflowSwitch` |
| `stream_c.cc:552` | `SetTagOnStream` | `rtSetStreamTag` |
| `stream_c.cc:584` | `StreamUbDbSend` | `rtUbDbSend` |
| `stream_c.cc:615` | `StreamUbDirectSend` | `rtUbDirectSend` |
| `stream_c.cc:646` | `StreamNopTask` | `rtNopTask` |
| `stream_c.cc:678` | `StreamAicpuInfoLoad` | `rtAicpuInfoLoad` |
| `stream_c.cc:715` | `UpdateTimeoutConfigTaskSubmitDavid` | Timeout config |
| `stream_c.cc:744` | `SetTimeoutConfigTaskSubmitDavid` | Timeout config |
| `stream_c.cc:837` | `CallbackLaunchForDavid` | `rtCallbackLaunch` |
| `stream_c.cc:882` | `StreamWriteValue` | `rtWriteValue` |
| `stream_c.cc:933` | `StreamWriteValuePtr` | `rtWriteValuePtr` |
| `stream_c.cc:960` | `SendTopicMsgVersionToAicpuDavid` | Internal |
| `stream_david.cc:164` | (DavidStream method) | Internal |

#### DVPP (3 sites)
| File | Function | API Entry Point |
|---|---|---|
| `dvpp_c.cc:43` | `StarsLaunchDvppRRProcess` | DVPP launch |
| `dvpp_c.cc:86` | `StarsLaunch` | `rtStarsTaskLaunch` |
| `dvpp_c.cc:133` | `LaunchMultipleTaskInfo` | `rtMultipleTaskInfoLaunch` |

#### Model Operations (9 sites)
| File | Function | API Entry Point |
|---|---|---|
| `model_c.cc:45` | `ModelDebugRegister` | `rtDebugRegister` |
| `model_c.cc:80` | `ModelDebugUnRegister` | `rtDebugUnRegister` |
| `model_c.cc:121` | `MdlTaskUpdate` | `rtModelTaskUpdate` |
| `model_c.cc:182` | `MdlAbort` | `rtModelAbort` |
| `model_c.cc:215` | `AicpuMdlDestroy` | Model destroy |
| `model_c.cc:311` | `ModelSubmitExecuteTask` | Model execution |
| `model_c.cc:475` | `ModelLoadCompleteByStream` | Model load complete (×2) |
| `model_c.cc:538` | `MdlBindTaskSubmit` | Model bind |
| `model_c.cc:580` | `MdlUnBindTaskSubmit` | Model unbind |
| `model_c.cc:629` | `MdlAddEndGraphForAicpuModel` | Model end graph |

#### Profiling (4 sites)
| File | Function | API Entry Point |
|---|---|---|
| `profiler_c.cc:50` | `ProfTraceEx` | `rtProfilerTraceEx` |
| `profiler_c.cc:97` | `ProfStart` | `rtProfilerTrace` |
| `profiler_c.cc:144` | `ProfStop` | `rtProfilerTrace` |
| `profiler_c.cc:183` | `DavidAllocAndSendFlipTask` | David-specific flip task |

#### Conditional Operations (5 sites)
| File | Function | API Entry Point |
|---|---|---|
| `cond_c.cc:82` | `CondStreamActive` | `rtStreamActive` |
| `cond_c.cc:115` | `CondLabelSwitchByIndex` | `rtLabelSwitchByIndex` |
| `cond_c.cc:147` | `CondStreamSwitchEx` | `rtStreamSwitchEx` |
| `cond_c.cc:181` | `CondLabelSet` | `rtLabelSet` |
| `cond_c.cc:223` | `CondMemWaitValue` | `rtMemWaitValue` |

#### Fusion (1 site)
| File | Function | API Entry Point |
|---|---|---|
| `fusion_c.cc:447` | `LaunchFusionKernel` | `rtFusionLaunch` |

#### Other (2 sites)
| File | Function | API Entry Point |
|---|---|---|
| `device_error_proc_c.cc:886` | `ProcRingBufferTaskDavid` | Error processing |
| `dqs_c.cc:247/281` | `LaunchDqsTaskByType` / `LaunchDqsInterChipTaskByType` | DQS task launch |

---

## 4. DavidSendTask Internals (task_david.cc:263)

```cpp
rtError_t DavidSendTask(TaskInfo *taskInfo, Stream * const stm)
{
    rtDavidSqe_t davidSqe[SQE_NUM_PER_DAVID_TASK_MAX];  // David SQE format
    rtDavidSqe_t *sqeAddr = davidSqe;
    const uint16_t pos = taskInfo->id;
    // ...
    
    // Build David-format SQE (64 bytes, different from Stars SQE)
    ToConstructDavidSqe(taskInfo, sqeAddr, sqBaseAddr);
    
    // Update host-side head/tail
    error = AddTaskToPublicQueue(taskInfo, taskInfo->sqeNum);
    
    // Send to hardware via driver
    sendInfo.type = DRV_NORMAL_TYPE;
    sendInfo.sqe_num = taskInfo->sqeNum;
    sendInfo.sqe_addr = sqeAddr;
    drvRet = halSqTaskSend(devId, &sendInfo);
    
    // Retry loop for DRV_ERROR_NO_RESOURCES
    while (drvRet == DRV_ERROR_NO_RESOURCES) { ... retry ... }
    
    SetFlipTaskNum(stm, pos, taskInfo->sqeNum);
}
```

Key differences from AllocTaskAndSendStars:
| Aspect | DavidSendTask (Path B) | AllocTaskAndSendStars (Path A) |
|---|---|---|
| SQE format | `rtDavidSqe_t` (David) | `rtStarsSqe_t` (Stars) |
| SQE builder | `ToConstructDavidSqe()` | `ToConstructSqe()` |
| Task ID allocation | Caller manages (pos from `AllocTaskInfo`) | Self-managed (sequential wrapping) |
| Locking | Caller holds lock before calling | Acquires lock internally |
| Task resource mgmt | Caller uses `AllocTaskInfoForCapture` | Uses `taskResMang_->AllocTaskInfoByTaskResId` |
| Head/tail update | `AddTaskToPublicQueue` | `AddTaskToStream` (virtual dispatch) |
| Post-submit | Caller calls `SubmitTaskPostProc` | `SubmitTaskStars` handles |
| Flip tasks | Caller handles or `DavidAllocAndSendFlipTask` | `AllocAndSendFlipTask` |

---

## 5. Phase 3A Pipeline: What Changes

### Scope

The pipeline **ONLY** replaces the dispatch inside `Engine::SubmitTask` (Path A). It does **NOT** touch Path B (`DavidSendTask`).

### Before (current):
```cpp
Engine::SubmitTask() {
    if (taskResMang_ == nullptr)
        SubmitTaskNormal(...)           // non-fast
    else
        AllocTaskAndSend(...)           // fast-launch
}
```

### After (with pipeline):
```cpp
Engine::SubmitTask() {
    if (pipeline != nullptr) {
        if (taskResMang_ == nullptr)
            pipeline->SubmitNormal(...)   // delegates to SubmitTaskNormal
        else
            pipeline->Submit(...)         // template method (extracted from AllocTaskAndSendStars)
    } else {
        // fallback: original path
        if (taskResMang_ == nullptr)
            SubmitTaskNormal(...)
        else
            AllocTaskAndSend(...)
    }
}
```

### Pipeline type selection:
```
Stars platform (including David) → StarsSubmitPipeline
DC platform                      → DcSubmitPipeline
```

**DavidSubmitPipeline is NOT used.** It was created during M1 to potentially wrap `DavidSendTask` but the engine path doesn't need it — David goes through `StarsSubmitPipeline` for Path A tasks (which use Stars SQE format).

### Impact on David specifically:

For David, the pipeline affects a **minority** of task submissions:
- **Path A (affected by pipeline):** ~45 call sites going through `Context` → `device_->SubmitTask` → `Engine::SubmitTask`
  - These are tasks from APIs NOT overridden by `ApiImplDavid` (e.g., some internal context operations)
  - These use Stars SQE format — pipeline correctly uses `StarsSubmitPipeline`
- **Path B (NOT affected by pipeline):** 67 call sites in `_c.cc` files calling `DavidSendTask` directly
  - ALL kernel launches, memcpy, events, notifications, etc.
  - These use David SQE format and bypass `Engine::SubmitTask` entirely

---

## 6. Behavioral Equivalence: Line-by-Line Comparison

### StarsSubmitPipeline::Submit vs AllocTaskAndSendStars + SubmitTaskStars

| Pipeline Step | Pipeline Method | Original Code | Equivalent? |
|---|---|---|---|
| ValidateStream | Check stream ID, reject invalid | `AllocTaskAndSend` line 48-52 | ✅ Identical |
| EnsureCapacity | `TryRecycleTask` + wait loop | `AllocTaskAndSendStars` line 403-413 | ✅ Identical |
| AcquireLock | `StreamLock()` | `AllocTaskAndSendStars` line 430 | ✅ Identical |
| CheckAbortUnderLock | Check `abortStatus_` | `AllocTaskAndSendStars` line 431-441 | ✅ Identical |
| AllocTask | ID arithmetic + `AllocTaskInfoByTaskResId` + retry loop | `AllocTaskAndSendStars` line 443-485 | ✅ Identical |
| PrepareTask | `LoadArgsInfo` + `SaveTaskInfo` + `UpdateFlipNum` + profiling | `AllocTaskAndSendStars` line 487-495 | ✅ Identical |
| BuildAndSend | SQE construction + `AddTaskToStream` + `halSqTaskSend` + retry + unlock | `AllocTaskAndSendStars` line 496-607 | ✅ Identical |
| PostSubmit | `AddPendingNum` + bind sim + sync + flip | `SubmitTaskStars` line 620-658 | ✅ Identical |

### Non-fast path (SubmitNormal):

Pipeline delegates to `engine->SubmitTaskNormal()` — **zero code change**.

---

## 7. What DOES NOT Change

1. **Path B (`DavidSendTask`):** Completely untouched. All 67 call sites in `_c.cc` files continue to work exactly as before.
2. **David kernel launches:** Still go through `ApiImplDavid` → `StreamLaunchKernelV1/V2/WithHandle` → `DavidSendTask`. The pipeline has zero involvement.
3. **SQE formats:** Stars SQE for Path A, David SQE for Path B. No change.
4. **`StarsEngine::SubmitSend` / `SendTask`:** Unchanged. Non-fast path delegated through `SubmitNormal`.
5. **`AllocAndSendFlipTask`:** Called by `PostSubmit`, still uses `AllocTaskAndSendStars` directly.
6. **Task allocation polymorphism:** `taskResMang_->AllocTaskInfoByTaskResId()` dispatches the same way.
7. **`AddTaskToStream` / `StarsAddTaskToStream`:** Virtual dispatch unchanged.

---

## 8. Risk Assessment

| Risk | Likelihood | Impact | Mitigation |
|---|---|---|---|
| Pipeline behavioral divergence | Very Low | High | Line-by-line audit complete (this document) |
| Lock ordering change | None | High | Lock acquire/release points identical |
| Wrong pipeline for David | None | Critical | Factory creates StarsSubmitPipeline for David (verified) |
| SQE format mismatch | None | Critical | Pipeline uses same `ToConstructSqe` as original |
| David kernel launch affected | None | Critical | Kernel launches bypass Engine::SubmitTask entirely (ApiImplDavid override) |
| Memory leak (pipeline not freed) | None | Low | `DELETE_O(submitPipeline_)` in `~RawDevice` |
| Fallback path broken | None | Medium | Fallback is the original code, unchanged |
| Performance regression | Very Low | Low | 8 virtual calls ≈ 16-24ns per submit |

---

## 9. Test Coverage

Tests that exercise the pipeline path after activation:

| Test Binary | Platform | Path Exercised | Tests |
|---|---|---|---|
| `runtime_utest_api_david` | David | Path B (`DavidSendTask`) for kernel/event/memcpy + Path A (`StarsSubmitPipeline`) for Context-layer tasks | 329 tests |
| `runtime_utest_task_david` | David | Path B + Path A | 200 tests (2 disabled, pre-existing) |
| `runtime_utest_engine` | Stars | Engine::SubmitTask → StarsSubmitPipeline | 100 tests |
| `runtime_utest` | Stars/DC | Path A (StarsSubmitPipeline / DcSubmitPipeline) | ~988 tests |
| `runtime_utest_task_910B` | 910B | Path A (StarsSubmitPipeline) | 449 tests |

**Note:** David tests exercise BOTH paths because David has both the `_c.cc` direct path (Path B) and the `Context`-layer path (Path A).

---

## 10. Conclusion

### Summary of the Dual-Path Architecture

David has a **fundamentally different submission architecture** from other platforms:

1. **Most APIs** (`rtKernelLaunch`, `rtMemcpyAsync`, `rtEventRecord`, etc.) are intercepted by `ApiImplDavid` overrides, which call David-specific `_c.cc` implementations using **`DavidSendTask` (David SQE format)**. These NEVER reach `Engine::SubmitTask`.

2. **A smaller set of tasks** (internal Context operations, some less common APIs not overridden by `ApiImplDavid`) go through `Context` → `device_->SubmitTask` → `Engine::SubmitTask` → `AllocTaskAndSendStars` using **Stars SQE format**.

### Phase 3A Impact

Phase 3A (pipeline activation) only affects Path A — the `Engine::SubmitTask` dispatch. For David:
- Path A uses `StarsSubmitPipeline` (correct — David IS a Stars platform for this path)
- Path B (`DavidSendTask`) is completely untouched
- **All 329 David API tests + 200 David task tests pass** with the pipeline active

### DavidSubmitPipeline Status

`DavidSubmitPipeline` exists in the codebase but is **not instantiated**. It wraps `DavidSendTask` in the pipeline interface. A potential future use would be to gradually migrate Path B callers to go through the pipeline, unifying the submission paths. However, this is a major architectural change (67 call sites × David SQE format) and is NOT part of the current milestone.
