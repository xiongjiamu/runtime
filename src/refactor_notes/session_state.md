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
Phase 1A: Interface + StandardTaskQueueStrategy — COMPLETED (commit bb78bf1)
Phase 1B: RingBufferTaskQueueStrategy — COMPLETED (commit 806c49d)
Phase 1C: Factory + Stream Integration — COMPLETED (pending commit)
Phase 1D: David/Xpu Stream Integration — NEXT

## What Was Done This Session

1. **Phase 1A Implementation** (commit bb78bf1)
   - Created `task_queue_strategy.hpp` — ITaskQueueStrategy interface (lightweight, minimal includes)
   - Created `standard_task_queue_strategy.hpp` — Stars queue extraction (header-only)
   - Created `rt_utest_task_queue_strategy.cc` — 12 unit tests, all PASS
   - Added `runtime_utest_task_queue_strategy` CMake target (minimal link, stubs only)

2. **Phase 1B Implementation** (commit 806c49d)
   - Created `ringbuffer_task_queue_strategy.hpp` — David/Xpu queue extraction (header-only)
   - Added 14 RingBuffer tests to existing test file (postproc filtering, 3 scenarios, edge cases)
   - All 26 tests PASS (12 Standard + 14 RingBuffer)

3. **Phase 1C Implementation** (pending commit)
   - Created `task_queue_strategy_factory.hpp` — Factory + QueueStrategyType enum
   - Modified `stream.hpp` — Added `queueStrategy_` member, `#include <memory>`, `#include "task_queue_strategy.hpp"`
   - Modified `stream.cc` — Strategy init in Setup(), replaced AddTaskToList and StarsGetPublicTaskHead
   - Modified `stream_david.cc` — Strategy init in SetupByFlagAndCheck() (methods NOT replaced yet)
   - **Critical fix**: Changed strategy to use external head/tail pointers (not internal copies)
     to prevent index divergence with non-strategy code paths (TryDelRecordedTask, etc.)
   - DavidStream method replacement deferred to Phase 1D (DavidUpdatePublicQueue needs different API)

4. **Regression Verified**
   - 21 binaries built and tested: 17 pass, 4 pre-existing failures
   - 2,200 tests pass across all binaries
   - 26 strategy tests: all PASS

## Current UT Test Results

**Runtime UTs (21 binaries): 2,200 passed, 4 pre-existing failures**
**Strategy tests (1 binary): 26 passed, 0 failed**

Pre-existing issues (not caused by us):
- `runtime_utest`: TIMEOUT at `StreamTest.stream_tearDown_fail`
- `runtime_utest_api_others`: FLAKY `ApiEventNotifyTest.rtsEventTest` (1 test failure)
- `runtime_utest_camodel`: TIMEOUT at startup
- `runtime_utest_task_david`: CRASH (segfault)
- `runtime_utest_api_910B`: TIMEOUT at startup

## Files Created/Modified

- `src/runtime/feature/src/stream/task_queue_strategy.hpp` — Interface (Phase 1A, updated 1C: external head/tail)
- `src/runtime/feature/src/stream/standard_task_queue_strategy.hpp` — Stars implementation (Phase 1A, updated 1C: ptr-based)
- `src/runtime/feature/src/stream/ringbuffer_task_queue_strategy.hpp` — David/Xpu implementation (Phase 1B, updated 1C: ptr-based)
- `src/runtime/feature/src/stream/task_queue_strategy_factory.hpp` — Factory (Phase 1C)
- `src/runtime/feature/src/stream/stream.hpp` — Modified: queueStrategy_ member (Phase 1C)
- `src/runtime/feature/src/stream/stream.cc` — Modified: strategy init + method replacement (Phase 1C)
- `src/runtime/feature/src/stream/stream_david.cc` — Modified: strategy init only (Phase 1C)
- `tests/ut/runtime/runtime/test/rt_utest_task_queue_strategy.cc` — 26 unit tests (Phase 1A+1B, updated 1C)
- `tests/ut/runtime/runtime/CMakeLists.txt` — Modified (new target + RUNTIME_TARGET entry)

## Pending Items

1. **Commit Phase 1C**
2. **Phase 1D**: David/Xpu stream integration + override removal

## Key Design Decision: External Head/Tail Pointers

The strategy pattern was redesigned so that `Initialize()` takes `uint32_t &head, uint32_t &tail`
references. The strategy stores these as pointers and operates on the caller's actual index fields:
- `StandardTaskQueueStrategy` → operates on `Stream::taskHead_` / `Stream::taskTail_`
- `RingBufferTaskQueueStrategy` → operates on `DavidStream::publicQueueHead_` / `DavidStream::publicQueueTail_`

This prevents index divergence: other methods that directly read/write these fields
(e.g., `TryDelRecordedTask`, `GetPublicTaskHead`, `DavidUpdatePublicQueue`, `ResetStreamConstruct`)
all see the same values that the strategy operates on.

## Pitfalls to Avoid

- Don't assume David stores positions (it stores IDs, id==pos is explicit assignment at task_david.cc:304)
- Don't forget CMakeLists updates
- Don't introduce platform checks in strategy implementations
- Lock is acquired INSIDE Enqueue/GetHead — strategy receives mutex reference at Initialize
- XpuStream has identical queue behavior to DavidStream — both use RingBufferStrategy
- Forward declaration must use `struct tagTaskInfoStru; typedef struct tagTaskInfoStru TaskInfo;`
  (not `struct TaskInfo;` which conflicts with C-style typedef)
- Strategy MUST use external head/tail pointers, not internal copies (index divergence bug)
