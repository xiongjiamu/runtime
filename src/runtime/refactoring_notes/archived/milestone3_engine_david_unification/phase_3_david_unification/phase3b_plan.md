# M3 Phase 3B: Delete ApiImplDavid Routing Overrides

**Status:** 🔧 IN PROGRESS  
**Started:** 2026-02-05  
**Predecessor:** Phase 3A (direct SQE construction) — complete

---

## Objective

Delete ~72 routing methods from `ApiImplDavid` that simply delegate to `DavidStream` methods. After Phase 3A, these are redundant — the pipeline handles David SQE construction directly.

---

## Pre-Deletion Verification

Before deleting, verify each method:
1. Is it a pure routing wrapper? (calls DavidStream method, returns result)
2. Does it have identical validation to base `ApiImpl`?
3. Will calls route correctly through base class after deletion?

---

## Methods to Delete

Based on Phase 1B analysis, these ~72 methods are routing-only:

### Memory Operations (~15 methods)
- `rtMemcpy`, `rtMemcpyAsync`, `rtMemcpy2d`, `rtMemcpy2dAsync`
- `rtMemset`, `rtMemsetAsync`
- `rtAicpuMemcpy`, `rtAicpuMemset`
- `rtMbufSend`, `rtMbufSendAsync`
- etc.

### Kernel Launch (~10 methods)
- `rtKernelLaunch`, `rtKernelLaunchWithFlag`
- `rtKernelLaunchWithHandle`, `rtKernelLaunchWithHandleV2`
- `rtCpuKernelLaunch`, `rtCpuKernelLaunchV2`
- `rtAicpuKernelLaunch`, `rtAicpuKernelLaunchV2`
- etc.

### Stream Operations (~8 methods)
- `rtStreamSynchronize`, `rtStreamSynchronizeWithTimeout`
- `rtStreamWaitEvent`
- `rtFlowSyncPush`, `rtFlowSyncPop`
- etc.

### Event Operations (~5 methods)
- `rtEventRecord`, `rtEventReset`
- `rtEventWait`, `rtEventWaitWithTimeout`
- etc.

### Notify Operations (~8 methods)
- `rtNotifyWait`, `rtNotifyRecord`
- `rtDynamicNotifyWait`, `rtDynamicNotifyRecord`
- etc.

### Label/FFTS Operations (~10 methods)
- `rtLabelSet`, `rtLabelGoto`
- `rtLabelSwitch`, `rtLabelListGoto`
- `rtFftsTaskLaunch`, `rtFftsTaskLaunchV2`
- etc.

### Debug/Profiling (~5 methods)
- `rtDebugRegister`, `rtDebugUnRegister`
- `rtProfilerStart`, `rtProfilerStop`
- etc.

### Other (~11 methods)
- `rtModelExecuteV2`
- `rtAllGather`, `rtReduceScatter`, `rtAllReduce`
- `rtGetTaskIdAndStreamKey`
- etc.

---

## Implementation Approach

### Option A: Delete in Batches (Safer)
1. Delete memory operations → build → test
2. Delete kernel launch → build → test
3. Continue per category...

### Option B: Delete All at Once (Faster)
1. Delete all ~72 methods at once
2. Build and fix any issues
3. Run full test suite

**Recommendation:** Option B — the methods are well-understood, and full test coverage will catch issues.

---

## Files Modified

| File | Change |
|------|--------|
| `api_impl_david.cc` | Delete ~72 method implementations |
| `api_impl_david.hpp` | Delete ~72 method declarations |

---

## Risk Mitigation

1. **Validation differences:** Some methods may have David-specific validation. Check each before deleting.
2. **Missing base implementations:** Ensure base `ApiImpl` has implementations for all deleted methods.
3. **Test coverage:** Run all David tests after deletion.

---

## Implementation Steps

1. [ ] Identify exact methods to delete (grep for routing pattern)
2. [ ] Verify base class has all implementations  
3. [ ] Check for David-specific validation that must be preserved
4. [ ] Delete methods from .cc and .hpp
5. [ ] Build and fix any issues
6. [ ] Run all David tests
7. [ ] Send for code review
8. [ ] Commit

---

## Status: IN PROGRESS (New Approach)

**Date:** 2026-02-05  
**Discovery:** ApiImplDavid methods have David-specific validation. Rather than move to base class, **move validation INTO DavidSubmitPipeline**.

### New Approach

**Key Insight (Luke):** Since `DavidSubmitPipeline` is David-specific, it's the right place for David-specific validation. This way:
1. `ApiImpl` stays generic (no platform knowledge)
2. `DavidSubmitPipeline` rejects unsupported features
3. Validation happens at the right abstraction level

### Validation Already Moved

| Check | Location | Detection |
|-------|----------|-----------|
| `isLaunchVec` | `EnsureCapacity` | `submitTask->type == TS_TASK_TYPE_KERNEL_AIVEC` |

### Validation To Move

| ApiImplDavid Check | Pipeline Location | Detection |
|--------------------|-------------------|-----------|
| `stm->GetBindFlag()` | `EnsureCapacity` | `stm->GetBindFlag()` |
| `stm->IsCapturing()` | `EnsureCapacity` | `stm->IsCapturing()` (for specific APIs) |
| Overflow mode | `EnsureCapacity` or `BuildAndSend` | `submitTask->...` |

### Implementation Pattern

```cpp
rtError_t DavidSubmitPipeline::EnsureCapacity(TaskInfo *submitTask, Stream *stm, Engine *engine)
{
    // David-specific validation (moved from ApiImplDavid)
    if (submitTask->type == TS_TASK_TYPE_KERNEL_AIVEC) {
        return RT_ERROR_FEATURE_NOT_SUPPORT;  // Vector core not on David
    }
    // ... existing code ...
}
```

### Progress

- [x] Added `TS_TASK_TYPE_KERNEL_AIVEC` rejection (isLaunchVec check)
- [ ] Identify all routing overrides with David-specific checks
- [ ] Move each check to pipeline
- [ ] Delete ApiImplDavid routing overrides
- [ ] Run full test suite
