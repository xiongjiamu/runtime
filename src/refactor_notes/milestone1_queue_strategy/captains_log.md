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

## Log Format

Each session entry should include:
- Date and session identifier
- Context recovery (what was read at start)
- Work completed (with specific file references)
- Key decisions made (and rationale)
- Issues encountered (and resolution)
- Next steps for following session
