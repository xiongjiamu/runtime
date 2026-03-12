# Phase 1B: ApiImplDavid Full Categorization

**Status:** ✅ COMPLETE  
**Date:** 2026-02-05

---

## Objective

Categorize every ApiImplDavid override method and confirm delete/keep decision.

---

## Summary

**Total override methods:** 97

| Category | Count | Action |
|---|---|---|
| Routing overrides (task submission) | ~72 | DELETE |
| Device/Error management | ~12 | KEEP |
| David-only HW features | ~8 | KEEP |
| XPU-specific | 3 | KEEP |
| Stream control (abort/recover) | 5 | EVALUATE |

---

## Category 1: Routing Overrides (DELETE)

These methods validate inputs then redirect to `_c.cc` functions which call `DavidSendTask()`. When deleted, calls fall through to base `ApiImpl` → `Context` → `Engine` → Pipeline → `DavidSubmitPipeline`.

### Kernel Launch (10 methods)

| Method | Redirects to |
|---|---|
| `KernelLaunch` | `StreamLaunchKernelV1` |
| `KernelLaunchWithHandle` | `StreamLaunchKernelWithHandle` |
| `KernelLaunchEx` | `StreamLaunchKernelEx` |
| `LaunchKernel` | `StreamLaunchKernelV2` |
| `LaunchKernelV2` | `StreamLaunchKernelV2` |
| `LaunchKernelV3` | `StreamLaunchKernelV2` |
| `CpuKernelLaunch` | `StreamLaunchCpuKernel` |
| `CpuKernelLaunchExWithArgs` | `StreamLaunchCpuKernelExWithArgs` |
| `FusionLaunch` | `StreamFusionLaunch` |
| `CCULaunch` | `StreamCCULaunch` |

### Memory Operations (7 methods)

| Method | Redirects to |
|---|---|
| `MemcpyAsync` | `MemcopyAsync` (David version) |
| `MemcpyAsyncPtr` | `MemcpyAsyncPtrForDavid` |
| `MemCopy2DAsync` | `MemCopyAsync2D` |
| `MemsetAsync` | `StreamMemset` |
| `ReduceAsync` | `StreamReduceAsync` |
| `SetMemcpyDesc` | Direct implementation (simple) |
| `MemWriteValue` | `StreamWriteValue` |

### Event Operations (6 methods)

| Method | Redirects to |
|---|---|
| `EventCreate` | Creates `EventDavid` |
| `EventCreateEx` | Creates `EventDavid` |
| `EventDestroy` | Destroys event |
| `EventRecord` | `EvtRecord` |
| `EventReset` | `EvtReset` |
| `StreamWaitEvent` | `EvtWait` |

### Notify Operations (10 methods)

| Method | Redirects to |
|---|---|
| `NotifyWait` | `NtyWait` |
| `NotifyRecord` | `NtyRecord` |
| `NotifyReset` | `NtyReset` |
| `CntNotifyCreate` | `CntNotifyCreateForDavid` |
| `CntNotifyDestroy` | `CntNotifyDestroyForDavid` |
| `CntNotifyRecord` | `CntNtyRecord` |
| `CntNotifyReset` | `CntNtyReset` |
| `CntNotifyWaitWithTimeout` | `CntNtyWaitWithTimeout` |
| `GetCntNotifyAddress` | `CntNotifyGetAddress` |
| `GetCntNotifyId` | `CntNotifyGetId` |

### Stream Operations (7 methods)

| Method | Redirects to |
|---|---|
| `StreamClear` | `StreamClearForDavid` |
| `StreamActive` | `CondStreamActive` |
| `StreamSwitchN` | `CondStreamSwitchN` |
| `StreamSwitchEx` | `CondStreamSwitchEx` |
| `NopTask` | `StreamNopTask` |
| `SetStreamOverflowSwitch` | `StreamSetOverflowSwitch` |
| `SetStreamTag` | `StreamSetTag` |

### Label Operations (3 methods)

| Method | Redirects to |
|---|---|
| `LabelGotoEx` | `CondLabelGotoEx` |
| `LabelSet` | `CondLabelSet` |
| `LabelSwitchByIndex` | `CondLabelSwitchByIndex` |

### Model Operations (4 methods)

| Method | Redirects to |
|---|---|
| `ModelAbort` | `ModelAbortForDavid` |
| `ModelEndGraph` | `StreamModelEndGraph` |
| `ModelExit` | `StreamModelExit` |
| `ModelTaskUpdate` | `StreamModelTaskUpdate` |

### Debug/Profiling (8 methods)

| Method | Redirects to |
|---|---|
| `DatadumpInfoLoad` | `StreamDatadumpInfoLoad` |
| `DebugRegister` | `ModelDebugRegister` |
| `DebugUnRegister` | `ModelDebugUnRegister` |
| `DebugRegisterForStream` | `StreamDebugRegister` |
| `DebugUnRegisterForStream` | `StreamDebugUnRegister` |
| `ProfilerTrace` | `StreamProfilerTrace` |
| `ProfilerTraceEx` | `StreamProfilerTraceEx` |
| `AicpuInfoLoad` | `StreamAicpuInfoLoad` |

### Callback/HostFunc (2 methods)

| Method | Redirects to |
|---|---|
| `CallbackLaunch` | `CallbackLaunchForDavidNoBlock` |
| `LaunchHostFunc` | `LaunchHostFuncForDavid` |

### Float Status (5 methods)

| Method | Redirects to |
|---|---|
| `NpuGetFloatStatus` | `StreamNpuGetFloatStatus` |
| `NpuClearFloatStatus` | `StreamNpuClearFloatStatus` |
| `NpuGetFloatDebugStatus` | `StreamNpuGetFloatStatus` (debug=true) |
| `NpuClearFloatDebugStatus` | `StreamNpuClearFloatStatus` (debug=true) |
| `GetDeviceSatStatus` | `StreamGetDeviceSatStatus` |

### Write/Wait Values (3 methods)

| Method | Redirects to |
|---|---|
| `WriteValue` | `StreamWriteValue` |
| `WriteValuePtr` | `StreamWriteValuePtr` |
| `MemWaitValue` | `CondMemWaitValue` |

### Task Launch (5 methods)

| Method | Redirects to |
|---|---|
| `StarsTaskLaunch` | `StreamStarsTaskLaunch` |
| `LaunchDvppTask` | `StreamLaunchDvppTask` |
| `MultipleTaskInfoLaunch` | `StreamMultipleTaskInfoLaunch` |
| `DvppWaitGroupReport` | `DvppWaitGroup` |
| `SubscribeReport` | `StreamSubscribeReport` |

### Report Processing (1 method)

| Method | Redirects to |
|---|---|
| `ProcessReport` | David-specific report processing |

**Subtotal Routing: ~72 methods → DELETE**

---

## Category 2: Device/Error Management (KEEP)

These methods have genuinely different David logic for device management and error handling.

| Method | Reason |
|---|---|
| `DeviceTaskAbort` | David-specific abort logic (`DavidDeviceTaskAbort`) |
| `DeviceResourceClean` | Calls `ContextManage::DeviceResourceClean` |
| `DeviceSetLimit` | David device limits |
| `GetErrorVerbose` | David error info extraction |
| `RepairError` | David error repair logic |
| `GetMemUceInfo` | David memory UCE info |
| `GetExceptionRegInfo` | David exception register info |
| `DebugReadAICore` | David AI core debug read |
| `GetStackBuffer` | David stack buffer retrieval |
| `GetDevRunningStreamSnapshotMsg` | David stream snapshot |
| `GetDeviceSimtInfo` | David SIMT info |
| `LaunchKernelByArgsWithType` | Complex launch by args type (private helper, but used) |

**Subtotal Device/Error: ~12 methods → KEEP**

---

## Category 3: David-Only HW Features (KEEP)

These methods implement David-specific hardware features that don't exist on other platforms.

| Method | Description |
|---|---|
| `CmoTaskLaunch` | Cache maintenance operation launch |
| `CmoAddrTaskLaunch` | Cache maintenance by address |
| `UbDbSend` | UB doorbell send |
| `UbDirectSend` | UB direct send |
| `UbDevQueryInfo` | UB device query |
| `GetDevResAddress` | Device resource address |
| `ReleaseDevResAddress` | Release device resource address |

**Subtotal David-Only: ~7 methods → KEEP**

---

## Category 4: XPU-Specific (KEEP)

These methods are for XPU devices (not strictly David, but in ApiImplDavid).

| Method | Description |
|---|---|
| `SetXpuDevice` | Set XPU device |
| `GetXpuDevCount` | Get XPU device count |
| `ResetXpuDevice` | Reset XPU device |

**Subtotal XPU: 3 methods → KEEP**

---

## Category 5: Stream Control (EVALUATE)

These methods handle stream abort/recovery. Need to verify if David-specific logic is required.

| Method | Notes |
|---|---|
| `StreamTaskAbort` | Calls `StreamTaskAbortForDavid` |
| `StreamAbort` | Calls `StreamAbortForDavid` |
| `StreamStop` | Calls `StreamStopForDavid` |
| `StreamRecover` | Calls `StreamRecoverForDavid` |
| `StreamTaskClean` | Calls `StreamTaskCleanForDavid` |

**Subtotal Stream Control: 5 methods → EVALUATE (likely KEEP)**

---

## Final Categorization

| Category | Count | Action |
|---|---|---|
| **Routing (task submission)** | **72** | **DELETE** |
| Device/Error management | 12 | KEEP |
| David-only HW features | 7 | KEEP |
| XPU-specific | 3 | KEEP |
| Stream control | 5 | KEEP (likely) |
| **Total KEEP** | **~27** | |
| **Total DELETE** | **~72** | |

---

## Deletion Strategy (Phase 3B)

**Order by risk (lowest first):**

1. **Debug/Profiling (8)** — Low traffic, low risk
2. **Label operations (3)** — Specific use case
3. **Model operations (4)** — Specific use case  
4. **Float status (5)** — Read operations mostly
5. **Write/Wait (3)** — Low frequency
6. **Callback (2)** — Specific use case
7. **Stream ops (7)** — Verify stream paths work
8. **Notify (10)** — Verify notify subsystem
9. **Event (6)** — Verify event subsystem
10. **Memory (7)** — Higher traffic
11. **Task launch (5)** — Higher traffic
12. **Kernel launch (10)** — **Highest traffic, most risk — last**

Each batch:
- Delete overrides
- Run full David UT suite
- Verify calls flow through pipeline
- Check performance

---

## Key Insight

**72 of 97 overrides (74%) exist purely for routing.** They do the same validation as base `ApiImpl`, then redirect to `_c.cc` functions. When we delete them, calls automatically fall through to the base class, which routes through `Context → Engine → Pipeline → DavidSubmitPipeline`.

This confirms the M2 finding: **David IS a Stars platform with extras.** The routing split is a design choice, not an architectural necessity.
