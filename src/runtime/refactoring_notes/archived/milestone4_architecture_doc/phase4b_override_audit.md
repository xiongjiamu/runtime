# Phase 4B: ApiImplDavid Override Audit

**Date:** 2026-02-08  
**Total Overrides:** 88 methods

---

## Category Summary

| Category | Count | Description |
|----------|-------|-------------|
| NOT_SUPPORTED | 4 | Returns RT_ERROR_FEATURE_NOT_SUPPORT (intentional David limitation) |
| GENUINE_DAVID | 22 | David-specific hardware/features (CCU, CMO, UB, etc.) |
| KERNEL_LAUNCH | 4 | Kernel launch path (bypass pipeline) |
| EVENT_NOTIFY | 14 | Event/Notify operations (use DavidSendTask via helpers) |
| MEMORY_OPS | 9 | Memory operations (use DavidSendTask via helpers) |
| STREAM_OPS | 12 | Stream operations (David-specific or DavidSendTask) |
| MODEL_OPS | 4 | Model operations |
| DEVICE_ERROR | 9 | Device/error handling |
| PROFILER_DEBUG | 6 | Profiler and debug |
| MISC | 4 | Miscellaneous |

**Total:** 88

---

## Detailed Categorization

### NOT_SUPPORTED (4) — Keep as-is
These explicitly return `RT_ERROR_FEATURE_NOT_SUPPORT` for David.

| Method | Notes |
|--------|-------|
| `StreamClear` | David doesn't support stream clear |
| `LabelGotoEx` | David doesn't support label goto extend |
| `LaunchHostFunc` | David doesn't support host func launch |
| `GetExceptionRegInfo` | David doesn't support exception reg info |

**Action:** Keep — intentional platform limitation.

---

### GENUINE_DAVID (22) — Keep
David-specific hardware features that don't exist on other platforms.

| Method | Feature |
|--------|---------|
| `CCULaunch` | CCU (Compute Control Unit) - David hardware |
| `CmoTaskLaunch` | CMO (Cache Maintenance Operation) |
| `CmoAddrTaskLaunch` | CMO with address info |
| `UbDbSend` | UB (Unified Buffer) doorbell send |
| `UbDirectSend` | UB direct send |
| `UbDevQueryInfo` | UB device query |
| `StarsTaskLaunch` | Stars task (David SQE format) |
| `LaunchDvppTask` | DVPP (Digital Vision Pre-Processing) |
| `MultipleTaskInfoLaunch` | Multiple task batch launch |
| `GetDevResAddress` | Device resource address |
| `ReleaseDevResAddress` | Release device resource |
| `NpuGetFloatStatus` | NPU overflow detection |
| `NpuClearFloatStatus` | Clear NPU overflow status |
| `NpuGetFloatDebugStatus` | NPU debug overflow status |
| `NpuClearFloatDebugStatus` | Clear debug overflow status |
| `GetDeviceSatStatus` | Device saturation status |
| `SetStreamOverflowSwitch` | Stream overflow switch |
| `SetStreamTag` | Stream tag (GE op tag) |
| `ProcessReport` | David callback processing (different from DC) |
| `SubscribeReport` | Subscribe to David callbacks |
| `GetDeviceSimtInfo` | SIMT info (David-specific values) |
| `DvppWaitGroupReport` | DVPP group wait |

**Action:** Keep — genuine hardware differences.

---

### KERNEL_LAUNCH (4) — Unification target
These bypass the unified pipeline. Deletion requires fixing CreateSubmitPipeline first.

| Method | Calls |
|--------|-------|
| `LaunchKernelV3` | → `StreamLaunchKernelV2` → `DavidSendTask` |
| `LaunchKernelByHandle` | → `StreamLaunchKernelV2` → `DavidSendTask` |
| `LaunchKernelByArgsWithType` | → `StreamLaunchKernelV2` → `DavidSendTask` |
| `CpuKernelLaunchExAll` | → `StreamLaunchCpuKernelExWithArgs` → David path |

**Action:** DELETE when unification proceeds (blocked by Q1).

---

### EVENT_NOTIFY (14) — Evaluate for unification
Use David-specific helpers that call DavidSendTask.

| Method | Helper Used |
|--------|-------------|
| `EventCreate` | Creates `DavidEvent` |
| `EventCreateEx` | Creates `DavidEvent` |
| `EventDestroy` | David event cleanup |
| `EventRecord` | → `EvtRecord` → `DavidSendTask` |
| `EventReset` | → `EvtReset` → `DavidSendTask` |
| `StreamWaitEvent` | → `EvtWait` → `DavidSendTask` |
| `CaptureRecordEvent` | Capture mode event record |
| `CaptureResetEvent` | Capture mode event reset |
| `CaptureWaitEvent` | Capture mode event wait |
| `GetCaptureEvent` | Get capture event |
| `NotifyWait` | → `NtyWait` → `DavidSendTask` |
| `NotifyRecord` | → `NtyRecord` → `DavidSendTask` |
| `NotifyReset` | → `NtyReset` → `DavidSendTask` |
| `CntNotify*` (5) | Count notify operations |

**Action:** Could unify via polymorphic Event/Notify classes (future work).

---

### MEMORY_OPS (9) — Evaluate for unification
Memory operations with David-specific implementations.

| Method | Notes |
|--------|-------|
| `MemcpyAsync` | David memcpy path |
| `MemcpyAsyncPtr` | David memcpy with pointer mode |
| `MemCopy2DAsync` | 2D memcpy |
| `SetMemcpyDesc` | Set memcpy descriptor |
| `MemsetAsync` | David memset |
| `ReduceAsync` | David reduce operation |
| `MemWriteValue` | Memory write value |
| `MemWaitValue` | Memory wait on value |

**Action:** Could unify if memory paths consolidated (lower priority).

---

### STREAM_OPS (12) — Mixed
Stream operations with various David-specific behaviors.

| Method | Type |
|--------|------|
| `StreamAbort` | David stream abort |
| `StreamStop` | David stream stop |
| `StreamRecover` | David stream recover |
| `StreamTaskAbort` | David task abort |
| `StreamTaskClean` | David task clean |
| `StreamActive` | Stream active (model binding check) |
| `StreamSwitchEx` | Stream switch (model check) |
| `StreamSwitchN` | Stream switch N (model check) |
| `NopTask` | NOP task → `StreamNopTask` → `DavidSendTask` |
| `AicpuInfoLoad` | AICPU info → `StreamAicpuInfoLoad` → `DavidSendTask` |
| `CallbackLaunch` | Callback launch (block/non-block) |
| `WriteValue` / `WriteValuePtr` | Write value task |

**Action:** Keep most — David-specific stream behavior.

---

### MODEL_OPS (4) — Keep
Model operations with David-specific handling.

| Method | Notes |
|--------|-------|
| `ModelExit` | Model exit validation |
| `ModelAbort` | Model abort |
| `ModelEndGraph` | Model end graph task |
| `ModelTaskUpdate` | Model task update |

**Action:** Keep — model binding is David-specific.

---

### DEVICE_ERROR (9) — Keep
Device and error handling.

| Method | Notes |
|--------|-------|
| `DeviceSetLimit` | SIMT stack size limits |
| `DeviceResourceClean` | Device cleanup |
| `DeviceTaskAbort` | Device task abort |
| `GetErrorVerbose` | Error info retrieval |
| `RepairError` | Error repair (L2, AICORE, memory) |
| `GetMemUceInfo` | Memory UCE info |
| `GetDevRunningStreamSnapshotMsg` | Stream snapshot for debugging |
| `GetStackBuffer` | Stack buffer info |
| `DebugReadAICore` | AICore debug read |

**Action:** Keep — David-specific error handling.

---

### PROFILER_DEBUG (6) — Keep
Profiler and debug operations.

| Method | Notes |
|--------|-------|
| `ProfilerTrace` | Returns success (no-op on David) |
| `ProfilerTraceEx` | Profiler trace extended |
| `LabelSet` | Label set for model |
| `LabelSwitchByIndex` | Label switch by index |

**Action:** Keep — profiler integration specific.

---

### MISC (4) — Mixed

| Method | Notes |
|--------|-------|
| `SetXpuDevice` | XPU device (different hardware) |
| `GetXpuDevCount` | XPU device count |
| `ResetXpuDevice` | XPU reset |

**Action:** Keep — XPU is different hardware type.

---

## Summary: What Could Be Unified

| Category | Count | Unification Path |
|----------|-------|------------------|
| KERNEL_LAUNCH | 4 | Fix CreateSubmitPipeline → delete overrides |
| EVENT_NOTIFY | 14 | Polymorphic Event/Notify (future) |
| MEMORY_OPS | 9 | Memory path consolidation (future) |
| **Subtotal** | **27** | Could potentially unify |

| Category | Count | Status |
|----------|-------|--------|
| GENUINE/NOT_SUPPORTED | 26 | Keep forever |
| STREAM/MODEL/DEVICE | 25 | Keep (David-specific behavior) |
| PROFILER/MISC | 10 | Keep |
| **Subtotal** | **61** | Keep |

---

## Blocking Questions

- **Q1:** SQE format compatibility — blocks KERNEL_LAUNCH unification
- **Future:** Could Event/Notify be polymorphic? Would need design work.

---

## Conclusion

Of 88 overrides:
- **61 (69%)** are genuine David differences — KEEP
- **27 (31%)** could potentially unify — but blocked or lower priority

**Immediate opportunity:** 4 kernel launch overrides (if Q1 resolved)
**Future opportunity:** 23 event/notify/memory overrides (needs design)

---

*Phase 4B complete. Next: Phase 4C (opportunistic cleanup)*
