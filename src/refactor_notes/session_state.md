# Session State

## Last Updated: 2026-02-05

## CRITICAL PRINCIPLE: ZERO BEHAVIORAL CHANGE

**This is a PURE EXTRACTION refactoring. The strategy pattern MUST preserve EXACT behavioral equivalence with current implementation. No "improvements", no "fixes", no lost behaviors.**

The experimental repo failed this principle — this implementation will NOT.

---

## Current Milestone
Milestone 1: Queue Strategy Pattern Introduction

## Current Phase
Phase 0: Baseline Check — COMPLETED
Phase 1A: Interface + StandardTaskQueueStrategy — COMPLETED
Phase 1B: RingBufferTaskQueueStrategy — NEXT

## What Was Done This Session

1. **Phase 1A Implementation**
   - Created `task_queue_strategy.hpp` — ITaskQueueStrategy interface (lightweight, minimal includes)
   - Created `standard_task_queue_strategy.hpp` — Stars queue extraction (header-only)
   - Created `rt_utest_task_queue_strategy.cc` — 12 unit tests, all PASS
   - Added `runtime_utest_task_queue_strategy` CMake target (minimal link, stubs only)

2. **Regression Verified**
   - 17 runtime binaries: 2,095 pass, 1 flaky fail (matches baseline)
   - 12 new strategy tests: all PASS
   - Total: 2,108 tests across 18 binaries

## Current UT Test Results

**Runtime UTs (17 binaries): 2,095-2,096 passed, 0-1 flaky failed**
**New strategy tests (1 binary): 12 passed, 0 failed**

Pre-existing issues (not caused by us):
- `runtime_utest`: TIMEOUT at `StreamTest.stream_tearDown_fail` (9/873 pass)
- `runtime_utest_api_normal`: FLAKY TIMEOUT at `EngineTestWithDisableThread` (76-80/80 pass)
- `runtime_utest_task_david`: CRASH at `DavidStreamTest.ResClear_02` (131/211 pass)
- `runtime_utest_camodel`: 1 failure `DeviceTest.Eventid_FreeEventIdFromDrv` (83/84 pass)
- `runtime_utest_api_others`: FLAKY `ApiEventNotifyTest.rtsEventTest` fails ~2/3 runs (343-344/344 pass)
- `runtime_utest_engine`: FLAKY crash ~1/3 runs (101 pass when stable)
- `runtime_utest_api_910B`: TIMEOUT at startup (0/1205 pass)

## Files Created in Phase 1A

- `src/runtime/feature/src/stream/task_queue_strategy.hpp` — Interface
- `src/runtime/feature/src/stream/standard_task_queue_strategy.hpp` — Stars implementation
- `tests/ut/runtime/runtime/test/rt_utest_task_queue_strategy.cc` — Unit tests
- `tests/ut/runtime/runtime/CMakeLists.txt` — Modified (new target + RUNTIME_TARGET entry)

## Pending Items

1. **Commit Phase 1A**
2. **Phase 1B**: Create RingBufferTaskQueueStrategy (David/Xpu extraction)
3. **Phase 1C**: Factory + Stream integration
4. **Phase 1D**: Remove DavidStream/XpuStream queue overrides

## Next Steps

1. Commit Phase 1A
2. Start Phase 1B: RingBufferTaskQueueStrategy
   - Extract DavidStream::AddTaskToList queue logic (postproc-only filter)
   - Extract DavidStream::StarsGetPublicTaskHead (three-way comparison + RT_ERROR_INVALID_VALUE)
   - SetTaskResTail() for David context
   - Unit tests for David/Xpu-specific behavior

## Pitfalls to Avoid

- Don't assume David stores positions (it stores IDs, id==pos is explicit assignment at task_david.cc:304)
- Don't forget CMakeLists updates
- Don't introduce platform checks in strategy implementations
- Lock is acquired INSIDE Enqueue/GetHead — strategy receives mutex reference at Initialize
- XpuStream has identical queue behavior to DavidStream — both use RingBufferStrategy
- Forward declaration must use `struct tagTaskInfoStru; typedef struct tagTaskInfoStru TaskInfo;`
  (not `struct TaskInfo;` which conflicts with C-style typedef)
