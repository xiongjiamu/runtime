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

### Next Steps

1. Commit all planning documents + baseline results
2. Begin Phase 1A implementation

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
