# Phase 1 Progress Checklist

## Status: Phase 1B COMPLETED, Phase 1C Next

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
- [ ] Commit 1B

---

## Phase 1C: Factory + Stream Integration

- [ ] Create `task_queue_strategy_factory.hpp`
- [ ] Add `queueStrategy_` member to Stream
- [ ] Initialize strategy in Stream constructor/Setup
- [ ] Replace AddTaskToList inline logic with strategy call
- [ ] Replace StarsGetPublicTaskHead inline logic with strategy call
- [ ] Update DavidUpdatePublicQueue to use strategy
- [ ] Run regression check: 2,096 tests across 17 binaries
- [ ] Commit 1C

---

## Phase 1D: Remove DavidStream Overrides

- [ ] Remove DavidStream::AddTaskToList override
- [ ] Remove DavidStream::StarsGetPublicTaskHead override
- [ ] Remove publicQueueHead_ member
- [ ] Remove publicQueueTail_ member
- [ ] Update DavidStream header (remove declarations)
- [ ] Also remove XpuStream queue overrides (identical to David)
- [ ] Run regression check: 2,096 tests across 17 binaries
- [ ] Verify David platform tests pass (runtime_utest_api_david: 329, runtime_utest_xpu: 140)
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
2. **.claude/CLAUDE says 6,895 tests**: Actual buildable count is ~2,960. The 6,895 figure appears stale. Using 1,616 (15 clean runtime binaries) as regression baseline.

---

## Notes

- `runtime_utest_task_david` crashes at test 132 but tests 1-131 pass — this covers AddTaskToList and StarsGetPublicTaskHead tests. The crash is in ResClear (driver mock), not queue operations.
- XpuStream has identical queue behavior to DavidStream — same RingBufferStrategy can serve both.
- Lock is acquired INSIDE Enqueue/GetHead, not by caller — strategy needs mutex reference at Initialize.
