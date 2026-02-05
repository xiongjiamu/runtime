# Phase 1 Progress Checklist

## Status: Phase 0 COMPLETED, Phase 1A Next

Last updated: 2026-02-05

## CRITICAL: ZERO BEHAVIORAL CHANGE

**Every phase MUST verify behavioral equivalence.**

Regression check command (15 clean binaries, ~30s):
```bash
cd /home/administrator/runtime_02052026/build
for bin in runtime_utest_api runtime_utest_api_ext_others runtime_utest_api_others \
           runtime_utest_dfx runtime_utest_engine runtime_utest_model \
           runtime_utest_task_normal runtime_utest_task_v201 runtime_utest_tiny_stub \
           runtime_utest_api_david runtime_utest_xpu runtime_utest_adc \
           runtime_utest_cloud runtime_utest_dc runtime_utest_mini_v3; do
    FULL=$(find tests/ut -name "$bin" -type f -executable)
    timeout 120 "$FULL" 2>&1 | tail -3
done
# Expected: 1,616 passed, 0 failed across 15 binaries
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

**Baseline result: 15 binaries pass cleanly (1,616 tests, 0 failures)**

Pre-existing issues documented:
- `runtime_utest`: TIMEOUT at `StreamTest.stream_tearDown_fail` (9/873 pass)
- `runtime_utest_api_normal`: TIMEOUT at `EngineTestWithDisableThread` (76/80 pass)
- `runtime_utest_task_david`: CRASH at `DavidStreamTest.ResClear_02` (131/211 pass)
- `runtime_utest_camodel`: 1 failure `DeviceTest.Eventid_FreeEventIdFromDrv` (83/84 pass)

---

## Phase 1A: Interface + StandardTaskQueueStrategy

- [ ] Create `task_queue_strategy.hpp` with ITaskQueueStrategy interface
- [ ] Create `standard_task_queue_strategy.hpp` implementation
- [ ] Add to CMakeLists (runtime.cmake, tiny.cmake, UT CMakeLists)
- [ ] Create unit test `task_queue_strategy_test.cpp`
- [ ] Test: basic enqueue/dequeue
- [ ] Test: TASK_ID_GT wrap-around at uint16 boundary
- [ ] Test: full queue returns RT_ERROR_STREAM_FULL
- [ ] Test: empty queue returns RT_ERROR_STREAM_EMPTY
- [ ] Commit 1A

---

## Phase 1B: RingBufferTaskQueueStrategy

- [ ] Create `ringbuffer_task_queue_strategy.hpp` implementation
- [ ] Add SetTaskResTail() method for David context
- [ ] Test: postproc-only filtering
- [ ] Test: position comparison logic (tailTaskId < taskResTail)
- [ ] Test: position comparison logic (tailTaskId > taskResTail)
- [ ] Test: taskResTail equality guard (RT_ERROR_INVALID_VALUE)
- [ ] Commit 1B

---

## Phase 1C: Factory + Stream Integration

- [ ] Create `task_queue_strategy_factory.hpp`
- [ ] Add `queueStrategy_` member to Stream
- [ ] Initialize strategy in Stream constructor/Setup
- [ ] Replace AddTaskToList inline logic with strategy call
- [ ] Replace StarsGetPublicTaskHead inline logic with strategy call
- [ ] Update DavidUpdatePublicQueue to use strategy
- [ ] Run regression check: 1,616 tests, 0 failures
- [ ] Commit 1C

---

## Phase 1D: Remove DavidStream Overrides

- [ ] Remove DavidStream::AddTaskToList override
- [ ] Remove DavidStream::StarsGetPublicTaskHead override
- [ ] Remove publicQueueHead_ member
- [ ] Remove publicQueueTail_ member
- [ ] Update DavidStream header (remove declarations)
- [ ] Also remove XpuStream queue overrides (identical to David)
- [ ] Run regression check: 1,616 tests, 0 failures
- [ ] Verify David platform tests pass (runtime_utest_api_david: 329, runtime_utest_xpu: 140)
- [ ] Commit 1D

---

## Final Verification

- [ ] 1,616 tests pass (15 clean binaries)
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
