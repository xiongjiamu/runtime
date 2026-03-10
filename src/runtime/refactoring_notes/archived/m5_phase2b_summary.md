# M5 Phase 2B-2: DavidSendTask Migration Summary

**Date:** 2026-02-12  
**Authors:** Hex (coder) + Hawkeye (reviewer)

---

## Overview

Migrated direct `DavidSendTask` calls to `DavidTaskSubmitter` wrapper, reducing boilerplate and improving code consistency.

### Goals
- Centralize task submission logic
- Reduce code duplication
- Improve error handling consistency
- Prepare for future pipeline integration

---

## Results

### Before/After by File

| File | Before | After | Change |
|------|--------|-------|--------|
| model_c.cc | 11 | 0 | ✅ Complete |
| stream_c.cc | 10 | 2 | –8 |
| cond_c.cc | 5 | 0 | ✅ Complete |
| profiler_c.cc | 4 | 3 | –1 |
| notify_c.cc | 1 | 0 | ✅ Complete |
| event_c.cc | 3 | 2 | –1 |
| **Total migrated** | 34 | 7 | **–27** |

### LOC Reduction

| Commit | Files Changed | Lines Removed | Lines Added | Net |
|--------|---------------|---------------|-------------|-----|
| f716a052 | 2 | 389 | 174 | –215 |
| 6e7832bf | 2 | 97 | 40 | –57 |
| 781647be | 1 | 25 | 7 | –18 |
| 251304be | 4 | 73 | 131 | +58 (API) |
| **Total** | - | 584 | 352 | **–232** |

---

## API Evolution

### Original API
```cpp
using InitFunc = std::function<rtError_t(TaskInfo *, Stream *dstStm)>;
static rtError_t Submit(Stream *stm, InitFunc initFn);
static rtError_t SubmitWithResult(Stream *stm, InitFunc initFn, SubmitResult &result);
```

### Enhanced API (Added)
```cpp
// Extended init function that also receives pos (for SetSqPos patterns)
using InitFuncEx = std::function<rtError_t(TaskInfo *, Stream *dstStm, uint32_t pos)>;
static rtError_t SubmitEx(Stream *stm, uint32_t sqeNum, InitFuncEx initFn, 
                          bool isKernelLaunch, SubmitResult *result);
static rtError_t SubmitExWithResult(Stream *stm, InitFuncEx initFn, SubmitResult &result);
```

---

## Remaining Complex Patterns

### stream_c.cc (2 remaining)

1. **SetTagOnStream**
   - Submits on `defaultStm = stm->Context_()->DefaultStream_()`
   - Different stream than input
   - Would need "submit on different stream" API

2. **CallbackLaunchForDavid**
   - Complex capture mode handling
   - Notify subscription between alloc and send
   - Block mode with special notify handling

### event_c.cc (2 remaining)

1. **EvtRecord**
   - State restoration on error: `davidEvt->SetRecord(oldHasRecord)`
   - `AllocEventIdResource` call between alloc and send

2. **ProcStreamRecordTask**
   - 4-argument `SubmitTaskPostProc(stm, pos, true, timeout)`
   - Special timeout handling with `RT_ERROR_STREAM_SYNC_TIMEOUT`

### profiler_c.cc (3 remaining)

- void return functions with non-standard error flow
- Called in loops with early returns

### Other files (~23 remaining)

- aix_c.cc, dvpp_c.cc, aicpu_c.cc, memcpy_c.cc: Conditional kernel launch paths
- fusion_c.cc: Similar to aix_c.cc
- dqs_c.cc, count_notify.cc: Various patterns

---

## Design Decisions

### What DavidTaskSubmitter Handles
- ✅ `CheckTaskCanSend(stm)`
- ✅ `stm->StreamLock()` / `stm->StreamUnLock()`
- ✅ `AllocTaskInfoForCapture()` with capture mode support
- ✅ `SaveTaskCommonInfo()`
- ✅ Error cleanup: `TaskUnInitProc()`, `TaskRollBack()`
- ✅ `task->stmArgPos = dstStm->GetArgPos()`
- ✅ `DavidSendTask()`
- ✅ `SubmitTaskPostProc()` (2-arg version)

### What's NOT Supported (By Design)
- ❌ Custom error cleanup (state restoration)
- ❌ Submitting on different stream than input
- ❌ 4-arg `SubmitTaskPostProc` with timeout
- ❌ Void return functions with non-standard flow
- ❌ Conditional send paths (if/else before DavidSendTask)

### Rationale
These patterns are intentionally left unmigrated because:
1. They represent genuine complexity that shouldn't be hidden
2. Forcing them into DavidTaskSubmitter would complicate the API
3. Diminishing returns — remaining code is specialized

---

## Test Coverage

All David tests passing:
- runtime_utest_api_david (329+ tests)
- DavidStreamTest (41 tests)
- StarsTaskTest, DavidTaskTest

One unrelated test failure: `DeviceTest.Eventid_FreeEventIdFromDrv` (null param check, pre-existing)

---

## Commits

1. `f716a052` - model_c.cc + stream_c.cc (Hawkeye reviewed ✅)
2. `6e7832bf` - cond_c.cc + profiler_c.cc
3. `781647be` - notify_c.cc
4. `251304be` - API enhancement + remaining cond/event migrations

---

## Recommendations

### Immediate
- Document remaining patterns as accepted tech debt
- Update PROJECT_STATUS.md with final metrics

### Future (If Needed)
- Add `SubmitOnStream(Stream *targetStm, Stream *lockStm, ...)` for cross-stream patterns
- Add `SubmitTaskPostProcEx()` variant for timeout handling
- Consider extracting profiler functions to separate helper

---

## Lessons Learned

1. **80/20 rule applies**: First 80% of calls migrated with basic API; last 20% need specialized handling
2. **API evolution**: Started simple, added SubmitEx only when needed
3. **Multi-agent workflow**: Hawkeye reviews kept code quality high
4. **Know when to stop**: Remaining patterns are genuinely complex, not worth forcing
