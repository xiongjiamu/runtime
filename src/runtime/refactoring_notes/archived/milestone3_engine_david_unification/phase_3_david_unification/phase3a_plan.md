# M3 Phase 3A: DavidSubmitPipeline Direct SQE Construction

**Status:** 🔧 IN PROGRESS  
**Started:** 2026-02-05  
**Author:** claude_coder (OpenClaw)

---

## Objective

Update `DavidSubmitPipeline::BuildAndSend()` to construct David SQE directly instead of delegating to `DavidSendTask()`.

---

## Current Implementation

**File:** `task_submit/david_submit_pipeline.cc:121-133`

```cpp
rtError_t DavidSubmitPipeline::BuildAndSend(TaskInfo *submitTask, Stream *stm, Engine *engine,
                                             TaskInfo *taskInfo)
{
    UNUSED(submitTask);
    stm->StreamUnLock();  // ← Unlock BEFORE DavidSendTask

    rtError_t error = DavidSendTask(taskInfo, stm);  // ← DELEGATES
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "DavidSendTask failed...");
        TaskRollBack(stm, taskInfo->id);
    }
    return error;
}
```

**Problem:** Delegates to `DavidSendTask()`, which is the old Path B. We want Path A behavior.

---

## Target Implementation

Replace delegation with direct SQE construction (extracted from `DavidSendTask`):

```cpp
rtError_t DavidSubmitPipeline::BuildAndSend(TaskInfo *submitTask, Stream *stm, Engine *engine,
                                             TaskInfo *taskInfo)
{
    UNUSED(submitTask);
    
    // 1. Get device/stream info
    const Device *dev = stm->Device_();
    const uint32_t devId = dev->Id_();
    const uint32_t tsId = dev->DevGetTsId();
    const uint32_t sqId = stm->GetSqId();
    const uint16_t pos = taskInfo->id;
    
    // 2. Profiler tracking
    Profiler *profilerPtr = Runtime::Instance()->Profiler_();
    if ((profilerPtr != nullptr) && (!dev->IsDeviceRelease())) {
        profilerPtr->ReportTaskTrack(taskInfo, devId);
    }
    
    // 3. Calculate SQE address
    rtDavidSqe_t davidSqe[SQE_NUM_PER_DAVID_TASK_MAX];
    rtDavidSqe_t *sqeAddr = davidSqe;
    const uint64_t sqBaseAddr = stm->GetSqBaseAddr();
    if (sqBaseAddr != 0ULL) {
        sqeAddr = RtValueToPtr<rtDavidSqe_t *>(sqBaseAddr + (pos << SHIFT_SIX_SIZE));
    }
    
    // 4. Build David SQE
    ToConstructDavidSqe(taskInfo, sqeAddr, sqBaseAddr);
    
    // 5. Unlock stream (matches current behavior)
    stm->StreamUnLock();
    
    // 6. Update host-side queue
    rtError_t error = AddTaskToPublicQueue(taskInfo, taskInfo->sqeNum);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Add task failed stream_id=%d, task_id=%u.", stm->Id_(), taskInfo->id);
        TaskRollBack(stm, taskInfo->id);
        return error;
    }
    
    // 7. Send to hardware
    struct halTaskSendInfo sendInfo = {};
    sendInfo.type = DRV_NORMAL_TYPE;
    sendInfo.sqe_num = taskInfo->sqeNum;
    sendInfo.tsId = tsId;
    sendInfo.sqId = sqId;
    sendInfo.sqe_addr = RtPtrToPtr<uint8_t *, rtDavidSqe_t *>(sqeAddr);
    
    drvError_t drvRet = halSqTaskSend(devId, &sendInfo);
    
    // 8. Retry loop for resource exhaustion
    uint32_t tryCount = 0U;
    uint64_t beginCnt = 0ULL, endCnt = 0ULL;
    uint16_t checkCount = 0U;
    while (unlikely(drvRet == DRV_ERROR_NO_RESOURCES)) {
        tryCount++;
        if (stm->PrintStmDfxAndCheckDevice(beginCnt, endCnt, checkCount, tryCount) != RT_ERROR_NONE) {
            return RT_ERROR_DRV_ERR;
        }
        drvRet = halSqTaskSend(devId, &sendInfo);
    }
    
    // 9. On success, update flip count
    if (drvRet == DRV_ERROR_NONE) {
        SetFlipTaskNum(stm, pos, taskInfo->sqeNum);
    }
    
    return drvRet != DRV_ERROR_NONE ? RT_ERROR_DRV_ERR : RT_ERROR_NONE;
}
```

---

## Key Differences from Current

| Aspect | Current (via DavidSendTask) | Target (direct) |
|--------|----------------------------|-----------------|
| Lock | Unlock before call | Unlock after SQE build, before send |
| Error handling | DavidSendTask handles | Pipeline handles directly |
| Code location | task_david.cc | david_submit_pipeline.cc |

---

## Required Includes

Add to `david_submit_pipeline.cc`:
```cpp
#include "profiler.hpp"        // Profiler tracking
#include "runtime.hpp"         // Runtime::Instance()
#include "driver_interface.hpp" // halSqTaskSend, halTaskSendInfo
```

---

## Functions to Call

| Function | Location | Purpose |
|----------|----------|---------|
| `ToConstructDavidSqe()` | task_david.cc | Build David SQE format |
| `AddTaskToPublicQueue()` | task_david.cc | Update host-side head/tail |
| `SetFlipTaskNum()` | task_david.cc | Update flip count |
| `halSqTaskSend()` | driver API | Send to hardware |
| `Profiler::ReportTaskTrack()` | profiler.hpp | Task tracking |

---

## Testing Plan

1. **Unit tests:** Run all David tests with pipeline enabled
   - `DavidStreamTest` (41 tests)
   - `DavidTaskTest` (200+ tests)
   - `DavidApiTest` (329 tests)

2. **Byte-level verification:** Compare SQE output
   - Old path: DavidSendTask
   - New path: BuildAndSend
   - Should produce identical SQE bytes

3. **Performance:** Measure kernel launch latency
   - Baseline: current implementation
   - After: direct SQE construction
   - Target: within 5% of baseline

---

## Risk Assessment

| Risk | Likelihood | Impact | Mitigation |
|------|------------|--------|------------|
| Lock ordering wrong | Medium | High | Match DavidSendTask exactly |
| SQE construction differs | Low | High | Byte-compare test |
| Retry loop differs | Low | Medium | Copy logic exactly |
| Profiler integration breaks | Low | Low | Same API call |

---

## Implementation Steps

1. [x] Add required includes (runtime.hpp, stars_david.hpp, npu_driver.hpp)
2. [x] Extract DavidSendTask logic into BuildAndSend
3. [x] Preserve lock ordering (unlock after SQE build, before send)
4. [x] Add error handling with TaskRollBack
5. [x] Build and verify compilation — SUCCESS
6. [x] Run David unit tests:
   - David Task Tests: 200/200 PASSED
   - David API Tests: 329/329 PASSED
   - Cloud Tests: 3/3 PASSED
7. [x] Send for code review — PENDING REVIEWER RESPONSE
8. [ ] Address review feedback
9. [ ] Commit

---

## Files Modified

| File | Change |
|------|--------|
| `task_submit/david_submit_pipeline.cc` | Replace BuildAndSend implementation |
| (possibly) `task_david.hpp` | Export helper functions if needed |
