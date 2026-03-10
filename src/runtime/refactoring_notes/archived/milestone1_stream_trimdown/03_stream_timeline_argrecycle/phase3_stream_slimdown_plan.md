# Phase 3: Stream Base Class Slimdown — Detailed Refactoring Plan

**Date:** 2025-01-30  
**Author:** Automated analysis of CANN Runtime codebase  
**Risk Level:** HIGH — Stream is the central abstraction for all task submission, synchronization, and lifecycle

---

## 1. Stream Class Audit

### Overview
- **stream.hpp**: 1,524 LOC, ~66 virtual methods, ~105+ data members
- **stream.cc**: 4,686 LOC
- **Total data members**: ~105 (13 protected, ~72 private, ~20 public)
- **Total methods (including inline getters/setters)**: ~180+

### Responsibility Clusters

---

#### 1.1 Lifecycle Cluster
**Methods** (~15 methods, ~800 LOC in .cc):

| Method | Virtual? | LOC (.cc) |
|--------|----------|-----------|
| `Stream()` (4 constructors) | No | ~50 |
| `~Stream()` | Yes (override of NoCopy) | ~80 |
| `Setup()` | Virtual | ~120 |
| `SetupWithoutBindSq()` | Virtual | ~80 |
| `TearDown()` | Virtual | ~200 |
| `Destructor()` | No | ~10 |
| `ResetStreamConstruct()` | No | ~40 |
| `ResetHostResourceForPersistentStream()` | No | ~10 |
| `CreateStreamTaskRes()` | Virtual | ~25 |
| `ReleaseStreamTaskRes()` | No | ~10 |
| `SubmitCreateStreamTask()` | No (private) | ~20 |
| `SetL2Addr()` | No | ~20 |
| `ProcL2AddrTask()` | No | ~15 |
| `FreeStreamId()` | No | ~25 |
| `CheckGroup()` | No | ~15 |
| `AllocLogicCq()` | No | ~35 |

**Data Members Used**: `device_`, `streamId_`, `sqId_`, `cqId_`, `priority_`, `flags_`, `dvppGrp_`, `sqRegVirtualAddr_`, `l2BaseVaddr_`, `pteVA_`, `pte_`, `needSubmitTask_`, `context_`, `satMode_`, `sqDepth_`, `taskResMang_`, `isFlowCtrl`, `streamResId`, `executedTimesSvm_`, `needFastcqFlag_`, `hcclIndex_`, `isCtrlStream_`, `sqeBuffer_`, `sqeBufferSize_`, `poolId_`, `sqIdMemAddr_`, `isSoftwareSqEnable_`, `sqAddr_`, `sqMemOrderType_`

---

#### 1.2 Task Management Cluster
**Methods** (~35 methods, ~1,200 LOC in .cc):

| Method | Virtual? | LOC (.cc) |
|--------|----------|-----------|
| `AddTaskToStream()` | No | ~30 |
| `AddTaskToList()` | Virtual | ~25 |
| `StarsAddTaskToStream()` | Virtual | ~50 |
| `TryDelRecordedTask()` | No | ~60 |
| `TryDelDavinciRecordedTask()` | No | ~35 |
| `TryDelPublicRecordedTask()` | No | ~30 |
| `StarsTryDelRecordedTask()` | No | ~30 |
| `GetPublicTaskHead()` | No | ~35 |
| `StarsGetPublicTaskHead()` | Virtual | ~30 |
| `BatchDelDavinciRecordedTask()` | No | ~15 |
| `GetRecycleTaskHeadId()` | No | ~15 |
| `ClearTaskCount()` | No | ~8 |
| `GetTaskRevFlag()` | No | ~20 |
| `IsStreamFull()` | No | ~8 |
| `NeedSaveTask()` | No | ~15 |
| `IsDavinciTask()` | No | ~8 |
| `IsFusionKernelTask()` | No | ~3 |
| `IsTaskLimited()` | No | ~20 |
| `SetStreamMark()` | No | ~10 |
| `AllocTask()` | No | ~40 |
| `AllocCaptureTask()` | No | ~50 |
| `UpdateTask()` | No | ~30 |
| `TaskReclaim()` | No | ~12 |
| `ProcFlipTask()` | No | ~10 |
| `IsNeedSendFlipTask()` | Virtual | ~15 |
| `ReportDestroyFlipTask()` | No | ~10 |
| `SetMaxTaskId()` | No | ~5 |
| `IsNeedPostProc()` | No | ~30 |
| `IsReclaimAsync()` | No | ~20 |
| `GetTaskIdByPos()` | Virtual | ~15 |
| `UpdateTaskPosHead()` | No | ~10 |
| `DelPosToTaskIdMap()` | No | ~8 |
| Inline getters/setters: `GetLastTaskId`, `SetLastTaskId`, `GetTaskHead`, `GetTaskTail`, `GetDavinciTaskHead/Tail`, `GetPendingNum`, `GetTaskPosHead`, `GetTaskPosTail`, `GetCurSqPos`, `GetMaxTaskId`, `GetDelayRecycleTaskSqeNum`, etc. | Various | ~100 (inline) |

**Data Members Used**: `taskPublicBuff_`, `taskPublicBuffSize_`, `taskHead_`, `taskTail_`, `countingNum_`, `davinciTaskHead_`, `davinciTaskTail_`, `davinciTaskList_`, `davinciTaskListSize_`, `davinciTaskMutex_`, `taskPersistentHead_`, `taskPersistentTail_`, `countingPersistentNum_`, `taskPersistentBuff_`, `delayRecycleTaskid_`, `bindFlag_`, `lastTaskId_`, `lastEventId_`, `finishTaskId_`, `pendingNum_`, `posToTaskIdMap_`, `posToTaskIdMapSize_`, `posToTaskIdMapLock_`, `taskPosHead_`, `taskPosTail_`, `maxTaskId_`, `taskIdFlipNum_`, `earlyRecycleTaskHead_`, `persistentTaskid_`, `persistentTaskMutex_`, `publicTaskMutex_`, `countingActiveNum_`, `limitFlag_`, `recycleFlag_`

---

#### 1.3 SQ/CQ Management Cluster
**Methods** (~20 methods, ~400 LOC in .cc):

| Method | Virtual? | LOC (.cc) |
|--------|----------|-----------|
| `SqCqUpdate()` | Virtual | ~20 |
| `ReAllocStreamId()` | Virtual | ~25 |
| `Restore()` | Virtual | ~20 |
| `CleanSq()` | Virtual | ~5 |
| `QuerySq()` | Virtual | ~5 |
| `StarsCheckSqeFull()` | No | ~20 |
| `StarsSqTailAdd()` | No | ~5 |
| `StarsSqHeadSet()` | No | ~5 |
| `StarsWrRecordEnQueue()` | No | ~10 |
| `StarsWrRecordDeQueue()` | No | ~8 |
| `UpdateSqCq()` | No | ~8 |
| `ResetSqCq()` | No | ~5 |
| `AllocSoftwareSqAddr()` | No | ~25 |
| `SetSqRegVirtualAddrToDevice()` | No | ~10 |
| `AllocExecutedTimesSvm()` | No | ~15 |
| `FreeExecutedTimesSvm()` | No | ~10 |
| `GetStarsVersion()` | No | ~25 |
| `EschedManage()` | No | ~50 |
| `IsExistCqe()` | Virtual | ~10 |
| Inline getters/setters: `GetSqId`, `GetCqId`, `GetSqRegVirtualAddr`, `GetSqBaseAddr`, `SetSqBaseAddr`, `GetSqDepth`, `SetSqDepth`, `SetSqTailPos`, `GetSqTailPos`, `GetSqeBuffer`, `GetSqMemOrderType`, `IsSoftwareSqEnable`, `SetSoftWareSqEnable`, `GetSqIdMemAddr`, `SetSqIdMemAddr`, `GetLogicalCqId`, `SetLogicalCqId`, `GetPoolId`, `SetPoolId` | No | ~80 (inline) |

**Data Members Used**: `sqId_`, `cqId_`, `sqRegVirtualAddr_`, `sqTailPos_`, `sqHeadPos_`, `wrRecordQueue_`, `sqAddr_`, `sqMemOrderType_`, `isSoftwareSqEnable_`, `sqDepth_`, `sqeBuffer_`, `sqeBufferSize_`, `sqIdMemAddr_`, `logicalCqId_`, `poolId_`, `executedTimesSvm_`

---

#### 1.4 Synchronization Cluster
**Methods** (~25 methods, ~1,200 LOC in .cc):

| Method | Virtual? | LOC (.cc) |
|--------|----------|-----------|
| `Synchronize()` | Virtual | ~70 |
| `SynchronizeImpl()` | No | ~20 |
| `SynchronizeExecutedTask()` | Virtual | ~40 |
| `WaitConcernedTaskRecycled()` | No | ~25 |
| `SynchronizeDelayTime()` | Virtual | ~25 |
| `WaitEvent()` | No | ~3 |
| `WaitForTask()` | No | ~90 |
| `WaitTask()` | No | ~60 |
| `StarsWaitForTask()` | No | ~120 |
| `ModelWaitForTask()` | No | ~40 |
| `QueryWaitTask()` | Virtual | ~30 |
| `GetLastTaskIdFromCqShm()` | No | ~10 |
| `GetLastTaskIdFromRtsq()` | Virtual | ~25 |
| `GetLastFinishTaskId()` | No | ~25 |
| `GetFinishedTaskIdBySqHead()` | Virtual | ~25 |
| `IsWaitFinish()` | Virtual | ~5 |
| `IsTaskExcuted()` | Virtual | ~5 |
| `Query()` | No | ~35 |
| `GetMaxTryCount()` | No | ~15 |
| `StarsGetMaxTryCount()` | Virtual | ~15 |
| `KernelFusionStart()` | No | ~20 |
| `KernelFusionEnd()` | No | ~20 |
| `StreamSyncFinishReport()` | No | ~5 |
| `SubmitRecordTask()` | Virtual | ~40 |
| `ProcRecordTask()` | No | ~20 |
| `JudgeTaskFinish()` | Virtual | ~5 |
| `JudgeHeadTailPos()` | Virtual | ~25 |
| Lock methods: `StreamLock`, `StreamUnLock`, `StreamSyncLock`, `StreamSyncTryLock`, `StreamSyncUnLock`, `StreamRecycleLock`, `StreamRecycleUnlock` | No | ~25 |
| `AcquireTimeline()`, `ReleaseTimeline()`, `GetTimelineValue()` | No | ~60 |

**Data Members Used**: `streamSyncMutex_`, `streamMutex_`, `recycleMutex_`, `lastTaskId_`, `finishTaskId_`, `pendingNum_`, `streamStopSyncFlag_`, `streamFastSync_`, `syncTimeout_`, `needSync_`, `lastRecyclePos_`, `timelineMutex_`, `timelineOffset_`, `timelineAddr_`, `timelineBase_`, `fusioning_`, `lastHalfRecord_`, `executeEndTaskid_`, `recycleEndTaskId_`, `latestConcernedTaskId`, `abortStatus_`

---

#### 1.5 Abort/Error Cluster
**Methods** (~20 methods, ~500 LOC in .cc):

| Method | Virtual? | LOC (.cc) |
|--------|----------|-----------|
| `SetAbortStatus()` | Virtual | ~5 |
| `GetAbortStatus()` | Virtual | ~3 |
| `SetBeingAbortedFlag()` | Virtual | ~3 |
| `GetBeingAbortedFlag()` | Virtual | ~3 |
| `TaskKill()` | Virtual | ~5 |
| `TaskAbortByType()` | Virtual | ~5 |
| `QueryAbortStatusByType()` | Virtual | ~5 |
| `RecoverAbortByType()` | Virtual | ~5 |
| `QueryRecoverStatusByType()` | Virtual | ~5 |
| `TaskAbortAndQueryStatus()` | No | ~40 |
| `StreamAbort()` | No | ~40 |
| `StreamStop()` | No | ~20 |
| `StreamRecoverAbort()` | Virtual | ~3 (stub) |
| `ModelAbortById()` | Virtual | ~3 (stub) |
| `StreamTaskClean()` | Virtual | ~25 |
| `EnterFailureAbort()` | Virtual | ~30 |
| `SetFailMode()` | No | ~30 |
| `GetError()` | No | ~40 |
| `GetErrorForAbortOnFailure()` | No | ~8 |
| `ProcessDrvErr()` | No | ~15 |
| `GetSynchronizeError()` | Virtual (private) | ~15 |
| `CheckContextStatus()` | Virtual | ~20 |
| `CheckContextTaskSend()` | No | ~20 |
| `ReportErrorMessage()` | No | ~8 |
| `SetContextFailureCode()` | No | ~5 |
| `AbortedStreamToFull()` | No | ~8 |
| `RecycleTaskWithCtrlsq()` | No | ~30 |
| `ResClear()` | Virtual | ~50 |
| Inline: `SetErrCode`, `GetErrCode`, `SetDrvErr`, `GetDrvErr`, `SetFailureMode`, `GetFailureMode`, `SetMode`, `GetMode`, `SetFlowCtrlFlag`, `ClearFlowCtrlFlag`, `GetFlowCtrlFlag` | No | ~50 (inline) |

**Data Members Used**: `abortStatus_`, `isBeingAborted_`, `errCode_`, `drvErr_`, `failureMode_`, `modeMutex`, `modeConfig_`, `errorMsg_`, `errorMsgLock_`, `isForceRecycle_`, `isFlowCtrl`, `isSubmitTaskFail_`

---

#### 1.6 DFX/Profiling Cluster
**Methods** (~20 methods, ~400 LOC in .cc):

| Method | Virtual? | LOC (.cc) |
|--------|----------|-----------|
| `StarsShowStmDfxInfo()` | Virtual | ~50 |
| `DcShowStmDfxInfo()` | No | ~80 |
| `ShowStmDfxInfo()` | No | ~8 |
| `StarsStmDfxCheck()` | No | ~20 |
| `StmDfxCheck()` | No | ~20 |
| `PrintStmDfxAndCheckDevice()` | Virtual | ~15 |
| `DebugDotPrintForModelStm()` | Virtual | ~50 |
| `DebugJsonPrintForModelStm()` | Virtual | ~80 |
| `TraceEventToJson()` | No | ~15 |
| `FreeOnlineProf()` | No | ~15 |
| `InsertCacheStream()` | No | ~8 |
| `EraseCacheStream()` | No | ~8 |
| `CheckASyncRecycle()` | No | ~15 |
| `AddTaskTag()`, `DelTaskTag()`, `GetTaskTag()` | No | ~20 |
| Inline: `IsDebugRegister`, `SetDebugRegister`, `GetOverflowSwtich`, `SetOverflowSwitch`, `IsOverflowEnable`, `GetStreamTag`, `SetStreamTag`, `SetOnProfDeviceAddr`, `GetOnProfDeviceAddr`, `SetOnProfHostRtAddr`, `GetOnProfHostRtAddr`, `SetOnProfHostTsAddr`, `GetOnProfHostTsAddr` | No | ~60 (inline) |

**Data Members Used**: `onProfDeviceAddr_`, `onProfHostRtAddr_`, `onProfHostTsAddr_`, `isDebugRegister_`, `isOverflowSwitchOn_`, `streamGeOpTag_`, `taskIdToTaskTagMap_`, `taskIdToTaskTagMapMutex_`, `syncMdlName_`, `syncMdlId_`

---

#### 1.7 Capture/Graph Cluster
**Methods** (~15 methods, ~250 LOC in .cc):

| Method | Virtual? | LOC (.cc) |
|--------|----------|-----------|
| `EnterCapture()` | No | ~15 |
| `ExitCapture()` | No | ~15 |
| `ResetCaptureInfo()` | No | ~8 |
| `SingleStreamTerminateCapture()` | No | ~10 |
| `AllocCascadeCaptureStream()` | No | ~25 |
| `UpdateCascadeCaptureStreamInfo()` | No | ~15 |
| `PackingTaskGroup()` | No | ~15 |
| `UpdateTaskGroupStatus()` | No | ~15 |
| `IsTaskGrouping()` | No | ~3 |
| `IsTaskGroupBreak()` | No | ~15 |
| `SetTaskGroupErrCode()` | No | ~15 |
| `UpdateSnapShotSqe()` | No | ~20 |
| `IsNeedUpdateTask()` | No | ~5 |
| `SubmitMemCpyAsyncTask()` | No | ~20 |
| Inline: `IsCapturing`, `GetCaptureStatus`, `SetCaptureStatus`, `UpdateCaptureStream`, `GetCaptureStream`, `GetCaptureSqeNum`, `AddCaptureSqeNum`, `MarkOrigCaptureStream`, `IsOrigCaptureStream`, `CancelLastLevelCaptureStream`, `IsLastLevelCaptureStream`, `GetStreamCaptureMode`, `SetStreamCaptureMode`, `GetStreamCacheOpInfoSwitch/OriginSwitch` | No | ~80 (inline) |

**Data Members Used**: `captureStream_`, `captureStatus_`, `captureSqeNum_`, `captureStream_`, `streamCaptureMode_`, `isOrigCaptureStream_`, `isLastLevelCaptureStream_`, `taskGroup_`, `taskGroupStatus_`, `taskGroupMutex_`, `updateTaskGroup_`, `captureLock_`, `cacheOpInfoSwitch_`, `cacheOpInfoOriginSwitch_`, `beginCaptureThreadId_`

---

#### 1.8 Arg Recycle Cluster
**Methods** (~6 methods, ~120 LOC in .cc):

| Method | Virtual? | LOC (.cc) |
|--------|----------|-----------|
| `CreateArgRecycleList()` | No | ~25 |
| `DestroyArgRecycleList()` | No | ~10 |
| `AddArgToRecycleList()` | Virtual | ~30 |
| `ProcArgRecycleList()` | Virtual | ~15 |
| `GetNextRecycleArg()` | No | ~12 |

**Data Members Used**: `argRecycleList_`, `argRecycleListSize_`, `argRecycleListHead_`, `argRecycleListTail_`, `argRecycleListMutex_`

---

#### 1.9 Other / Miscellaneous
**Methods** (~20 methods, ~200 LOC in .cc):

| Method | Category | LOC (.cc) |
|--------|----------|-----------|
| `ModelTaskUpdate()` | Model | ~30 |
| `Model_()`, `SetModel()`, `DelModel()`, `GetModelNum()`, `IsModelsDebugRegister()` | Model mgmt | ~20 |
| `InsertPendingList()`, `ExecPendingList()`, `IsPendingListEmpty()` | Host task | ~30 |
| `InsertResLimit()`, `ResetResLimit()`, `GetResValue()`, `GetResLimitFlag()` | Resource limits | ~20 |
| `GetDvppRRTaskAddr()` | DVPP | ~15 |
| `InsertLabelList()` | Labels | ~5 (inline) |
| `GetGroupId()` | Group | ~10 |
| `FreePersistentTaskID()` (2 overloads) | Persistent task | ~20 |
| `IsPersistentTaskFull()` | Persistent task | ~5 |
| Various inline getters/setters | Mixed | ~200 (inline) |

**Data Members Used**: `models_`, `latestModelId_`, `hostTaskPendingList_`, `hostTaskMutex_`, `resLimitArray_`, `resLimitFlag_`, `dvppRRTaskAddr_`, `dvppRRTaskAddrLock_`, `labels_`, `labelLock_`, `name_`, `switchNArg_`, `memContainOverflowAddr_`, `devTilingTblAddr`, `recordDevMemAddr_`, `cacheTrackTaskid_`, `argsHandle_`

---

### Summary Table

| Cluster | Methods | ~LOC (.cc) | Data Members | Virtual Methods |
|---------|---------|------------|--------------|-----------------|
| Lifecycle | ~15 | ~800 | ~30 | 5 |
| Task Management | ~35 | ~1,200 | ~35 | 8 |
| SQ/CQ Management | ~20 | ~400 | ~16 | 4 |
| Synchronization | ~25 | ~1,200 | ~21 | 11 |
| Abort/Error | ~20 | ~500 | ~12 | 14 |
| DFX/Profiling | ~20 | ~400 | ~10 | 4 |
| Capture/Graph | ~15 | ~250 | ~15 | 0 |
| Arg Recycle | ~6 | ~120 | ~5 | 2 |
| Other/Misc | ~20 | ~200 | ~15 | 0 |
| **TOTAL** | **~180** | **~5,070** | **~105 unique** | **~48** |

*Note: Some members are shared across clusters (e.g. `device_`, `streamId_`, `flags_`). LOC counts are approximate and include inline.*

---

## 2. DavidStream Override Analysis

DavidStream (stream_david.hpp/cc: 1,177 + 114 LOC) overrides **39** virtual methods.

### Complete Override List

| # | Override Method | Cluster | Why Override? | Composition Possible? |
|---|----------------|---------|---------------|----------------------|
| 1 | `~DavidStream()` | Lifecycle | Different cleanup: unmaps SQ reg VA, frees cntNotifyId, different arg release path | Partially — destructor ordering is tricky |
| 2 | `Setup()` | Lifecycle | Calls `SetupByFlagAndCheck()` instead of base Setup; no wrRecordQueue, no posToTaskIdMap, different SQ/CQ alloc path (AllocDavidStreamSqCq) | Yes — setup strategy pattern |
| 3 | `TearDown()` | Lifecycle | Uses `TaskResManageDavid` head/tail instead of pendingNum; submits maintenance task differently; different recycle loop | Yes — teardown strategy |
| 4 | `CreateStreamTaskRes()` | Lifecycle | Creates `TaskResManageDavid` instead of `TaskResManage` | Yes — factory pattern |
| 5 | `AddTaskToList()` | Task Mgmt | Uses `publicQueueHead_/Tail_` (David-specific members); only adds tasks with `needPostProc` | Yes — task list strategy |
| 6 | `StarsAddTaskToStream()` | Task Mgmt | Uses David-specific task res for pos tracking; different pending/bind logic; tracks `latestConcernedTaskId` | Partially |
| 7 | `StarsGetPublicTaskHead()` | Task Mgmt | Uses David-specific `publicQueueHead_/Tail_` and taskResTail | Yes |
| 8 | `GetPendingNum()` | Task Mgmt | Delegates to `TaskResManageDavid::GetPendingNum()` instead of `pendingNum_` | Yes — strategy |
| 9 | `GetCurSqPos()` | Task Mgmt | Delegates to `TaskResManageDavid::GetTaskPosTail()` | Yes |
| 10 | `GetDelayRecycleTaskSqeNum()` | Task Mgmt | Delegates to `TaskResManageDavid` | Yes |
| 11 | `GetTaskIdByPos()` | Task Mgmt | Gets from `TaskResManageDavid::GetTaskInfo(pos)->id` instead of `posToTaskIdMap_` | Yes |
| 12 | `GetTaskPosHead()` | Task Mgmt | Delegates to `TaskResManageDavid` | Yes |
| 13 | `GetTaskPosTail()` | Task Mgmt | Delegates to `TaskResManageDavid` | Yes |
| 14 | `SubmitRecordTask()` | Sync | Uses `ProcStreamRecordTask()` (David-specific free function) | Yes — strategy |
| 15 | `QueryWaitTask()` | Sync | Uses SQ head/tail from `TaskResManageDavid` instead of CQ shm | Yes |
| 16 | `GetLastTaskIdFromRtsq()` | Sync | Returns `RT_ERROR_NONE` immediately (no-op) | Yes |
| 17 | `IsWaitFinish()` | Sync | Uses `TaskResManageDavid` head/tail circular buffer logic | Yes |
| 18 | `IsTaskExcuted()` | Sync | Delegates to `IsWaitFinish()` instead of `TASK_ID_GEQ` | Yes |
| 19 | `SynchronizeDelayTime()` | Sync | Uses `taskPoolNum` from `TaskResManageDavid` for distance calc | Yes |
| 20 | `JudgeTaskFinish()` | Sync | Uses SQ head/tail from `TaskResManageDavid` with circular buffer | Yes |
| 21 | `JudgeHeadTailPos()` | Sync | Delegates to own `JudgeTaskFinish()` | Yes |
| 22 | `StarsGetMaxTryCount()` | Sync | Simpler logic: returns 0 if empty, else threshold | Yes |
| 23 | `PrintStmDfxAndCheckDevice()` | DFX | Calls David-specific `StarsShowStmDfxInfo()` | Yes |
| 24 | `StarsShowStmDfxInfo()` | DFX | Iterates `TaskResManageDavid` | Yes |
| 25 | `StarsShowPublicQueueDfxInfo()` | DFX | Uses David-specific `publicQueueHead_/Tail_` | Yes |
| 26 | `DebugDotPrintForModelStm()` | DFX | Iterates `TaskResManageDavid` head/tail | Yes |
| 27 | `DavidUpdatePublicQueue()` | Task Mgmt | Updates David-specific `publicQueueHead_` | Yes |
| 28 | `IsCntNotifyReachThreshold()` | Other | David-specific counting notify logic | Yes |
| 29 | `ApplyCntNotifyId()` | Other | David-specific notify allocation | Yes |
| 30 | `GetCntNotifyId()` | Other | David-specific | Yes |
| 31 | `ApplyCntValue()` | Other | David-specific record version | Yes |
| 32 | `ResClear()` | Abort | Uses `TaskResManageDavid::GetPendingNum()` and `TaskReclaimByStream` | Partially |
| 33 | `StreamTaskClean()` | Abort | Uses `RecycleModelBindStreamAllTask` | Partially |
| 34 | `StreamRecoverAbort()` | Abort | Fully implemented (base is stub) | Yes — abort strategy |
| 35 | `ModelAbortById()` | Abort | Fully implemented (base is stub) | Yes — abort strategy |
| 36 | `GetAbortStatus()` | Abort | Returns `abortStatus_` directly (base locks `streamMutex_`) | No — trivial |
| 37 | `AddArgToRecycleList()` | Arg Recycle | Handles `TS_TASK_TYPE_FUSION_KERNEL` additionally | Yes — strategy |
| 38 | `ProcArgRecycleList()` | Arg Recycle | Uses `argManage_->RecycleDevLoader()` instead of `ArgLoader_()->Release()` | Yes — strategy |
| 39 | `IsSeparateSendAndRecycle()` | Other | Adds `!IsSoftwareSqEnable` and AICPU/CP_PROCESS flag checks | Yes |

### Override Pattern Analysis

Most overrides fall into two patterns:
1. **Different task resource management**: David uses `TaskResManageDavid` (pos-based, not taskId-based), so any method touching head/tail/pending must be overridden
2. **Different arg management**: David has `DavidArgManage` (pool-based), so recycle paths differ

**Key insight**: If `TaskResManage` was polymorphic and Stream delegated to it, ~15 overrides could be eliminated. Similarly, if arg management was extracted, ~4 more overrides disappear.

---

## 3. StreamWithDqs Analysis

StreamWithDqs (stream_with_dqs.hpp/cc: 94 + 321 LOC) extends DavidStream with:

### Additional Responsibilities
1. **DQS Control Space**: Manages `stars_dqs_ctrl_space_t` — ioctl-based allocation/destruction
2. **DQS Inter-chip Space**: Manages `stars_dqs_inter_chip_space_t` for cross-chip communication
3. **DQS Scheduling Config**: `SetDqsSchedCfg()` configures input/output queue info in ctrl space
4. **Notify/CountNotify ownership**: Holds `dqsNotify_` and `dqsCountNotify_` pointers
5. **Accelerator subscription info**: `accSubInfo_` for queue subscriptions

### Overrides (4 methods)
| Method | Why? |
|--------|------|
| `SetupByFlagAndCheck()` | Adds DQS ctrl space and inter-chip space creation after base setup |
| `Setup()` | Calls own `SetupByFlagAndCheck()` |
| `TearDown()` | Forces destroy for DQS ctrl/inter-chip streams |
| `~StreamWithDqs()` | Destroys DQS spaces, frees notify objects |

### Assessment
StreamWithDqs is a clean, focused extension. It adds ~6 data members and ~4 methods specific to DQS functionality. This is a good example of inheritance used appropriately — it adds a feature orthogonal to the base class. **No refactoring needed for StreamWithDqs itself.**

---

## 4. Caller Impact Analysis

External callers outside of stream.cc/stream.hpp (files in `src/runtime/feature/`):

| Method Cluster | Key Methods | External File Count |
|---------------|-------------|-------------------|
| **Synchronization** | `Synchronize`, `WaitEvent`, `WaitForTask`, `Query` | **~50 files** (Synchronize alone) |
| **SQ/CQ** | `GetSqId`, `GetCqId`, `SqRegVirtualAddr` | **~51 files** (GetSqId) |
| **Task Management** | `AddTaskToStream`, `StarsAddTaskToStream`, `AllocTask` | **~51 files** (AllocTask) |
| **Error** | `GetError`, `SetErrCode`, `GetErrCode` | **~42 files** |
| **Lifecycle** | `Setup`, `TearDown` | **~33 / ~20 files** |
| **Locking** | `StreamLock`, `StreamSyncLock` | **~34 files** |
| **Model** | `SetModel`, `DelModel`, `Model_` | **~43 files** |
| **Bind** | `GetBindFlag`, `SetBindFlag` | **~34 files** |
| **Abort** | `StreamAbort`, `StreamStop`, `SetAbortStatus` | **~13 / ~11 / ~10 files** |
| **Pending** | `GetPendingNum` | **~15 files** |
| **DFX** | `ShowStmDfxInfo`, `PrintStmDfxAndCheckDevice` | **~5 files** |
| **Capture** | `IsCapturing`, `EnterCapture`, `ExitCapture` | **~17 files** |
| **Failure Mode** | `SetFailMode`, `GetFailureMode` | **~15 files** |
| **Timeline** | `AcquireTimeline`, `ReleaseTimeline` | **~2 files** |
| **Arg Recycle** | `AddArgToRecycleList`, `ProcArgRecycleList` | **~5 files** (inline in recycle paths) |
| **Profiling** | `OnProfDeviceAddr`, `InsertCacheStream` | **~3 files** |
| **Pending List** | `InsertPendingList`, `ExecPendingList` | **~3 files** |

### Blast Radius Summary

| Extraction Target | Blast Radius | Risk |
|-------------------|-------------|------|
| DFX/Profiling → StreamDfxHelper | **LOW** (5 files) | Low |
| Timeline → StreamTimeline | **VERY LOW** (2 files) | Very Low |
| ArgRecycle → StreamArgRecycleManager | **LOW** (5 files) | Low |
| Capture/Graph → StreamCaptureManager | **MEDIUM** (17 files) | Medium |
| Abort/Error → StreamAbortManager | **MEDIUM** (13-42 files) | High (interleaved with sync) |
| Task Management → StreamTaskManager | **HIGH** (51+ files) | Very High |
| Synchronization → StreamSyncManager | **VERY HIGH** (50+ files) | Very High |
| SQ/CQ → StreamSqCqManager | **VERY HIGH** (51+ files) | Very High |

---

## 5. Detailed Phase 3 Plan

### Sub-Phase 3.1: Extract StreamTimeline (SAFEST)

**What moves**:
- Methods: `AcquireTimeline()`, `ReleaseTimeline()`, `GetTimelineValue()`
- Data: `timelineMutex_`, `timelineOffset_`, `timelineAddr_`, `timelineBase_`

**What stays**: Forwarding wrappers on Stream

**Forwarding layer**:
```cpp
rtError_t Stream::AcquireTimeline(uint64_t &base, uint32_t &offset) {
    return timeline_.AcquireTimeline(device_, base, offset);
}
```

**Risk level**: **LOW** — Only 2 external callers, completely self-contained, no virtual overrides

**Estimated LOC moved**: ~80 LOC

**Dependencies**: Needs `device_->Driver_()` and `device_->Id_()`

**Order**: 1st (safest)

---

### Sub-Phase 3.2: Extract StreamDfxHelper

**What moves**:
- Methods: `StarsShowStmDfxInfo()`, `DcShowStmDfxInfo()`, `ShowStmDfxInfo()`, `StarsStmDfxCheck()`, `StmDfxCheck()`, `PrintStmDfxAndCheckDevice()`, `DebugDotPrintForModelStm()`, `DebugJsonPrintForModelStm()`, `TraceEventToJson()`, `AddTaskTag()`, `DelTaskTag()`, `GetTaskTag()`, `FreeOnlineProf()`, `InsertCacheStream()`, `EraseCacheStream()`
- Data: `onProfDeviceAddr_`, `onProfHostRtAddr_`, `onProfHostTsAddr_`, `isDebugRegister_`, `isOverflowSwitchOn_`, `streamGeOpTag_`, `taskIdToTaskTagMap_`, `taskIdToTaskTagMapMutex_`, `syncMdlName_`, `syncMdlId_`

**What stays**: 
- `PrintStmDfxAndCheckDevice()` must remain virtual (DavidStream overrides it)
- Inline getters for `IsDebugRegister`, `IsOverflowEnable` stay as forwarding wrappers

**Forwarding layer**: ~15 thin wrappers

**Risk level**: **LOW-MEDIUM** — Only 5 external callers, but `PrintStmDfxAndCheckDevice` is called during sync loops, so performance matters

**Estimated LOC moved**: ~400 LOC

**Dependencies**: Reads `device_`, `streamId_`, `posToTaskIdMap_`, `taskResMang_`, `flags_`, many task buffers. Needs read access to Stream internals → pass as `const Stream&` or friend.

**Complication**: DavidStream overrides several DFX methods. The helper would need to be polymorphic or accept a strategy.

**Order**: 2nd

---

### Sub-Phase 3.3: Extract StreamArgRecycleManager

**What moves**:
- Methods: `CreateArgRecycleList()`, `DestroyArgRecycleList()`, `AddArgToRecycleList()`, `ProcArgRecycleList()`, `GetNextRecycleArg()`
- Data: `argRecycleList_`, `argRecycleListSize_`, `argRecycleListHead_`, `argRecycleListTail_`, `argRecycleListMutex_`

**What stays**: Virtual wrappers for `AddArgToRecycleList()` and `ProcArgRecycleList()` (DavidStream overrides)

**Forwarding layer**:
```cpp
bool Stream::AddArgToRecycleList(TaskInfo *tsk) {
    return argRecycleManager_.AddArgToRecycleList(tsk);
}
```

**Risk level**: **LOW** — Self-contained ring buffer, ~5 external callers

**Estimated LOC moved**: ~120 LOC

**Dependencies**: `Device_()->ArgLoader_()->Release()` for base; DavidStream uses `argManage_->RecycleDevLoader()`

**Complication**: DavidStream overrides both `AddArgToRecycleList` and `ProcArgRecycleList` with different logic. Options:
1. Make `StreamArgRecycleManager` polymorphic (DavidArgRecycleManager)
2. Accept a recycle callback/strategy

**Order**: 3rd

---

### Sub-Phase 3.4: Extract StreamCaptureManager

**What moves**:
- Methods: `EnterCapture()`, `ExitCapture()`, `ResetCaptureInfo()`, `SingleStreamTerminateCapture()`, `AllocCascadeCaptureStream()`, `UpdateCascadeCaptureStreamInfo()`, `AllocCaptureTask()`, `PackingTaskGroup()`, `UpdateTaskGroupStatus()`, `IsTaskGrouping()`, `IsTaskGroupBreak()`, `SetTaskGroupErrCode()`, `UpdateSnapShotSqe()`, `IsNeedUpdateTask()`, `SubmitMemCpyAsyncTask()`
- Data: `captureStream_`, `captureStatus_`, `captureSqeNum_`, `streamCaptureMode_`, `isOrigCaptureStream_`, `isLastLevelCaptureStream_`, `taskGroup_`, `taskGroupStatus_`, `taskGroupMutex_`, `updateTaskGroup_`, `captureLock_`, `cacheOpInfoSwitch_`, `cacheOpInfoOriginSwitch_`, `beginCaptureThreadId_`

**What stays**: Inline getters/setters as forwarding wrappers, `AllocTask` still needs to check capture status

**Risk level**: **MEDIUM** — 17 external callers, but capture is a well-defined feature boundary. The tricky part is that `AllocTask()` has capture logic interleaved.

**Estimated LOC moved**: ~250 LOC

**Dependencies**: Needs `device_`, `context_`, `Model_()`, `taskResMang_`, `GetSqDepth()`, `streamId_`

**Order**: 4th

---

### Sub-Phase 3.5: Extract StreamAbortManager (RISKY)

**What moves**:
- Methods: `SetAbortStatus()`, `GetAbortStatus()`, `SetBeingAbortedFlag()`, `GetBeingAbortedFlag()`, `TaskKill()`, `TaskAbortByType()`, `QueryAbortStatusByType()`, `RecoverAbortByType()`, `QueryRecoverStatusByType()`, `TaskAbortAndQueryStatus()`, `StreamAbort()`, `StreamStop()`, `StreamRecoverAbort()`, `ModelAbortById()`, `EnterFailureAbort()`, `SetFailMode()`, `StreamTaskClean()`, `ResClear()`, `GetForceRecycleFlag()`
- Data: `abortStatus_`, `isBeingAborted_`, `failureMode_`, `modeMutex`, `modeConfig_`, `isForceRecycle_`

**What stays**: `GetError()`, `ProcessDrvErr()`, `CheckContextStatus()` (too interleaved with sync), `errCode_`, `drvErr_` stay on Stream

**Risk level**: **HIGH** — Abort flows are deeply interleaved with synchronization. `StreamAbort()` calls `CleanSq()`, `ResClear()`, `SqCqUpdate()` — cross-cutting concerns. `EnterFailureAbort()` modifies event task lists. DavidStream overrides `ResClear()`, `StreamRecoverAbort()`, `ModelAbortById()`, `StreamTaskClean()`, `GetAbortStatus()`.

**Estimated LOC moved**: ~500 LOC

**Dependencies**: Deeply coupled to Sync (lock ordering), SQ/CQ (CleanSq, SqCqUpdate), Task Management (ResClear recycles tasks), Error reporting

**Order**: 5th (or skip — see Risk Assessment)

---

### Sub-Phase 3.6: Slim Task Management (VERY RISKY — DEFER)

**What could move**: The internal task ring buffers (`taskPublicBuff_`, `davinciTaskList_`, etc.) could be extracted into a `StreamTaskQueue` helper class.

**Risk level**: **VERY HIGH** — 51+ external callers, 8 virtual overrides, DavidStream completely reimplements this with `TaskResManageDavid`. This is the most tightly coupled cluster.

**Recommendation**: Do NOT extract as a separate class. Instead, refactor internally:
- Convert inline getters/setters to use consistent naming
- Move the ring buffer operations into a small `TaskRingBuffer` utility class (pure data structure, no Stream dependency)
- Keep the Stream-level methods as-is

**Order**: Last (or never in Phase 3)

---

### Sub-Phase 3.7: Synchronization (DO NOT EXTRACT)

**Risk level**: **EXTREME** — 50+ external callers, 11 virtual overrides, deeply interleaved with task management, abort, and SQ/CQ. `Synchronize()` has 3 completely different code paths (stars, disable-thread, event-based).

**Recommendation**: Do NOT extract. The sync methods are the public API of Stream. Extracting them would require every caller to change how they call Stream. Instead:
- Simplify `Synchronize()` by extracting the 3 paths into private helper methods
- Document the lock ordering (streamSyncMutex_ → streamMutex_ → recycleMutex_)

---

## 6. Risk Assessment

### Top 5 Things Most Likely to Go Wrong

1. **Lock ordering violations**: Stream has 7+ mutexes (`streamMutex_`, `streamSyncMutex_`, `recycleMutex_`, `publicTaskMutex_`, `captureLock_`, etc.) with implicit ordering. Moving methods to sub-objects could break lock ordering, causing deadlocks. **Mitigation**: Document all lock dependencies before moving anything.

2. **Virtual override breakage**: DavidStream overrides 39 methods. If extracted component methods no longer match the virtual dispatch path, behavior changes silently. **Mitigation**: Keep virtual methods on Stream as forwarding wrappers; never move virtual dispatch targets out of the class hierarchy.

3. **Performance regression in hot paths**: `StarsAddTaskToStream`, `TryDelRecordedTask`, and `Synchronize` are on the critical path. Adding indirection (delegation to sub-objects) could measurably impact latency. **Mitigation**: Use `inline` and composition-by-value (not pointer), keep hot path methods as thin wrappers.

4. **Data member access patterns**: Many methods access 5-10 different data members across clusters. Extracting a cluster means either passing lots of parameters, making the sub-object a friend, or giving it raw pointer access to Stream internals. All options have downsides. **Mitigation**: Sub-objects should take a `Stream&` reference and declare precise access needs.

5. **Regression in abort/error paths**: Abort flows are the least tested (they're emergency paths). They also cross-cut every cluster. A subtle regression here could cause production hangs or resource leaks. **Mitigation**: Don't extract abort as a separate sub-phase; improve it through internal reorganization.

### Safest Extraction First
**StreamTimeline** — 2 callers, 3 methods, 4 data members, no virtual overrides, no DavidStream involvement, completely self-contained.

### Most Dangerous Extraction
**Synchronization** — touching this breaks everything. 50+ callers, 11 virtual overrides, 3 completely different code paths, complex lock ordering, performance-critical. **DO NOT EXTRACT.**

### Should Any Extractions Be Skipped?
- **Skip: Synchronization extraction** — too risky, too central
- **Skip: SQ/CQ extraction** — too many callers (51+), deeply coupled to sync and task management
- **Skip: Task Management extraction** as a separate class — too many virtual overrides; use internal refactoring instead
- **Consider skipping: Abort extraction** — deeply cross-cutting, hard to isolate

### Minimum Viable Phase 3
If we can only do part of it:

1. **Extract StreamTimeline** (~80 LOC moved, ~1 day) — proves the pattern works
2. **Extract StreamDfxHelper** (~400 LOC moved, ~2-3 days) — meaningful LOC reduction
3. **Extract StreamArgRecycleManager** (~120 LOC moved, ~1 day) — clean boundary

**Total minimum viable**: ~600 LOC moved from Stream, reducing stream.cc from 4,686 to ~4,086 LOC. This is a **13% reduction** — modest but safe.

If more ambitious:
4. **Extract StreamCaptureManager** (~250 LOC moved, ~2-3 days) — raises total to ~850 LOC moved (18% reduction)

---

## 7. Recommendation

### Should Phase 3 proceed as planned?

**NO — not as a single phase.** The original vision of "slim down Stream by extracting responsibilities into composable components" is sound in principle, but executing it as one phase is too risky. Stream has:
- 66 virtual methods with 39 overrides in DavidStream alone
- 105+ data members with complex cross-cluster dependencies  
- 7+ mutexes with implicit ordering
- 50+ external callers for core methods

### Recommended approach: Split into 4 sub-phases with gates

**Sub-Phase 3A** (LOW RISK, ~1 week):
- Extract StreamTimeline
- Extract StreamArgRecycleManager
- Internal cleanup: consolidate inline getters, fix naming inconsistencies
- **Gate**: Run full test suite, benchmark task submission latency

**Sub-Phase 3B** (LOW-MEDIUM RISK, ~2 weeks):
- Extract StreamDfxHelper (with polymorphic DavidStreamDfxHelper)
- Extract StreamCaptureManager
- **Gate**: Run full test suite, regression test capture/graph flows

**Sub-Phase 3C** (MEDIUM RISK, ~2 weeks):
- Internal refactoring of task management: extract `TaskRingBuffer` utility class
- Internal refactoring of Synchronize: split 3 paths into named helper methods
- Document lock ordering formally in header comment
- **Gate**: Run full test suite, stress test concurrent streams

**Sub-Phase 3D** (HIGH RISK, ~3 weeks, OPTIONAL):
- Evaluate abort/error extraction based on 3A-3C experience
- Only proceed if 3A-3C went smoothly
- Consider making `TaskResManage` properly polymorphic to eliminate DavidStream overrides

### Expected outcome after all sub-phases:
- Stream.cc reduced from 4,686 to ~3,500 LOC (~25% reduction)
- Stream.hpp reduced from 1,524 to ~1,200 LOC (~21% reduction)  
- 4 new focused classes: StreamTimeline, StreamDfxHelper, StreamArgRecycleManager, StreamCaptureManager
- Better separation of concerns without breaking the public API
- Foundation for eventually making DavidStream cleaner (fewer overrides needed)

### What NOT to do:
- Don't extract Synchronization — it IS the core of Stream
- Don't extract SQ/CQ management — too many callers, too coupled  
- Don't try to replace inheritance with composition for DavidStream in Phase 3 — that's Phase 4+ territory
- Don't change any public API signatures — all extractions must preserve the existing method signatures as forwarding wrappers
