# Captain's Log — Milestone 1: Queue Strategy Pattern

## Session: 2026-02-05 (Initial Planning)

### Context Recovery
- Fresh production repo: `~/runtime_02052026`
- Previous experimental repo: `~/runtime-dev_01202026_stream_consolidation`
- Learned lessons from experimental repo's lost behaviors during refactoring

### Work Completed

1. **Created Planning Documents**
   - `MASTER_PLAN.md` — Project vision, milestone roadmap
   - `milestone1_queue_strategy/README.md` — Milestone goals
   - `phase1_introduction/plan.md` — Detailed 4-phase execution plan
   - `phase1_introduction/findings.md` — Source code analysis
   - `phase1_introduction/progress.md` — Execution checklist

2. **Fact-Checked All Claims Against Production Code**
   - Verified Stream::AddTaskToList routing logic
   - Verified DavidStream::AddTaskToList postproc-only filtering
   - Verified StarsGetPublicTaskHead comparison algorithms
   - Verified TASK_ID_GT macro semantics
   - Discovered XpuStream has identical queue behavior to DavidStream

3. **Corrected Errors in Initial Analysis**
   - Fixed lock handling: Lock acquired INSIDE methods, not by caller
   - Fixed id==pos explanation: Explicit assignment at task_david.cc:304
   - Updated interface design to pass mutex reference at Initialize

4. **Established Critical Principle**
   - **ZERO BEHAVIORAL CHANGE** — documented in all 6 planning files
   - Strategy must preserve exact behavior, not "improve" it

### Key Findings

1. **XpuStream = DavidStream for queue purposes**
   - Same postproc-only filtering
   - Same three-way taskResTail comparison
   - Same RT_ERROR_INVALID_VALUE on equality
   - Same publicQueueHead_/Tail_ shadowing
   - Both can share RingBufferTaskQueueStrategy

2. **David id==pos is explicit assignment**
   - `submitTask->id = pos;` at task_david.cc:304
   - Not inference or pool design — literal assignment

3. **Lock is acquired inside methods**
   - Strategy needs mutex reference passed at Initialize
   - Strategy acquires lock inside Enqueue/GetHead (preserves current behavior)

### Baseline Check Status

- **Status**: COMPLETED
- **Build**: Per-target builds (`cmake --build . --target <target> -j8`). Full `bash tests/build_ut.sh -u` fails due to pre-existing build errors in slog/msprof.
- **Runtime UT result**: 15 binaries pass cleanly (1,616 tests), 2 timeout, 1 crash, 1 test failure — all pre-existing
- **Timeout**: 120s per test binary
- **Details**: See `pre_existing_failed_ut.md`

### Baseline Issues Found

1. **Full build (`bash tests/build_ut.sh -u`) fails**: slog_ut (boost include), msprof_ut (missing `#include <string>`), adump (dependency). These are infrastructure issues unrelated to runtime.
2. **runtime_utest**: 873 tests, hangs at test #10 (`StreamTest.stream_tearDown_fail`) — known issue
3. **runtime_utest_api_normal**: 80 tests, hangs at test #77 (`EngineTestWithDisableThread`) — thread sync issue
4. **runtime_utest_task_david**: 211 tests, segfaults at test #132 (`DavidStreamTest.ResClear_02`) — driver mock issue
5. **runtime_utest_camodel**: 1 test failure (`DeviceTest.Eventid_FreeEventIdFromDrv`) — device event ID issue
6. **.claude/CLAUDE claimed 6,895 tests** — actual buildable test count is ~2,960 across all modules. The 6,895 figure may be stale or include CI-only tests.

---

## Session: 2026-02-05 (Phase 1A Implementation)

### Work Completed

1. **Phase 1A: Interface + StandardTaskQueueStrategy**
   - Created `src/runtime/feature/src/stream/task_queue_strategy.hpp` — ITaskQueueStrategy interface
     - Lightweight header: only `<cstdint>` and `<mutex>` includes
     - Uses `int32_t` return types to avoid heavy `runtime/base.h` include chain
     - Forward declaration: `struct tagTaskInfoStru; typedef struct tagTaskInfoStru TaskInfo;`
       (matches C-style typedef in `task_info.hpp`)
     - `SetTaskResTail()` virtual with default no-op for Standard strategy
   - Created `src/runtime/feature/src/stream/standard_task_queue_strategy.hpp` — Stars queue extraction
     - Header-only implementation
     - Enqueue: all tasks, stores task->id, lock inside, RT_ERROR_STREAM_FULL on full
     - GetHead: TASK_ID_GT comparison, lock inside, RT_ERROR_STREAM_INVALID / RT_ERROR_STREAM_EMPTY
     - PopHead: caller must hold mutex
     - Line-by-line extraction from Stream::AddTaskToList (stream.cc:1926-1932) and
       Stream::StarsGetPublicTaskHead (stream.cc:3199-3217)

2. **Unit Tests Created**
   - `tests/ut/runtime/runtime/test/rt_utest_task_queue_strategy.cc` — 12 tests:
     - EmptyQueueReturnsEmpty
     - EnqueueAndGetHead
     - EnqueueMultipleAndDequeueInOrder
     - FullQueueReturnsStreamFull
     - DequeueFreesSpaceForNewEnqueue
     - GetHeadReturnsInvalidWhenTaskIdGtTailTaskId
     - GetHeadSucceedsWhenTaskIdEqualsTailTaskId
     - WrapAroundTaskIdGtCheck (id=5 vs tailTaskId=65530)
     - WrapAroundTaskIdReady (id=65530 vs tailTaskId=5)
     - CircularBufferWrapsAround (3 rounds of fill/drain)
     - StoresTaskIdInBuffer
     - DumpStateDoesNotCrash
   - All 12 tests PASS

3. **CMakeLists.txt Updated**
   - Added `runtime_utest_task_queue_strategy` target
   - Minimal link: `runtime_ut_stub_static_lib` + `rt_log.cc` only (no full runtime needed)
   - Uses `GTest::gtest_main` from `runtime_utest_intf_pub` for main()
   - Added to RUNTIME_TARGET list

4. **Regression Verified**
   - 17 runtime binaries: 2,095 pass, 1 flaky fail (matches baseline)
   - Flaky: `ApiEventNotifyTest.rtsEventTest` in runtime_utest_api_others (pre-existing)
   - 12 new strategy tests: all PASS

### Issues Encountered

1. **Forward declaration conflict**: `struct TaskInfo;` conflicted with `typedef struct tagTaskInfoStru {} TaskInfo;`
   - Fix: Changed to `struct tagTaskInfoStru; typedef struct tagTaskInfoStru TaskInfo;`
2. **Linker errors with full runtime**: `runtimeut_src_static_lib` has unresolved David/Xpu symbols
   - Fix: Stripped to minimal link (stubs + rt_log.cc only)
3. **Test bug in CircularBufferWrapsAround**: Used `0xFFFF` as tailTaskId which triggers TASK_ID_GT wrap-around
   - Fix: Changed to `100U` which is always ahead of test task IDs (0-26)

### Key Decisions

1. **Lightweight test binary**: No need for full runtime, driver mocks, or rtSetDevice setup.
   Strategy is header-only — test only needs logging stubs.
2. **Forward declaration matches C-style typedef**: Required `struct tagTaskInfoStru;` not `struct TaskInfo;`

### Next Steps

1. Commit Phase 1A
2. Begin Phase 1B: RingBufferTaskQueueStrategy (David/Xpu extraction)

---

## Session: 2026-02-05 (Phase 1B Implementation)

### Work Completed

1. **Phase 1B: RingBufferTaskQueueStrategy**
   - Created `src/runtime/feature/src/stream/ringbuffer_task_queue_strategy.hpp`
     - Header-only, extracted from DavidStream::AddTaskToList (stream_david.cc:442-458)
       and DavidStream::StarsGetPublicTaskHead (stream_david.cc:540-583)
     - Postproc-only filtering: only enqueues tasks with `needPostProc == true`
     - Three-way comparison in GetHead using `taskResTail_`:
       - Scenario 1 (tailTaskId < taskResTail): position range check
       - Scenario 2 (tailTaskId > taskResTail): wrap-around range check
       - Scenario 3 (tailTaskId == taskResTail): returns RT_ERROR_INVALID_VALUE
     - SetTaskResTail() updates comparison value (called by recycler before GetHead)
     - INFO-level logging on successful enqueue (matches DavidStream original)
     - ERROR-level logging on equality guard (matches DavidStream original)

2. **14 RingBuffer Unit Tests Added**
   - SkipsTaskWithoutNeedPostProc, EnqueuesTaskWithNeedPostProc
   - Scenario1_TaskReadyWhenTailGEPos, Scenario1_TaskReadyWhenPosGtResTail, Scenario1_TaskNotReady
   - Scenario2_TaskReadyWhenPosInRange, Scenario2_TaskNotReadyBelowResTail, Scenario2_TaskNotReadyAboveTail
   - Scenario3_EqualityReturnsInvalidValue
   - FullQueueReturnsStreamFull, CircularBufferWrapsAround, DumpStateDoesNotCrash, SetTaskResTailUpdatesState
   - Total: 26 tests (12 Standard + 14 RingBuffer), all PASS

3. **Regression Verified**
   - 17 runtime binaries: 2,096 pass, 0 fail (all binaries clean this run)

### Key Decisions

1. **needPostProc check**: Uses `task->needPostProc != 1U` to match the original `tsk->needPostProc == true`
   (needPostProc is a 1-bit field, so `true` == `1U`)
2. **Log levels match original**: INFO on enqueue success, ERROR on equality guard, DEBUG elsewhere
3. **buffer_[head_] not buffer_[head_ % size_]**: Matches DavidStream original which uses
   `taskPublicBuff_[publicQueueHead_]` without modular arithmetic (head_ is already modded in PopHead)

### Next Steps

1. Commit Phase 1B
2. Begin Phase 1C: Factory + Stream integration

### Risks Identified

| Risk | Mitigation |
|------|------------|
| Lost postproc-only filter | RingBufferStrategy explicitly checks needPostProc |
| Lost taskResTail guard | Preserve three-way comparison with RT_ERROR_INVALID_VALUE |
| Lock semantics change | Pass mutex reference, acquire lock inside strategy |
| XpuStream forgotten | Updated success criteria to include XpuStream |

---

## Session: 2026-02-05 (Phase 1C Implementation)

### Work Completed

1. **Phase 1C: Factory + Stream Integration**
   - Created `src/runtime/feature/src/stream/task_queue_strategy_factory.hpp`
     - `QueueStrategyType` enum: STANDARD, RING_BUFFER
     - `CreateQueueStrategy()` factory function
   - Modified `src/runtime/feature/src/stream/stream.hpp`
     - Added `#include <memory>`, `#include "task_queue_strategy.hpp"`
     - Added `std::unique_ptr<ITaskQueueStrategy> queueStrategy_` member (protected)
   - Modified `src/runtime/feature/src/stream/stream.cc`
     - Added `#include "task_queue_strategy_factory.hpp"`
     - Strategy init in Setup(): `CreateQueueStrategy(QueueStrategyType::STANDARD)` + Initialize
     - Replaced AddTaskToList public queue else-branch with `queueStrategy_->Enqueue()`
     - Replaced StarsGetPublicTaskHead non-bind path with `queueStrategy_->GetHead()`
   - Modified `src/runtime/feature/src/stream/stream_david.cc`
     - Added `#include "task_queue_strategy_factory.hpp"`
     - Strategy init in SetupByFlagAndCheck(): `CreateQueueStrategy(QueueStrategyType::RING_BUFFER)` + Initialize
     - DavidStream::AddTaskToList and StarsGetPublicTaskHead NOT replaced (deferred to Phase 1D)

2. **Critical Bug Found and Fixed: Index Divergence**
   - **Problem**: Strategy had internal `head_`/`tail_` members. But 32+ other methods
     (TryDelRecordedTask, StarsGetDelTaskId, GetRecycleTaskHeadId, ResetStreamConstruct, etc.)
     directly read/write `Stream::taskHead_`/`taskTail_`. If the strategy advances its internal
     indices but the Stream's fields stay stale, all those methods break.
   - **Solution**: Changed `ITaskQueueStrategy::Initialize()` signature to accept
     `uint32_t &head, uint32_t &tail`. Strategy stores these as pointers and operates
     on the caller's actual index fields. No internal copies.
   - **Result**: One set of indices. Strategy and non-strategy code paths all see consistent state.
   - Files changed: `task_queue_strategy.hpp`, `standard_task_queue_strategy.hpp`,
     `ringbuffer_task_queue_strategy.hpp`, `stream.cc`, `stream_david.cc`,
     `rt_utest_task_queue_strategy.cc` (tests provide external head/tail vars)

3. **Regression Verified**
   - 21 binaries: 17 pass, 4 pre-existing failures (same failures as baseline)
   - 2,200 tests passed
   - 26 strategy tests: all PASS

### Key Decisions

1. **External head/tail pointers**: Strategy does NOT own indices — it uses pointers to the
   Stream's actual fields. This is the safest approach for incremental integration because
   non-strategy code paths (which still access taskHead_/taskTail_ directly) always see
   consistent values.
2. **DavidStream deferred to Phase 1D**: DavidUpdatePublicQueue does unconditional peek+pop
   (not the three-way comparison). Replacing DavidStream's AddTaskToList/StarsGetPublicTaskHead
   alone would require DavidUpdatePublicQueue to also use the strategy, which needs a different
   API (PeekHead + PopHead without the comparison logic). Better to handle as a unit in Phase 1D.
3. **DavidStream strategy init kept**: Even though David methods aren't replaced yet, the
   strategy object is created and initialized (pointing to publicQueueHead_/publicQueueTail_).
   This establishes the plumbing for Phase 1D without any behavioral impact.

### Issues Encountered

1. **Index divergence (critical)**: Strategy's internal head_/tail_ would diverge from
   Stream::taskHead_/taskTail_ since 32+ other accesses exist in non-replaced methods.
   - Fix: External pointer-based approach — single source of truth for indices
2. **DavidStream revert**: Initially replaced David's AddTaskToList/StarsGetPublicTaskHead,
   then discovered DavidUpdatePublicQueue would diverge. Reverted David method changes,
   keeping only strategy initialization.

### Risks Identified

| Risk | Mitigation |
|------|------------|
| Pointer lifetime | Strategy is unique_ptr member of Stream; head/tail are Stream members — same lifetime |
| Null pointer deref | Initialize is called immediately after creation in Setup(); tests verify correct behavior |
| David unused strategy | Strategy object exists but is unused until Phase 1D — no behavioral impact |

### Next Steps

1. Commit Phase 1C
2. Begin Phase 1D: David/Xpu stream integration
   - Need new strategy API for DavidUpdatePublicQueue (PeekHead without comparison)
   - Replace DavidStream::AddTaskToList, StarsGetPublicTaskHead
   - Replace XpuStream::AddTaskToList, StarsGetPublicTaskHead
   - Remove override declarations

---

## Session: 2026-02-06 (Phase 1D Implementation — Milestone 1 Complete)

### Context Recovery
- Continued from previous session that ran out of context
- Phase 1D was in progress: all code changes written, blocked by test mock build error

### Work Completed

1. **Phase 1D-1: PopFront API + XpuStream Init**
   - Added `PopFront(uint16_t *taskId, int32_t streamId)` to `ITaskQueueStrategy` (default returns RT_ERROR_STREAM_EMPTY)
   - Implemented PopFront in `RingBufferTaskQueueStrategy` (lock, peek head, advance head, return task ID)
   - Added strategy initialization to `XpuStream::Setup` (after taskPublicBuff_ allocation)
   - Added 5 PopFront unit tests: empty, basic pop, multiple in order, post-empty, default (Standard)
   - Strategy tests: 31 PASS (12 Standard + 19 RingBuffer)

2. **Phase 1D-2: David/Xpu Method Body Replacement**
   - **DavidStream::AddTaskToList**: Override body removed. Comment retained. Base class routes through `queueStrategy_->Enqueue()` which uses RingBufferStrategy's postproc-only filter.
   - **DavidStream::StarsGetPublicTaskHead**: Thinned to ~5 lines. Fetches taskResTail from TaskResManageDavid, calls `SetTaskResTail()`, delegates to `queueStrategy_->GetHead()`.
   - **DavidStream::DavidUpdatePublicQueue**: Thinned to ~5 lines. Calls `queueStrategy_->PopFront()`, sets `finishTaskId_`.
   - **XpuStream**: Same pattern as David, with extra NULL check on taskResMang_ in StarsGetPublicTaskHead.

3. **Phase 1D-3: Header Cleanup + Test Fix**
   - Removed `AddTaskToList` override declaration from `stream_david.hpp` and `stream_xpu.hpp`
   - Fixed `rt_utest_xpu_stream.cc:353`: Changed `&XpuStream::AddTaskToList` mock to `&Stream::AddTaskToList` (override no longer exists)
   - No DavidStream::AddTaskToList mock references found in test files

4. **Regression Verified**
   - 21 binaries built successfully
   - runtime_utest_xpu: 140 PASS
   - runtime_utest_api_david: 329 PASS
   - runtime_utest_task_queue_strategy: 31 PASS
   - Full regression: 1,862+ pass, 0 new failures
   - 4 pre-existing failures unchanged (timeouts: camodel, api_910B; crash: task_david; flaky: api_others)

### Issues Encountered

1. **Test mock references removed override**: `rt_utest_xpu_stream.cc:353` used `&XpuStream::AddTaskToList` which no longer exists as a virtual override. Changed to `&Stream::AddTaskToList` — the base class still has the method, just no David/Xpu override.

### Key Decisions

1. **AddTaskToList override fully removed**: Base class `Stream::AddTaskToList` routes through `isSupportASyncRecycle_` check. David/Xpu never set this flag, so they always take the `queueStrategy_->Enqueue()` path. Override is unnecessary.
2. **StarsGetPublicTaskHead kept as thin wrapper**: David/Xpu need to fetch `taskResTail` from `taskResMang_->GetTaskPosTail()` before the strategy's comparison logic. This cannot be moved to the strategy without breaking the interface boundary. 5-line wrapper is acceptable.
3. **DavidUpdatePublicQueue kept as thin wrapper**: Strategy's `PopFront` returns the task ID, but `finishTaskId_` is a base Stream member. The 5-line wrapper calls PopFront and sets finishTaskId_.

### Phase 1D LOC Summary

| Category | Lines |
|----------|-------|
| Production code added | +64 |
| Production code removed | -153 |
| Net production delta | **-89** |
| Test code added | +65 |
| Test code removed | -1 (mock fix) |
| Net test delta | +64 |

### Milestone 1 Final Summary

| Phase | Commit | Prod LOC | Test LOC | Key Deliverable |
|-------|--------|----------|----------|-----------------|
| 1A | bb78bf1 | +199 | +234 | ITaskQueueStrategy + StandardTaskQueueStrategy |
| 1B | 806c49d | +165 | +237 | RingBufferTaskQueueStrategy |
| 1C | 9c0d77f | +53 | 0 | Factory + Stream integration (external pointers) |
| 1D | TBD | +64/-153 | +64 | David/Xpu integration + override removal |
| **Total** | | **+481/-153 = +328 net** | **+535** | Strategy pattern fully integrated |

### Next Steps

Milestone 1 is complete. Future milestones:
- Milestone 2: Davinci Queue Extraction
- Milestone 3: Feature-Driven Factory

---

## Session: 2026-02-06 (Milestone 2 Assessment — Deferred)

### Context

After completing Milestone 1 (Phase 1D committed at 23e38ca), assessed Milestone 2 (Davinci Queue Extraction) for planning.

### Analysis Performed

1. **Full exploration of davinciTaskList_**: Mapped all 13 access points in stream.cc — constructor init, destructor delete, Setup allocation, AddTaskToList enqueue (lines 1923-1928), TryDelDavinciRecordedTask dequeue (lines 2129-2163), BatchDelDavinciRecordedTask batch finalize (lines 2166-2181), ResetStreamConstruct reset (lines 3881-3882), 2 DFX logging methods (lines 2817-2818, 2867-2869), ShowDfxInfo buffer dump (lines 2900-2927).
2. **Verified David/Xpu don't use it**: `isSupportASyncRecycle_` is always false for David/Xpu. The davinci queue exists only in the base Stream class, zero subclass overrides.
3. **Checked external callers**: Only engine.cc calls TryDelDavinciRecordedTask (line 573) and BatchDelDavinciRecordedTask (line 326).
4. **Compared to public queue complexity**: Public queue had 2 strategy variants, 6 subclass overrides, and platform-specific comparison algorithms. Davinci queue has 1 algorithm, 0 overrides, 0 variants.

### Decision: DEFER Milestone 2

**Rationale**: The davinci queue is simple, contained, Stars-only code with no architectural debt to address. Extraction would add a class to replace ~60 lines of inline code with no improvement in testability or composability. Low return on investment.

### Architectural Principle Established

**Composable extraction, not premature merging.** The user clarified the guiding vision:

- The goal is to extract concerns into **composable, self-contained pieces** — like Lego blocks
- Each piece should be independently testable and combinable for complex applications
- **Do NOT merge DavidStream into Stream** or flatten the hierarchy prematurely
- Complexity is managed by making each piece small and understandable, not by reducing the number of pieces
- The Stream/DavidStream/XpuStream hierarchy stays; what changes is how internal concerns are organized

This principle was documented in MASTER_PLAN.md.

### Key Decisions

1. **Milestone 2 deferred, not cancelled**: If the davinci queue later becomes a blocker for other extractions, it can be revisited. Design sketch preserved in MASTER_PLAN.md.
2. **Milestone 3 (Feature-Driven Factory) is next meaningful milestone**: Replaces platform identity checks with feature capability queries — higher architectural value.

---

## Session: 2026-02-06 (Milestone 3 Audit — Feature-Driven Factory)

### Context

User chose "audit first" approach before any implementation. Goal: map the full landscape of platform identity checks vs feature capability checks in the stream subsystem.

### Key Decision: Audit Before Implementation

**Decision moment**: When presented with three scope options (narrow factory change, broad factory+stream creation, audit first), user chose audit. This was the right call — the exploration revealed that the stream subsystem has 34 check sites with very different characteristics. Rushing to replace `IsStarsPlatform()` with feature flags without understanding which checks are genuine hardware constraints vs replaceable behavior toggles would risk breaking SQ/CQ architecture invariants.

### Audit Findings

**20 platform identity checks** in stream subsystem:

- **11 GENUINE_PLATFORM** (55%): SQ/CQ hardware architecture — 1:1 vs N:1 mapping, driver API version selection, memory-mapped SQ registers. These cannot be meaningfully replaced with feature flags without creating a 1:1 alias of `isStars`. They represent real hardware differences.

- **7 REPLACEABLE_NEW** (35%): Behavior toggles that happen to correlate with platform but could be expressed as independent capabilities. Examples: SetFailMode (local vs TS task), Synchronize (direct SQ polling vs event-based), CreateStreamTaskRes (always vs fast-launch-only).

- **3 HYBRID** (15%): Already partially capability-driven. IsSeparateSendAndRecycle combines `IsStarsPlatform()` with `GetIsChipSupportRecycleThread()` — the platform check is intentional, not redundant.

### Key Decision: isStars Is Misleading

**Discovery**: `isStars=true` is set for BOTH Stars platforms (910_B_93, 910_96) AND David platforms (950, mc62cm12a). The flag name suggests "Stars-only" but actually means "uses HWTS/Stars-style SQ architecture." This is important for feature flag design — a new flag like `RT_FEATURE_STREAM_DIRECT_SQ_SYNC` would need to be set on ALL `isStars=true` platforms, including David 950.

### Key Decision: IsSeparateSendAndRecycle Is Intentionally Restricted

**Discovery**: `GetIsChipSupportRecycleThread()` is set to true by both `stars_engine.cc` and `direct_hwts_engine.cc` (David HWTS). The `IsStarsPlatform()` check in `IsSeparateSendAndRecycle()` therefore INTENTIONALLY restricts the separate send/recycle path to Stars, even though David HWTS hardware supports recycle threads. This is NOT a candidate for feature-flag replacement — it's a deliberate platform restriction.

### Key Decision: SQ/CQ Checks Are Genuine Hardware Architecture

**Decision moment**: All 6 checks in stream_sqcq_manage.cc and 3 in stream.cc Setup/TearDown gate SQ/CQ allocation policies (1:1 vs reuse, LogicCqAllocateV2 vs LogicCqAllocate, StreamUnBindLogicCq paths). These reflect real hardware architecture differences — Stars has dedicated CQ per SQ, DC platforms share CQs. Replacing these with feature flags would just create a flag that means "isStars" — no architectural improvement.

### Prioritization

- **Tier 1** (do first): P11 SetFailMode + P1 CreateStreamTaskRes — safe, small blast radius, demonstrate the pattern
- **Tier 2** (after Tier 1): P5-P7, P10 Synchronize/Query family — 4 checks, 1 shared flag, high impact but correctness-critical
- **Tier 3** (skip/defer): SQ/CQ architecture (genuine), DFX format (low value), HYBRID checks (intentionally restricted)

### Deliverable

Created `src/refactor_notes/milestone3_feature_driven/audit.md` — full inventory with classifications, cross-references, and prioritized candidate list.

---

## Log Format

Each session entry should include:
- Date and session identifier
- Context recovery (what was read at start)
- Work completed (with specific file references)
- Key decisions made (and rationale)
- Issues encountered (and resolution)
- Next steps for following session

---

## Session: 2026-02-06 (Milestone 3 Tier 1 Implementation)

### Context
- Milestone 1 COMPLETE, Milestone 2 DEFERRED, Milestone 3 audit COMPLETE
- Proceeding with Tier 1 implementation: feature-driven factory + P1/P11 replacements

### Key Decisions

**Decision: Factory takes bool, not device pointer**
- Rationale: Avoids coupling factory header to device.hpp. Keeps factory lightweight for unit tests.
- The caller computes `device_->IsSupportFeature()` and passes the boolean result.
- Existing `QueueStrategyType` enum overload kept for 31 unit tests.

**Decision: Initialize stays in each subclass**
- Rationale: Head/tail pointers differ per stream class. Stream uses `taskHead_`/`taskTail_`, David/Xpu use `publicQueueHead_`/`publicQueueTail_`.
- Centralizing would require moving `publicQueueHead_`/`publicQueueTail_` into base Stream — deferred.
- Feature-driven factory handles TYPE selection; head/tail wiring is a separate concern.

**Decision: RING_BUFFER maps to v200 library, not isStars**
- Key finding: `isStars=true` includes both Stars (910_B_93) and David (950) platforms.
- But only v200 platforms (950, mc62cm12a, 910_96) create DavidStream and need RING_BUFFER.
- Stars-only platforms (mini_v3, tiny, etc.) use v100/base Stream — NO RING_BUFFER flag.
- Verified via `REGISTER_PLATFORM_LIB_INFO` in all 10 platform files.

**Decision: Comments on new feature flags**
- Existing 212 enum entries have NO comments. User explicitly requested comments.
- Establishes documentation convention for future additions.

### Work Completed
1. Added 3 feature flags to `feature_type.h` with comments
2. Registered flags in 10 platform `dev_info_reg.cc` files (correct bilateral mapping)
3. Added `CreateQueueStrategy(bool)` overload to factory
4. Replaced 3 factory call sites with feature-flag-driven selection
5. Replaced P1 (`CreateStreamTaskRes`) — `IsStarsPlatform()` → `IsSupportFeature(ALWAYS_TASK_RES)`
6. Replaced P11 (`SetFailMode`) — `IsStarsPlatform()` → `IsSupportFeature(LOCAL_FAIL_MODE)`
7. Full regression: 2,066 tests passed, 0 new failures (same pre-existing issues)
8. Created `tier1_implementation.md` with findings, justifications, bilateral verification

### Next Steps
- Tier 2 candidates: P5-P7, P10 (Synchronize/Query family — 4 checks, 1 feature flag)
- These are higher risk (core sync path) and should be approached carefully
