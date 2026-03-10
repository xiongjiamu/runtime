# M2 Phase 1B/1C: David Boundary Audit + Override Strategy Analysis

**Date:** 2026-02-03  
**Author:** claude_coder (OpenClaw)

---

## Part 1: David Data Boundary Audit (Phase 1B)

### DavidStream's Own Data Members

| Member | Type | Purpose |
|---|---|---|
| `sqAddr_` | `uint64_t` | SQ address (shadows Stream's `sqAddr_` — different scope) |
| `cntNotifyInfoLock_` | `std::mutex` | Protects counting notify state |
| `cntNotifyId_` | `uint32_t` | David-specific counting notify ID |
| `recordVersion_` | `Atomic<uint32_t>` | Record versioning for David |
| `publicQueueHead_` | `uint32_t` | David's own public queue head tracking |
| `publicQueueTail_` | `uint32_t` | David's own public queue tail tracking |
| `argManage_` | `DavidArgManage*` | David-specific arg pool manager |
| `isHasArgPool_` | `bool` | Whether arg pool exists |
| `latestConcernedTaskId` | `Atomic<uint16_t>` | **Duplicates** base Stream's identically-named member |

### Stream Base Members Used by DavidStream (Most Referenced)

| Member | Refs in david.cc | Also Used by base stream.cc? | David-Only? |
|---|---|---|---|
| `device_` | 81 | Yes (everywhere) | No — shared |
| `streamId_` | 51 | Yes (everywhere) | No — shared |
| `taskResMang_` | 40 | Yes (many) | No — shared |
| `sqId_` | 21 | Yes (many) | No — shared |
| `taskPublicBuff_` | 12 | Yes (25 refs) | No — shared |
| `taskPublicBuffSize_` | 11 | Yes (27 refs) | No — shared |
| `flags_` | 10 | Yes (many) | No — shared |
| `abortStatus_` | 2 | Yes (7 refs) | No — shared |
| `publicTaskMutex_` | 3 | Yes (6 refs) | No — shared |
| `pendingNum_` | 1 | Yes (many) | No — shared |

### Key Finding: No David-Only Members on Stream Base

Every Stream protected/public member that DavidStream accesses is **also used by base Stream**. The public task buffer (`taskPublicBuff_`, `publicTaskMutex_`) is shared infrastructure — Stars uses it too with different head/tail semantics.

The only David-specific data is in DavidStream's own private section (8 members). This is already clean — no cleanup needed.

### Duplicate Member Issue

`DavidStream::latestConcernedTaskId` (Atomic<uint16_t>) shadows `Stream::latestConcernedTaskId` (also Atomic<uint16_t>, public). This is a bug/tech debt — DavidStream's member hides the base's. Needs investigation: are they supposed to be the same? If so, DavidStream should just use the base's.

### The Dual Tracking Problem (Root Cause of Override Existence)

Stream tracks task state with TWO parallel systems:

**System 1: Stream Atomic Members (Stars/DC)**
```
Stream::taskPosHead_      (Atomic<uint32_t>) — SQ position head
Stream::taskPosTail_      (Atomic<uint32_t>) — SQ position tail
Stream::pendingNum_       (Atomic<uint32_t>) — pending task count
Stream::taskPersistentTail_ (Atomic<uint32_t>) — persistent tail for bind streams
Stream::posToTaskIdMap_   (uint16_t[]) — maps SQ position → task ID
```

**System 2: TaskResManageDavid Members (David/Xpu)**
```
TaskResManageDavid::taskResAHead_ (Atomic<uint16_t>) — resource pool head
TaskResManageDavid::taskResATail_ (Atomic<uint16_t>) — resource pool tail
TaskResManageDavid::GetPendingNum() — computed from head/tail
TaskResManageDavid::GetTaskInfo(pos) — direct TaskInfo* by position
```

DavidStream overrides exist because **base Stream methods read System 1, but David needs System 2**. The overrides redirect each method to the correct system.

**Unification approach options:**
1. **Converge on TaskResManage** — make Stars also track via TaskResManage, eliminate Stream Atomics
2. **Converge on Stream Atomics** — make David's TaskResManage update Stream's Atomics
3. **Runtime branch** — base methods check which system to use (`if (isDavid_) ... else ...`)
4. **Accept inheritance** — keep overrides, focus on other improvements

---

## Part 2: Override Strategy Analysis (Phase 1C)

### Strategy Legend
- **🔴 KEEP** — Override must stay. Fundamentally different logic.
- **🟡 RUNTIME-BRANCH** — Could merge with `if (isDavid)` check in base. Tradeoff: adds branching.
- **🟢 HOOK/CALLBACK** — Base defines a hook point. David provides implementation.
- **🔵 DELEGATE** — Route through polymorphic TaskResManage. Already done for data access; may work for some logic.
- **⚪ TRIVIAL** — Override is thin wrapper, could be inlined into base with minor change.

### All 39 Overrides (38 methods + destructor)

#### Category A: Position/Pending Tracking (9 overrides)
*Root cause: dual tracking system*

| # | Override | LOC | Strategy | Notes |
|---|----------|-----|----------|-------|
| 1 | `GetTaskPosHead()` | 4 | 🟡 RUNTIME-BRANCH | Could: `return taskResMang_ ? taskResMang_->GetTaskPosHead() : taskPosHead_` but changes Stars hot path |
| 2 | `GetTaskPosTail()` | 4 | 🟡 RUNTIME-BRANCH | Same pattern as above |
| 3 | `GetCurSqPos()` | 3 | 🟡 RUNTIME-BRANCH | Returns tail position from different source |
| 4 | `GetDelayRecycleTaskSqeNum()` | 5 | 🟡 RUNTIME-BRANCH | Returns tail position for delay recycle |
| 5 | `GetPendingNum()` | 5 | 🟡 RUNTIME-BRANCH | `pendingNum_` (Atomic) vs `taskResMang_->GetPendingNum()` (computed) |
| 6 | `GetTaskIdByPos()` | 8 | 🔴 KEEP | Completely different: `posToTaskIdMap_[]` vs `taskResMang_->GetTaskInfo(pos)->id` |
| 7 | `IsWaitFinish()` | 11 | 🔴 KEEP | Completely different logic: ID comparison vs circular buffer check |
| 8 | `IsTaskExcuted()` | 2 | 🔵 DELEGATE | Just calls `IsWaitFinish()` — follows whatever IsWaitFinish does |
| 9 | `StarsGetMaxTryCount()` | 12 | 🔴 KEEP | Different logic branches, different constants |

**Verdict:** 5 could merge with runtime branch (🟡), but it adds `if` to every call on the Stars hot path (~2ns branch prediction cost per call, ~10ns total for 5 methods per sync cycle). Probably acceptable but needs benchmarking.

#### Category B: Sync/Wait Logic (4 overrides)
*Root cause: different completion detection*

| # | Override | LOC | Strategy | Notes |
|---|----------|-----|----------|-------|
| 10 | `SynchronizeDelayTime()` | 20 | 🔴 KEEP | Completely different logic (pool-based vs ID-based) |
| 11 | `QueryWaitTask()` | 30 | 🔴 KEEP | Different SQ head comparison |
| 12 | `JudgeTaskFinish()` | 30 | 🔴 KEEP | SQ head/tail comparison with David semantics |
| 13 | `JudgeHeadTailPos()` | 15 | 🔵 DELEGATE | **CORRECTION:** Delegates to `JudgeTaskFinish()` — same pattern as `IsTaskExcuted→IsWaitFinish`. Follows whatever JudgeTaskFinish does. |

**Verdict:** 3 KEEP (core sync with genuinely different algorithms). JudgeHeadTailPos is a DELEGATE (follows JudgeTaskFinish).

#### Category C: Lifecycle (4 overrides + destructor)
*Root cause: different HW setup/teardown*

| # | Override | LOC | Strategy | Notes |
|---|----------|-----|----------|-------|
| 14 | `~DavidStream()` | 70 | 🔴 KEEP | Unmaps SQ VA, frees cntNotify, releases argManage |
| 15 | `Setup()` | 8 | 🔴 KEEP | Calls David-specific SetupByFlagAndCheck |
| 16 | `SetupByFlagAndCheck()` | 60 | *(not an override)* | **CORRECTION:** This is a DavidStream-only virtual method (no `override` keyword, not on Stream base). Called by Setup(). Not counted in the 39 overrides — it's David-specific implementation detail. |
| 17 | `TearDown()` | 50 | 🔴 KEEP | SubmitMaintenanceTask, different recycle loop |
| 18 | `CreateStreamTaskRes()` | 15 | 🟢 HOOK | Factory method — could be a creation hook |

**Verdict:** Lifecycle is inherently platform-specific. Keep all except CreateStreamTaskRes which is a factory pattern.

#### Category D: Task Management (5 overrides)
*Root cause: different task tracking + public queue*

| # | Override | LOC | Strategy | Notes |
|---|----------|-----|----------|-------|
| 19 | `AddTaskToList()` | 15 | 🔴 KEEP | Only adds tasks with needPostProc, uses own queue |
| 20 | `StarsAddTaskToStream()` | 25 | 🔴 KEEP | Different task tracking, model kernel ID |
| 21 | `StarsGetPublicTaskHead()` | 40 | 🔴 KEEP | Uses David's publicQueueHead_/Tail_ |
| 22 | `DavidUpdatePublicQueue()` | 15 | 🔴 KEEP | Manages publicQueueHead_ advancement |
| 23 | `ResClear()` | 40 | 🔴 KEEP | Uses TaskResManageDavid in recycle loop |

**Verdict:** All KEEP. Task management is where David's position-based model diverges most.

#### Category E: Abort/Recovery (5 overrides)
*Root cause: David has richer abort/recovery*

| # | Override | LOC | Strategy | Notes |
|---|----------|-----|----------|-------|
| 24 | `StreamRecoverAbort()` | 40 | 🟢 HOOK | Base is empty stub. David adds real recovery. |
| 25 | `ModelAbortById()` | 45 | 🟢 HOOK | Base is empty stub. David adds model-specific abort. |
| 26 | `StreamTaskClean()` | 20 | 🟢 HOOK | Base has different impl. David adds SQ head/tail reset. |
| 27 | `GetAbortStatus()` | 2 | ⚪ REDUNDANT | **CORRECTION:** Both base and David are identical: `return abortStatus_`. Override can be deleted outright. |
| 28 | `GetLastTaskIdFromRtsq()` | 2 | ⚪ TRIVIAL | David returns RT_ERROR_NONE (no-op). Base does SQ read. |

**Verdict:** 3 can become hooks (🟢), 2 are trivial (⚪).

#### Category F: DFX/Display (5 overrides)
*Root cause: David-specific diagnostics*

| # | Override | LOC | Strategy | Notes |
|---|----------|-----|----------|-------|
| 29 | `StarsShowStmDfxInfo()` | 5 | 🔵 DELEGATE | Calls `taskResMang_->ShowDfxInfo()` — already polymorphic |
| 30 | `StarsShowPublicQueueDfxInfo()` | 25 | 🔴 KEEP | Iterates David's publicQueueHead_/Tail_ |
| 31 | `DebugDotPrintForModelStm()` | 50 | 🔴 KEEP | Iterates TaskResManageDavid task list |
| 32 | `PrintStmDfxAndCheckDevice()` | 12 | 🔵 DELEGATE | **CORRECTION:** Base calls `ShowStmDfxInfo()`/`StmDfxCheck()`, David calls `StarsShowStmDfxInfo()`/`StarsStmDfxCheck()`. Structure is identical — difference is which DFX helper is called. Virtual dispatch through DFX helpers, not a runtime branch. |
| 33 | `SubmitRecordTask()` | 5 | 🟢 HOOK | **CORRECTION:** Base is 20+ LOC (creates TaskInfo, ProcRecordTask, SubmitTask, error handling). David is 5 LOC (delegates to `ProcStreamRecordTask()`). Completely different implementations — not a simple branch. David's version is a platform-specific hook. |

**Verdict:** Mixed. 1 already delegates (🔵), 2 KEEP, 1 HOOK (SubmitRecordTask — completely different impl, not a branch), 1 could branch.

#### Category G: Arg Management (3 overrides)
*Root cause: David has its own arg pool manager*

| # | Override | LOC | Strategy | Notes |
|---|----------|-----|----------|-------|
| 34 | `AddArgToRecycleList()` | 30 | 🔴 KEEP | Handles FUSION_KERNEL additionally |
| 35 | `ProcArgRecycleList()` | 10 | 🔴 KEEP | Uses argManage_->RecycleDevLoader() |
| 36 | `IsSeparateSendAndRecycle()` | 6 | 🟡 RUNTIME-BRANCH | Adds !IsSoftwareSqEnable + AICPU check |

**Verdict:** 2 KEEP, 1 could branch.

#### Category H: Counting Notify (3 overrides)
*David-specific feature, base is stub/no-op*

| # | Override | LOC | Strategy | Notes |
|---|----------|-----|----------|-------|
| 37 | `IsCntNotifyReachThreshold()` | 5 | 🟢 HOOK | Base returns false. David checks threshold. |
| 38 | `ApplyCntNotifyId()` | 15 | 🟢 HOOK | Base returns error. David allocates notify ID. |
| 39 | `ApplyCntValue()` / `GetCntNotifyId()` | 5+5 | 🟢 HOOK | Base returns error/no-op. David has real impl. |

**Verdict:** All hooks (🟢). This is a David-only feature.

---

## Part 3: Summary & Strategy Recommendation

### Override Breakdown by Strategy (REVISED after code verification)

| Strategy | Count | Overrides |
|---|---|---|
| 🔴 KEEP (fundamentally different) | 18 | GetTaskIdByPos, IsWaitFinish, StarsGetMaxTryCount, SynchronizeDelayTime, QueryWaitTask, JudgeTaskFinish, ~DavidStream, Setup, TearDown, AddTaskToList, StarsAddTaskToStream, StarsGetPublicTaskHead, DavidUpdatePublicQueue, ResClear, AddArgToRecycleList, ProcArgRecycleList, StarsShowPublicQueueDfxInfo, DebugDotPrintForModelStm |
| 🟡 RUNTIME-BRANCH (mergeable with if-check) | 6 | GetTaskPosHead, GetTaskPosTail, GetCurSqPos, GetDelayRecycleTaskSqeNum, GetPendingNum, IsSeparateSendAndRecycle |
| 🟢 HOOK/CALLBACK (base provides extension point) | 9 | CreateStreamTaskRes, StreamRecoverAbort, ModelAbortById, StreamTaskClean, SubmitRecordTask, IsCntNotifyReachThreshold, ApplyCntNotifyId, ApplyCntValue, GetCntNotifyId |
| 🔵 DELEGATE (already works through polymorphism) | 4 | IsTaskExcuted, StarsShowStmDfxInfo, JudgeHeadTailPos, PrintStmDfxAndCheckDevice |
| ⚪ TRIVIAL/REDUNDANT (delete or inline) | 2 | GetAbortStatus (identical — just delete), GetLastTaskIdFromRtsq |

#### Corrections Applied (Feb 3 code verification)
1. **GetAbortStatus:** Was "⚪ TRIVIAL (base locks mutex)". Actually both base and David are identical: `return abortStatus_`. Redundant override — delete.
2. **JudgeHeadTailPos:** Was "🔴 KEEP". Actually delegates to JudgeTaskFinish() — same pattern as IsTaskExcuted→IsWaitFinish. Reclassified 🔵 DELEGATE.
3. **SubmitRecordTask:** Was "🟡 RUNTIME-BRANCH". Actually base is 20+ LOC, David is 5 LOC with completely different impl. Not a branch — reclassified 🟢 HOOK.
4. **PrintStmDfxAndCheckDevice:** Was "🟡 RUNTIME-BRANCH". Actually base and David have identical structure, just call different DFX helpers. Reclassified 🔵 DELEGATE.
5. **KEEP count:** Was listed as 19 but enumerated 20 names. Now correctly 18 after JudgeHeadTailPos reclassification.

#### Key Insight: SQ Head/Tail Algorithm Duplication
`Stream::JudgeHeadTailPos()` and `DavidStream::JudgeTaskFinish()` implement the **exact same** SQ head/tail comparison algorithm — only the data source differs (`taskPosTail_.Value()` vs `taskResMang_->GetTaskPosTail()`). Same pattern in `DavidStream::QueryWaitTask()`. If `GetTaskPosTail()` were routed through TaskResManage polymorphism, these could share a single base implementation. This could further reduce KEEP by 2-3.

### Realistic Elimination Path (REVISED)

**Easy wins (15 overrides):** 🟢 HOOK (9) + 🔵 DELEGATE (4) + ⚪ TRIVIAL/REDUNDANT (2)  
These can be eliminated with hooks, minor base changes, deletion, or are already working through polymorphism. → 39 → 25

**Moderate effort (6 overrides):** 🟡 RUNTIME-BRANCH  
Requires adding `if (isDavidMode())` checks to base Stream. Tradeoff: cleaner class hierarchy vs branching in base methods. ~2ns per branch. → 25 → 19

**Further reduction via SQ algorithm unification (2-3 overrides):** If `GetTaskPosTail()` is routed through TaskResManage, JudgeTaskFinish and QueryWaitTask can share base implementations. → 19 → ~16-17

**Hard core (16-18 overrides):** 🔴 KEEP  
These have genuinely different algorithms. Options for later phases:
1. **StreamPlatformOps strategy** — extract to a vtable object (same virtual dispatch cost as today)
2. **Accept as feature-based APIs** — optional methods on Stream that David activates (lifecycle, counting notify, public queue management)
3. **Leave as inheritance** — a thinner, well-documented DavidStream is acceptable

### Recommended Approach: Pragmatic Reduction + Feature-Based APIs

**Guiding principle (from Luke):** Zero overrides is ideal but not at the cost of adding useless APIs to Stream that only David uses. We accept **optional/feature-based APIs** on Stream when there's no better option, but limit blast radius.

**Phase 2A:** Eliminate the 14 easy wins (hooks + delegates + trivials + redundant) → 39 → 25
**Phase 2B:** Merge the 6 runtime-branch candidates → 25 → 19
**Phase 2B.5 (optional):** SQ algorithm unification → 19 → ~16-17
**Phase 2C:** Evaluate remaining ~17-19. Categorize into:
- **Lifecycle** (~4): Setup/TearDown/destructor — inherently platform-specific, best as StreamPlatformOps or feature-based hooks
- **Task management** (~5): AddTaskToList, StarsAddTaskToStream, etc. — coupled to David's public queue. Accept as platform difference.
- **Arg management** (~2): Different recycling paths. Accept or merge with conditionals.
- **DFX** (~2): Display-only, low priority.
- **Sync** (~3-5): Core algorithms that differ. Accept as platform difference unless SQ unification is done.

**The real value of M2 is:**
- ✅ Zero dynamic_casts (done)
- Reducing DavidStream to only genuinely-different overrides (39→17-19)
- Making remaining overrides well-documented and categorized by purpose
- Clear seams for future StreamPlatformOps extraction if desired
- Activating the unified submit pipeline (Phase 3)
