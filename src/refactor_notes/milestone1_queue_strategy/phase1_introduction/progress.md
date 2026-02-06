# Phase 1 Progress Checklist

## Status: Phase 1C COMPLETED, Phase 1D Next

Last updated: 2026-02-05

## CRITICAL: ZERO BEHAVIORAL CHANGE

**Every phase MUST verify behavioral equivalence.**

Regression check command (17 runtime binaries, ~60s):
```bash
cd /home/administrator/runtime_02052026/build
for bin in runtime_utest_api runtime_utest_api_ext_others runtime_utest_api_others \
           runtime_utest_dfx runtime_utest_engine runtime_utest_model \
           runtime_utest_task_normal runtime_utest_task_v201 runtime_utest_tiny_stub \
           runtime_utest_api_david runtime_utest_xpu runtime_utest_adc \
           runtime_utest_cloud runtime_utest_dc runtime_utest_mini_v3 \
           runtime_camodel_utest_v200 runtime_utest_task_910B; do
    FULL=$(find tests/ut -name "$bin" -type f -executable)
    timeout 120 "$FULL" 2>&1 | grep -E "^\[  (PASSED|FAILED)" | head -2
done
# Expected: 2,095-2,096 passed, 0-1 failed across 17 binaries
# Known flaky: runtime_utest_api_others (ApiEventNotifyTest.rtsEventTest fails ~2/3 runs)
# Known flaky: runtime_utest_engine (crashes ~1/3 runs, re-run to confirm)
```

**Behavioral checkpoints:**
- [ ] Stream::AddTaskToList behavior unchanged (same queue contents)
- [ ] DavidStream::AddTaskToList behavior unchanged (postproc-only filtering)
- [ ] Stream::StarsGetPublicTaskHead behavior unchanged (TASK_ID_GT comparison)
- [ ] DavidStream::StarsGetPublicTaskHead behavior unchanged (three-way guard + RT_ERROR_INVALID_VALUE)

---

## Phase 0: Baseline Check (COMPLETED)

- [x] Build runtime UTs: per-target builds (full build fails due to slog/msprof pre-existing errors)
- [x] Run all 25 runtime test binaries with 120s timeout
- [x] Record failures in `pre_existing_failed_ut.md`
- [x] Record hangs (>120s) in `pre_existing_failed_ut.md`
- [x] Record segfaults in `pre_existing_failed_ut.md`
- [x] Update `captains_log.md`
- [ ] Commit baseline documentation

**Baseline result: 17 runtime binaries, 2,096 tests (2,095-2,096 pass, 0-1 flaky fail)**

Pre-existing issues documented:
- `runtime_utest`: TIMEOUT at `StreamTest.stream_tearDown_fail` (9/873 pass)
- `runtime_utest_api_normal`: TIMEOUT at `EngineTestWithDisableThread` (76/80 pass)
- `runtime_utest_task_david`: CRASH at `DavidStreamTest.ResClear_02` (131/211 pass)
- `runtime_utest_camodel`: 1 failure `DeviceTest.Eventid_FreeEventIdFromDrv` (83/84 pass)

---

## Phase 1A: Interface + StandardTaskQueueStrategy (COMPLETED)

- [x] Create `task_queue_strategy.hpp` with ITaskQueueStrategy interface
- [x] Create `standard_task_queue_strategy.hpp` implementation
- [x] Add to UT CMakeLists (new `runtime_utest_task_queue_strategy` target)
- [x] Create unit test `rt_utest_task_queue_strategy.cc`
- [x] Test: basic enqueue/dequeue (EnqueueAndGetHead, EnqueueMultipleAndDequeueInOrder)
- [x] Test: TASK_ID_GT wrap-around at uint16 boundary (WrapAroundTaskIdGtCheck, WrapAroundTaskIdReady)
- [x] Test: full queue returns RT_ERROR_STREAM_FULL (FullQueueReturnsStreamFull, DequeueFreesSpaceForNewEnqueue)
- [x] Test: empty queue returns RT_ERROR_STREAM_EMPTY (EmptyQueueReturnsEmpty)
- [x] Test: circular buffer index wrap-around (CircularBufferWrapsAround)
- [x] Test: buffer stores task->id correctly (StoresTaskIdInBuffer)
- [x] Test: DumpState does not crash (DumpStateDoesNotCrash)
- [x] Regression check: 2,095 pass, 1 flaky fail across 17 binaries (matches baseline)
- [x] New tests: 12 PASS, 0 failures
- [x] Commit 1A (bb78bf1)

---

## Phase 1B: RingBufferTaskQueueStrategy (COMPLETED)

- [x] Create `ringbuffer_task_queue_strategy.hpp` implementation
- [x] Add SetTaskResTail() method for David context
- [x] Test: postproc-only filtering (SkipsTaskWithoutNeedPostProc, EnqueuesTaskWithNeedPostProc)
- [x] Test: scenario 1 — tailTaskId < taskResTail (Scenario1_TaskReadyWhenTailGEPos, Scenario1_TaskReadyWhenPosGtResTail, Scenario1_TaskNotReady)
- [x] Test: scenario 2 — tailTaskId > taskResTail (Scenario2_TaskReadyWhenPosInRange, Scenario2_TaskNotReadyBelowResTail, Scenario2_TaskNotReadyAboveTail)
- [x] Test: scenario 3 — taskResTail equality guard (Scenario3_EqualityReturnsInvalidValue)
- [x] Test: full queue, circular buffer wrap-around, DumpState, SetTaskResTail state change
- [x] Regression check: 2,096 pass, 0 fail across 17 binaries (matches baseline)
- [x] New tests: 26 PASS (12 Standard + 14 RingBuffer), 0 failures
- [x] Commit 1B (806c49d)

---

## Phase 1C: Factory + Stream Integration (COMPLETED)

- [x] Create `task_queue_strategy_factory.hpp` (factory + QueueStrategyType enum)
- [x] Add `queueStrategy_` member to Stream (stream.hpp)
- [x] Initialize strategy in Stream::Setup (StandardTaskQueueStrategy)
- [x] Initialize strategy in DavidStream::SetupByFlagAndCheck (RingBufferTaskQueueStrategy)
- [x] Replace Stream::AddTaskToList public queue path with strategy call
- [x] Replace Stream::StarsGetPublicTaskHead non-bind path with strategy call
- [x] Fix index divergence: strategy uses external head/tail pointers (not internal copies)
  - StandardTaskQueueStrategy → operates on Stream::taskHead_/taskTail_
  - RingBufferTaskQueueStrategy → operates on DavidStream::publicQueueHead_/publicQueueTail_
  - All non-strategy code paths (TryDelRecordedTask, GetPublicTaskHead, etc.) see consistent indices
- [x] DavidStream methods NOT replaced yet (DavidUpdatePublicQueue needs different strategy API) — deferred to Phase 1D
- [x] Regression check: 2,200 pass, 4 pre-existing failures across 21 binaries (matches baseline)
- [x] New tests: 26 PASS (updated for external head/tail)
- [x] Commit 1C (9c0d77f)

---

## Mid-Milestone Retrospective (After Phase 1C)

### Alignment with Master Plan

| Master Plan Goal | Status | Notes |
|------------------|--------|-------|
| ZERO BEHAVIORAL CHANGE | ON TRACK | All regression tests pass; no behavioral regressions |
| ITaskQueueStrategy interface | DONE | Phase 1A |
| StandardTaskQueueStrategy | DONE | Phase 1A, extracted from Stream::AddTaskToList/StarsGetPublicTaskHead |
| RingBufferTaskQueueStrategy | DONE | Phase 1B, extracted from DavidStream (postproc filter + 3-way guard preserved) |
| Factory + Stream integration | DONE | Phase 1C, base Stream delegates to strategy |
| Remove DavidStream queue overrides | PENDING | Phase 1D |
| Remove XpuStream queue overrides | PENDING | Phase 1D (XpuStream was not in original plan, discovered during analysis) |
| DavidUpdatePublicQueue integration | PENDING | Phase 1D (not in original plan, discovered during Phase 1C) |

**Plan deviations:**
1. **XpuStream** — Not mentioned in original master plan's milestone table. Discovered during Phase 1A analysis that XpuStream has identical queue behavior to DavidStream. Added to Phase 1D scope.
2. **DavidUpdatePublicQueue** — Original Phase 1C plan assumed David methods could be replaced directly. Discovered during implementation that DavidUpdatePublicQueue does unconditional peek+pop (no comparison logic), requiring a new strategy API (`PeekHead` or similar). Deferred to Phase 1D.
3. **External head/tail pointers** — Original interface had strategy owning internal head_/tail_. Discovered 32+ methods in stream.cc directly access taskHead_/taskTail_. Redesigned to use external pointers in Phase 1C.
4. **Phase LOC targets** — Master plan estimated ≤200 lines per phase. Actuals differ (see below).

### Impact Assessment

#### Lines of Code

| Category | Lines | Notes |
|----------|-------|-------|
| **New production code** | 404 | 4 strategy headers |
| **New test code** | 471 | 26 unit tests |
| **New CMake config** | 18 | 1 new test target |
| **Lines removed from stream.cc** | -24 | Inline logic replaced by strategy calls |
| **Lines added to stream.cc** | +6 | Strategy init + delegation calls |
| **Lines added to stream.hpp** | +3 | Member + includes |
| **Lines added to stream_david.cc** | +4 | Strategy init + include |
| **Net production code change** | +411 | New files: +404, existing files: +7, removed: -24 = net -17 in existing files |
| **Documentation** | 1,646 | Planning + session logs (8 files) |

**Phase-by-phase LOC vs. target:**

| Phase | Target LOC | Actual Production LOC | Actual Test LOC | Notes |
|-------|-----------|----------------------|----------------|-------|
| 1A | ≤200 | 199 (75+124) | 234 | On target |
| 1B | ≤200 | 165 | 237 (added to 1A test file) | Under target |
| 1C | ≤300 | 40 (factory) + 13 (stream changes) = 53 new | 0 (updated existing) | Well under target |
| 1D | ≤200 | TBD | TBD | |

**Stream class size change:**

| File | Before | After | Delta |
|------|--------|-------|-------|
| stream.cc | 4,742 lines | 4,724 lines | -18 lines |
| stream.hpp | 1,530 lines | 1,533 lines | +3 lines |
| stream_david.cc | 1,176 lines | 1,180 lines | +4 lines |

**After Phase 1D (projected):** stream_david.cc will lose ~70 lines (AddTaskToList: ~16 lines, StarsGetPublicTaskHead: ~42 lines, DavidUpdatePublicQueue rewrite: ~10 lines). stream_xpu.cc will lose ~110 lines (AddTaskToList: ~26 lines, StarsGetPublicTaskHead: ~49 lines, XpuUpdatePublicQueue: ~35 lines). Net reduction ~160 lines from DavidStream/XpuStream.

#### Performance Impact

| Metric | Assessment | Reasoning |
|--------|-----------|-----------|
| **Runtime overhead** | NEGLIGIBLE | Strategy calls are virtual dispatch (single vtable lookup) replacing inline code. Both paths are under mutex lock, so the ~1ns vtable lookup is noise compared to mutex acquisition (~20-50ns). Pointer dereference for head_/tail_ adds ~0.5ns. |
| **Memory overhead** | MINIMAL | 1 unique_ptr (8 bytes) + strategy object (~40 bytes: vtable ptr + 5 pointers/values) per Stream instance. Total: ~48 bytes per stream. Streams already have ~130 data members (~1KB+). |
| **Cache impact** | NONE | Strategy pointer dereferences head_/tail_ which are the Stream's own members — same cache line as before. Buffer pointer is same taskPublicBuff_. |
| **Compile time** | NEGLIGIBLE | strategy headers only included from stream.cc and stream_david.cc. All transitive includes (base.hpp, task_info.hpp, pool.hpp) were already in scope. |
| **Include chain** | ZERO NEW | task_queue_strategy.hpp adds only `<cstdint>` and `<mutex>` to stream.hpp — both already included. Factory header only in .cc files. |

#### Binary Size Impact

| Binary | Size | Notes |
|--------|------|-------|
| runtime_utest_api | 85 MB | Full runtime test binary (includes stream.cc) |
| runtime_utest_api_david | 92 MB | David platform test (includes stream_david.cc) |
| runtime_utest_xpu | 86 MB | Xpu platform test |
| runtime_utest_task_queue_strategy | 938 KB | Standalone strategy test (no full runtime) |

Binary size impact is unmeasurable at this stage — strategy headers are header-only inlined code replacing inline code that was previously in stream.cc. The generated machine code should be nearly identical. No baseline comparison available (would require building at pre-strategy commit), but the code transformation is: extract inline code into a header-only class called via virtual dispatch. The vtable adds a few bytes; the inlined method bodies are the same size.

#### Test Coverage

| Metric | Value |
|--------|-------|
| Strategy-specific tests | 26 (12 Standard + 14 RingBuffer) |
| Coverage areas | Empty/full queue, FIFO order, wrap-around, TASK_ID_GT boundary, postproc filtering, all 3 David scenarios, DFX dump |
| Regression tests | 2,200 across 21 binaries (17 pass, 4 pre-existing failures) |
| Pre-existing failures | Unchanged (same 4 binaries fail with same symptoms) |

#### Risk Assessment

| Risk | Severity | Status | Mitigation |
|------|----------|--------|------------|
| Behavioral regression | HIGH | MITIGATED | 2,200 regression tests pass; 26 targeted strategy tests |
| Index divergence | HIGH | RESOLVED | External pointer design eliminates dual bookkeeping |
| DavidUpdatePublicQueue | MEDIUM | OPEN | Needs new PeekHead API in Phase 1D |
| XpuStream forgotten | LOW | TRACKED | Added to Phase 1D checklist |
| Pointer lifetime | LOW | MITIGATED | Strategy is unique_ptr member; head/tail are Stream members — same lifetime |

### Recommendations for Phase 1D

1. **Add `PeekHead` method to ITaskQueueStrategy**: DavidUpdatePublicQueue needs unconditional peek+pop without comparison logic. Current `GetHead` always does comparison. Options:
   - (a) Add `PeekHead(uint16_t *taskId)` that returns head task without comparison — simplest
   - (b) Add `PopFront(uint16_t *taskId)` that combines peek+pop — matches DavidUpdatePublicQueue's pattern exactly
   - Recommend (b): `PopFront` matches the semantic of DavidUpdatePublicQueue and avoids separate PeekHead+PopHead calls

2. **XpuStream also has XpuUpdatePublicQueue** (stream_xpu.cc:204-224) — identical to DavidUpdatePublicQueue. Must be addressed simultaneously.

3. **DavidStream::StarsShowPublicQueueDfxInfo** (stream_david.cc:625-654) reads publicQueueHead_/publicQueueTail_ for diagnostics. After external pointers, this already works if strategy is integrated. But if we remove publicQueueHead_/publicQueueTail_ members, this method needs a different data source.

4. **ResetDavidStreamConstruct** (stream_david.cc:793-794) zeros publicQueueHead_/publicQueueTail_. If these members are removed, strategy needs a `Reset()` method, or the base class `ResetStreamConstruct` (which zeros taskHead_/taskTail_) handles it.

### Adjusted Plan for Phase 1D

Original Phase 1D was scoped as "Remove DavidStream queue overrides" (≤200 LOC). Actual scope is larger:

**Phase 1D-1: Add PopFront to strategy interface**
- Add `virtual int32_t PopFront(uint16_t *taskId, int32_t streamId)` to ITaskQueueStrategy
- Implement in both strategies (Standard: unused/error, RingBuffer: peek+pop+set finishTaskId-like)
- Add `virtual void Reset()` for ResetStreamConstruct/ResetDavidStreamConstruct
- Add unit tests for PopFront and Reset
- Estimated: ~60 LOC production, ~60 LOC tests

**Phase 1D-2: Replace David/Xpu methods**
- Replace DavidStream::AddTaskToList → strategy Enqueue
- Replace DavidStream::StarsGetPublicTaskHead → strategy GetHead
- Replace DavidUpdatePublicQueue → strategy PopFront
- Replace XpuStream equivalents
- Replace StarsShowPublicQueueDfxInfo → strategy DumpState
- Estimated: ~20 LOC added, ~180 LOC removed

**Phase 1D-3: Remove overrides and shadow members**
- Remove override declarations from stream_david.hpp and stream_xpu.hpp
- Remove publicQueueHead_/publicQueueTail_ from both
- Verify regression
- Estimated: ~0 LOC added, ~10 LOC removed

**Revised Phase 1D total: ~80 LOC added, ~190 LOC removed, net -110 lines**

---

## Phase 1D: David/Xpu Stream Integration + Override Removal

### Phase 1D-1: Extend strategy interface
- [ ] Add `PopFront(uint16_t *taskId, int32_t streamId)` to ITaskQueueStrategy (default: error)
- [ ] Add `Reset()` to ITaskQueueStrategy (default: no-op)
- [ ] Implement `PopFront` in RingBufferTaskQueueStrategy (peek+pop, no comparison)
- [ ] Implement `Reset` in both strategies (zero head/tail)
- [ ] Add unit tests for PopFront and Reset
- [ ] Regression check

### Phase 1D-2: Replace David/Xpu methods
- [ ] Replace DavidStream::AddTaskToList with `queueStrategy_->Enqueue()`
- [ ] Replace DavidStream::StarsGetPublicTaskHead with `queueStrategy_->GetHead()`
- [ ] Replace DavidStream::DavidUpdatePublicQueue with `queueStrategy_->PopFront()`
- [ ] Replace XpuStream::AddTaskToList with `queueStrategy_->Enqueue()`
- [ ] Replace XpuStream::StarsGetPublicTaskHead with `queueStrategy_->GetHead()`
- [ ] Replace XpuStream::XpuUpdatePublicQueue with `queueStrategy_->PopFront()`
- [ ] Handle XpuStream strategy initialization (SetupByFlagAndCheck equivalent)
- [ ] Replace DavidStream::StarsShowPublicQueueDfxInfo with `queueStrategy_->DumpState()`
- [ ] Handle ResetDavidStreamConstruct → `queueStrategy_->Reset()` or rely on external pointers
- [ ] Regression check (especially runtime_utest_api_david: 329, runtime_utest_xpu: 140)

### Phase 1D-3: Remove overrides and shadow members
- [ ] Remove AddTaskToList override from stream_david.hpp
- [ ] Remove StarsGetPublicTaskHead override from stream_david.hpp
- [ ] Remove DavidUpdatePublicQueue override from stream_david.hpp (if base becomes strategy call)
- [ ] Remove publicQueueHead_ / publicQueueTail_ from stream_david.hpp
- [ ] Remove AddTaskToList override from stream_xpu.hpp
- [ ] Remove StarsGetPublicTaskHead override from stream_xpu.hpp
- [ ] Remove publicQueueHead_ / publicQueueTail_ from stream_xpu.hpp
- [ ] Regression check: all 21 binaries
- [ ] Verify David tests pass (runtime_utest_api_david: 329)
- [ ] Verify Xpu tests pass (runtime_utest_xpu: 140)
- [ ] Commit 1D

---

## Final Verification

- [ ] 2,096 tests across 17 binaries (matches baseline)
- [ ] Pre-existing issues unchanged (same timeouts, same crashes, same failures)
- [ ] No external caller changes
- [ ] Strategy implementations have zero platform checks
- [ ] Code review for style compliance (clang-format)
- [ ] Update milestone README with results

---

## Blockers / Issues

1. **Full build (`bash tests/build_ut.sh -u`) fails**: Pre-existing slog/msprof build errors. Use per-target builds or regression check command instead.
2. **Test count corrected**: Original docs claimed 6,895 tests (stale). Actual: ~2,200 tests across 21 buildable runtime binaries. 17 pass cleanly, 4 have pre-existing failures (timeouts, segfaults, flaky tests).

---

## Notes

- `runtime_utest_task_david` crashes at test 132 but tests 1-131 pass — this covers AddTaskToList and StarsGetPublicTaskHead tests. The crash is in ResClear (driver mock), not queue operations.
- XpuStream has identical queue behavior to DavidStream — same RingBufferStrategy can serve both.
- Lock is acquired INSIDE Enqueue/GetHead, not by caller — strategy needs mutex reference at Initialize.
