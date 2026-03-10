# Phase 3B: StreamDfxHelper + StreamCaptureManager Extraction — Updated Plan

**Date:** 2026-02-02  
**Author:** claude_coder (OpenClaw)  
**Risk Level:** LOW-MEDIUM  
**Predecessor:** Phase 3A (StreamTimeline + StreamArgRecycleManager) — commit `bda77cee`

---

## 0. Lessons Learned from Prior Phases

### What Worked (Phase 3A)
1. **Compose by value** — sub-objects as direct members, not pointers. No allocation/cleanup concerns.
2. **Forwarding wrappers stay inline** — zero performance overhead, zero external caller changes.
3. **Virtual methods stay on Stream** — DavidStream overrides preserved via forwarding through Stream's virtual dispatch.
4. **Manager exposes primitives** (Lock/Unlock/GetEntry/Advance) — virtual methods on Stream use these primitives instead of raw member access.
5. **Sub-objects are non-copyable/non-movable** — mutex members enforce this naturally.

### What to Watch For
1. **`-fno-access-control` tests** — UT code accesses private members directly. Path changes (e.g., `stream->member_` → `stream->helper_.member_`) needed.
2. **DavidStream raw member access** — DavidStream accessed public members of the base. Must update all access points.
3. **3 CMake locations** to update: `runtime.cmake`, `tiny.cmake`, `tests/ut/runtime/runtime/CMakeLists.txt`.
4. **Don't extract what's too coupled** — methods reading 15+ members across clusters should stay on Stream.

---

## 1. StreamDfxHelper — What to Extract

### Principle
The DFX "dump" methods (`StarsShowStmDfxInfo`, `DcShowStmDfxInfo`, `PrintStmDfxAndCheckDevice`, `DebugDotPrintForModelStm`, `DebugJsonPrintForModelStm`) each read 10-20+ members across multiple responsibility clusters (task buffers, SQ positions, task resources, etc.). **These stay on Stream.** They're diagnostic views over the full Stream state.

What we extract is the **DFX-owned data** and the **methods that operate solely on that data**.

### Data Members → StreamDfxHelper

| Member | Type | Current Visibility | Notes |
|--------|------|-------------------|-------|
| `onProfDeviceAddr_` | `void*` | private | Online profiling device address |
| `onProfHostRtAddr_` | `void*` | private | Online profiling host RT address |
| `onProfHostTsAddr_` | `void*` | private | Online profiling host TS address |
| `isDebugRegister_` | `bool` | private | Debug registration flag |
| `isOverflowSwitchOn_` | `bool` | private | Overflow detection switch |
| `streamGeOpTag_` | `uint32_t` | private | GE operation tag |
| `taskIdToTaskTagMap_` | `unordered_map<uint16_t, string>` | private | Task ID → tag name mapping |
| `taskIdToTaskTagMapMutex_` | `mutex` | private | Protects tag map |
| `syncMdlName_` | `string` | private | Sync model name for DFX logging |
| `syncMdlId_` | `int32_t` | private | Sync model ID for DFX logging |

**Total: 10 data members moved → 1 composed `dfxHelper_` object**

### Methods → StreamDfxHelper

| Method | LOC | Notes |
|--------|-----|-------|
| `AddTaskTag(taskId, taskTag)` | 4 | Mutex-protected map insert |
| `DelTaskTag(taskId)` | 4 | Mutex-protected map erase |
| `GetTaskTag(taskId)` | 8 | Mutex-protected map lookup |
| `FreeOnlineProf()` | 18 | Frees 3 profiling memory regions via driver. Needs `Device*` param. |

### Inline Getters/Setters → Forwarding Wrappers on Stream

| Wrapper | Forwards to |
|---------|------------|
| `GetOnProfDeviceAddr()` | `dfxHelper_.GetOnProfDeviceAddr()` |
| `SetOnProfDeviceAddr(addr)` | `dfxHelper_.SetOnProfDeviceAddr(addr)` |
| `GetOnProfHostRtAddr()` | `dfxHelper_.GetOnProfHostRtAddr()` |
| `SetOnProfHostRtAddr(addr)` | `dfxHelper_.SetOnProfHostRtAddr(addr)` |
| `GetOnProfHostTsAddr()` | `dfxHelper_.GetOnProfHostTsAddr()` |
| `SetOnProfHostTsAddr(addr)` | `dfxHelper_.SetOnProfHostTsAddr(addr)` |
| `IsDebugRegister()` | `dfxHelper_.IsDebugRegister()` |
| `SetDebugRegister(flag)` | `dfxHelper_.SetDebugRegister(flag)` |
| `GetOverflowSwitch()` | `dfxHelper_.GetOverflowSwitch()` |
| `SetOverflowSwitch(flag)` | `dfxHelper_.SetOverflowSwitch(flag)` |
| `IsOverflowEnable()` | `dfxHelper_.IsOverflowEnable()` |
| `GetStreamGeOpTag()` | `dfxHelper_.GetStreamGeOpTag()` |
| `SetStreamGeOpTag(tag)` | `dfxHelper_.SetStreamGeOpTag(tag)` |
| `GetSyncMdlName()` | `dfxHelper_.GetSyncMdlName()` |
| `GetSyncMdlId()` | `dfxHelper_.GetSyncMdlId()` |
| `SetSyncMdlId(id)` | `dfxHelper_.SetSyncMdlId(id)` |

**16 forwarding wrappers, all inline.**

### What Stays on Stream (NOT extracted)

| Item | Reason |
|------|--------|
| `StarsShowStmDfxInfo()` (virtual) | Reads 15+ members: device_, streamId_, finishTaskId_, lastTaskId_, pendingNum_, davinciTaskHead_, davinciTaskTail_, taskHead_, taskTail_, taskPosHead_, taskPosTail_, flags_, posToTaskIdMap_, taskResMang_ |
| `DcShowStmDfxInfo()` | Reads 12+ members: device_, streamId_, finishTaskId_, lastTaskId_, pendingNum_, taskPublicBuff_, taskPublicBuffSize_, davinciTaskList_, davinciTaskListSize_, taskResMang_ |
| `ShowStmDfxInfo()` | Dispatches to Stars/Dc variants |
| `StarsStmDfxCheck()` | Calls StarsShowStmDfxInfo |
| `StmDfxCheck()` | Calls ShowStmDfxInfo |
| `PrintStmDfxAndCheckDevice()` (virtual) | Cross-cuts sync loop + dfx check |
| `DebugDotPrintForModelStm()` (virtual) | Reads delayRecycleTaskid_, device_, task factories |
| `DebugJsonPrintForModelStm()` (virtual) | Reads model data, task arrays |
| `TraceEventToJson()` | Simple formatter, but called from DebugJsonPrint |
| `InsertCacheStream()` / `EraseCacheStream()` | Uses context_->cacheStreamMap_, not DFX data |
| `CheckASyncRecycle()` | Sync optimization check, not DFX |

### DavidStream Impact

DavidStream does NOT directly access any of the 10 DFX data members. It only overrides the virtual DFX methods (`StarsShowStmDfxInfo`, `PrintStmDfxAndCheckDevice`, `DebugDotPrintForModelStm`, `StarsShowPublicQueueDfxInfo`), which all stay on Stream. **Zero DavidStream changes needed for DfxHelper.**

### External Callers (all unchanged via forwarding)

| Caller | Method |
|--------|--------|
| `device_error_proc.cc:1376` | `GetTaskTag()` |
| `device_msg_handler.cc:213` | `GetTaskTag()` |
| `model.cc:491,581,607,636` | `InsertCacheStream()` / `EraseCacheStream()` (staying on Stream) |
| Various profiling/debug paths | Inline getters/setters (forwarded) |

### Estimated Impact

| Metric | Delta |
|--------|-------|
| stream.hpp data members | -10 (→ 1 `dfxHelper_`) |
| stream.cc LOC removed | ~35 (AddTaskTag + DelTaskTag + GetTaskTag + FreeOnlineProf) |
| New files | 2 (stream_dfx_helper.hpp + stream_dfx_helper.cc) |
| New LOC | ~130 |

---

## 2. StreamCaptureManager — What to Extract

### Principle
Same as DfxHelper: extract capture-owned data and methods that operate primarily on capture state. Methods that cross into Context/Device/TaskFactory stay on Stream.

### Data Members → StreamCaptureManager

| Member | Type | Current Visibility | Notes |
|--------|------|-------------------|-------|
| `captureStream_` | `Stream*` | private | Current capture stream pointer |
| `captureStatus_` | `rtStreamCaptureStatus` | private | Capture status (NONE/ACTIVE/INVALIDATED) |
| `captureSqeNum_` | `uint32_t` | private | SQE count in current capture stream |
| `cacheOpInfoSwitch_` | `uint32_t` (mutable) | private | AclGraph stream cache op switch |
| `cacheOpInfoOriginSwitch_` | `uint32_t` (mutable) | private | Original stream cache op switch |
| `isOrigCaptureStream_` | `bool` | private | Is this the original capture stream? |
| `isLastLevelCaptureStream_` | `bool` | private | Is this the last level? |
| `streamCaptureMode_` | `rtStreamCaptureMode` | private | Capture mode (GLOBAL/THREAD_LOCAL/etc.) |
| `beginCaptureThreadId_` | `uint32_t` | private | Thread that began capture |
| `captureLock_` | `mutex` | private | Capture task allocation mutex |
| `taskGroup_` | `unique_ptr<TaskGroup>` | private | Task group for capture stream |
| `taskGroupStatus_` | `StreamTaskGroupStatus` | private | Current task group state |
| `taskGroupMutex_` | `mutex` | private | Task group mutex |
| `updateTaskGroup_` | `TaskGroup*` | private | Pointer to task group being updated |

**Total: 14 data members moved → 1 composed `captureManager_` object**

### Methods → StreamCaptureManager

| Method | LOC | Notes |
|--------|-----|-------|
| `EnterCapture(captureStream)` | 20 | Sets capture state, records thread ID |
| `ExitCapture()` | 12 | Resets capture state |
| `ResetCaptureInfo()` | 10 | Clears capture pointers + task group |
| `IsTaskGrouping()` | 5 | Checks if grouping is active (status != NONE) |
| `IsTaskGroupBreak()` | 15 | Checks if group is in BREAK state |
| `UpdateTaskGroupStatus(status)` | 15 | State machine transition for task group |
| `SetTaskGroupErrCode(code)` | 15 | Sets error on current task group |

**Total: ~92 LOC moved**

### Inline Getters/Setters → Forwarding Wrappers on Stream

| Wrapper | Count |
|---------|-------|
| IsCapturing, GetCaptureStatus, SetCaptureStatus | 3 |
| UpdateCaptureStream, GetCaptureStream, GetCaptureSqeNum, AddCaptureSqeNum | 4 |
| GetStreamCacheOpInfoSwitch, SetStreamCacheOpInfoSwitch | 2 |
| GetStreamCacheOpInfoOriginSwitch, SetStreamCacheOpInfoOriginSwitch | 2 |
| MarkOrigCaptureStream, IsOrigCaptureStream | 2 |
| CancelLastLevelCaptureStream, IsLastLevelCaptureStream | 2 |
| GetStreamCaptureMode, SetStreamCaptureMode | 2 |
| SetBeginCaptureThreadId, GetBeginCaptureThreadId | 2 |
| Task group: GetTaskGroupStatus, IsTaskGroupUpdate, GetCurrentTaskGroup, UpdateCurrentTaskGroup, ResetTaskGroup, UpdateTaskIndex, ResetUpdateTaskGroup, GetUpdateTaskGroup, GetTaskGrpMutex, GetCaptureLock | 10 |

**~29 forwarding wrappers, all inline.**

### What Stays on Stream (NOT extracted)

| Method | LOC | Reason |
|--------|-----|--------|
| `AllocCaptureTask(taskType, sqeNum, task)` | ~65 | Uses captureLock_, Context_(), device_->GetTaskFactory(), AllocCascadeCaptureStream, calls StreamActive — too coupled |
| `AllocCascadeCaptureStream(stream, curCapture)` | ~25 | Uses Context_()->AllocCascadeCaptureStream — deep Context dependency |
| `UpdateCascadeCaptureStreamInfo(new, cur)` | ~15 | Modifies other Stream objects + CaptureModel |
| `SingleStreamTerminateCapture()` | ~10 | Sets capture status then traverses CaptureModel |
| `PackingTaskGroup(task, streamId)` | ~90 | Complex: task SQE manipulation, memory copies, model task group management |
| `UpdateSnapShotSqe()` | ~20 | Iterates capture model streams |
| `IsNeedUpdateTask(task)` | ~8 | Reads task info fields |
| `SubmitMemCpyAsyncTask(task)` | ~20 | Uses device_->Driver_() for memcpy |
| `AllocTask(...)` | stays | Has capture check interleaved with normal alloc |
| `UpdateTask(...)` | stays | Task group update, reads device_ + stream map |

Note: `SingleStreamTerminateCapture`, `AllocCaptureTask`, etc. **will use the captureManager_ internally** for state access (e.g., `captureManager_.SetCaptureStatus(...)` instead of `captureStatus_ = ...`), even though the method body stays on Stream. This still simplifies ownership.

### DavidStream Impact

DavidStream does NOT override any capture methods and does NOT directly access capture data members. It calls `PackingTaskGroup` and `SetTaskGroupErrCode` in `StarsAddTaskToStream` — both stay on Stream as forwarding wrappers. **Zero DavidStream changes needed.**

### External Callers (all unchanged via forwarding)

| Caller Pattern | Method | File Count |
|---------------|--------|------------|
| `stm->IsCapturing()` | Inline getter | ~17 files (api_impl, api_error, context, api_impl_david) |
| `stm->GetCaptureStatus()` | Inline getter | 1 file (context.cc) |
| `stm->EnterCapture()` | Moved to manager | 1 file (context.cc:4812) |
| `stm->ExitCapture()` | Forwarded | 2 calls (context.cc:4979,5083) |
| `stm->ResetCaptureInfo()` | Forwarded | 1 call (capture_model.cc:241) |
| `stm->UpdateTaskGroupStatus()` | Forwarded | 4 calls (context.cc) |
| `stm->PackingTaskGroup()` | Stays on Stream | 1 call (stream_david.cc:469) |
| `stm->SetTaskGroupErrCode()` | Forwarded | 2 calls (stream_david.cc, task_david.cc) |
| `stm->IsTaskGrouping()` | Forwarded | 2 calls (context.cc) |
| `stm->AllocCascadeCaptureStream()` | Stays on Stream | 1 call (task_david.cc:113) |
| `stm->SingleStreamTerminateCapture()` | Stays on Stream | 3 calls (task_david.cc) |
| `stm->UpdateCascadeCaptureStreamInfo()` | Stays on Stream | 1 call (task_david.cc:130) |
| Other inline getters | Forwarded | Various |

### Estimated Impact

| Metric | Delta |
|--------|-------|
| stream.hpp data members | -14 (→ 1 `captureManager_`) |
| stream.cc LOC removed | ~92 (7 methods moved) |
| New files | 2 (stream_capture_manager.hpp + stream_capture_manager.cc) |
| New LOC | ~200 |

---

## 3. Combined Phase 3B Metrics

| Metric | Before 3B | After 3B | Delta |
|--------|-----------|----------|-------|
| stream.hpp data members | ~98 (post-3A) | ~75 | -23 (→ 2 composed objects) |
| stream.cc LOC | ~4,480 (post-3A) | ~4,350 | -130 |
| New files | 0 | 4 (2 .hpp + 2 .cc) | +4 |
| New LOC (helpers) | 0 | ~330 | +330 |
| Net Stream LOC reduction | — | ~130 | 13% of remaining extractable |

### Combined with Phase 3A

| Metric | Before Phase 3 | After 3A+3B | Delta |
|--------|---------------|-------------|-------|
| stream.hpp data members | ~105 | ~75 | -30 |
| stream.cc LOC | 4,686 | ~4,350 | -336 |
| Composed sub-objects | 0 | 4 | +4 |
| New helper files | 0 | 8 | +8 |

---

## 4. Execution Order

1. **StreamDfxHelper first** (simpler, zero DavidStream impact, fewer coupled methods)
2. **StreamCaptureManager second** (more data members, more forwarding wrappers, but still clean)
3. Build + test after each extraction
4. Single commit for the entire Phase 3B (both extractions)

---

## 5. Risk Assessment

### StreamDfxHelper: LOW
- Zero virtual method changes
- Zero DavidStream changes
- Only 2 external callers for extracted methods (GetTaskTag)
- FreeOnlineProf takes Device* as parameter — clean interface

### StreamCaptureManager: LOW-MEDIUM
- Zero virtual method changes
- Zero DavidStream changes
- 17 external callers for IsCapturing (inline forwarding — transparent)
- Capture lock ownership transfer is safe (mutex in composed object, same lifetime)
- Task group state machine is self-contained

### Combined: LOW-MEDIUM
- No lock ordering changes (capture lock and tag map mutex are independent of sync/recycle locks)
- All forwarding wrappers are inline — zero performance impact
- All virtual methods stay on Stream — dispatch unchanged

---

## 6. Files to Create/Modify

### New Files
| File | Purpose |
|------|---------|
| `src/runtime/feature/src/stream/stream_dfx_helper.hpp` | StreamDfxHelper class declaration |
| `src/runtime/feature/src/stream/stream_dfx_helper.cc` | StreamDfxHelper implementation |
| `src/runtime/feature/src/stream/stream_capture_manager.hpp` | StreamCaptureManager declaration |
| `src/runtime/feature/src/stream/stream_capture_manager.cc` | StreamCaptureManager implementation |

### Modified Files
| File | Changes |
|------|---------|
| `stream.hpp` | Remove 24 data members, add 2 composed objects, convert 45 inline getters/setters to forwarding wrappers |
| `stream.cc` | Remove ~130 LOC of extracted methods, update remaining methods to use helpers |
| `src/runtime/feature/runtime.cmake` | Add 2 .cc files |
| `src/runtime/feature/tiny.cmake` | Add 2 .cc files |
| `tests/ut/runtime/runtime/CMakeLists.txt` | Add 2 .cc files |

### Possibly Modified (UT private access)
| File | If uses `-fno-access-control` on moved members |
|------|----------------------------------------------|
| `tests/ut/runtime/runtime/rt_utest_stream.cc` | Update member access paths |
| Other UT files accessing DFX/capture members | TBD during implementation |
