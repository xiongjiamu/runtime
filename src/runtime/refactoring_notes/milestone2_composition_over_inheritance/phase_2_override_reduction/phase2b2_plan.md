# Phase 2B.2 Plan — Wrap Up Override Reduction

**Date:** 2026-02-04  
**Author:** claude_coder  
**Prerequisite:** Phase 2B.1 (commit `4d89f8ad`), full audit (`remaining_overrides_audit.md`)

---

## 1. Reconciliation: Original 2A Plan vs Reality

The original Phase 2A plan targeted **11 override candidates** with a goal of **10-15 eliminations (39→24-29)**. Here's what actually happened:

| # | Override | Original Category | Original Action | Outcome | My Audit |
|---|----------|------------------|-----------------|---------|----------|
| 27 | GetAbortStatus | REDUNDANT | Delete | ✅ **Done in 2A.1** | — |
| 32 | PrintStmDfxAndCheckDevice | DELEGATE | Delete | ✅ **Done in 2A.1** | — |
| 13 | JudgeHeadTailPos | DELEGATE | Delegate to JudgeTaskFinish | ✅ **Done in 2A.2** | — |
| 8 | IsTaskExcuted | DELEGATE | Delegate to IsWaitFinish | ⏸️ Deferred | **DEFER** — UINT16_MAX sentinel behavior differs between `TASK_ID_GEQ` and `IsWaitFinish`. Behavioral change for taskId ≥ 32767. |
| 29 | StarsShowStmDfxInfo | DELEGATE | Route through TaskResManage | 🔄 Reclassified | **KEEP** — Base has 50+ LOC of Stars-specific DFX (driver reads, posToTaskIdMap_). David has 5 LOC. Not a routing issue — fundamentally different info. |
| 28 | GetLastTaskIdFromRtsq | TRIVIAL | Capability flag | ⏸️ Deferred | **KEEP** — David's override is dead code (QueryWaitTask override bypasses it), but serves as safety net. Removing creates fragile dependency between overrides. |
| 37 | IsCntNotifyReachThreshold | HOOK | Move data to Stream | 📋 Not started | **DEFER** — see cost/benefit below |
| 38 | ApplyCntNotifyId | HOOK | Move data to Stream | 📋 Not started | **DEFER** — same |
| 38b | GetCntNotifyId | HOOK | Move data to Stream | 📋 Not started | **DEFER** — same |
| 39 | ApplyCntValue | HOOK | Move data to Stream | 📋 Not started | **DEFER** — same |
| 18 | CreateStreamTaskRes | HOOK | Factory hook | 📋 Not started | **KEEP** — Base: conditional creation (Stars/FAST_LAUNCH only), creates `TaskResManage`, failure=warning+OK. David: unconditional, creates `TaskResManageDavid`, failure=error. Too many differences for clean factory. |
| 26 | StreamTaskClean | HOOK | PostTaskClean hook | 📋 Not started | **KEEP** — Base calls `RecycleModelDelayRecycleTask()` (iterates delayRecycleTaskid_). David calls `ModelTaskClean()` (RecycleModelBindStreamAllTask + reset). Different PRE-clean, not additional POST-clean. Hook pattern doesn't apply. |

**Phase 2B.1 added 5 more eliminations** (not in original 2A scope):

| # | Override | Outcome |
|---|----------|---------|
| 1 | GetTaskPosHead | ✅ Done — `useTaskResMangPositions_` flag routing |
| 2 | GetTaskPosTail | ✅ Same |
| 3 | GetCurSqPos | ✅ Same |
| 4 | GetDelayRecycleTaskSqeNum | ✅ Same |
| 5 | GetPendingNum | ✅ Same |

**Phase 2B.1 also enabled a new elimination** (not in any original plan):

| # | Override | Outcome |
|---|----------|---------|
| 21 | JudgeTaskFinish | **ELIMINATE** — same algorithm, only difference was `taskPosTail_.Value()` vs `taskResMang_->GetTaskPosTail()`. After 2B.1's `GetTaskPosTail()` routing, base can use `GetTaskPosTail()` and both paths work. |

### Score Card

| Phase | Planned | Actual | Hit Rate |
|---|---|---|---|
| 2A | 10-15 eliminations | 3 | 20-30% |
| 2B | 6 eliminations | 5 + 1 closed (IsSeparateSendAndRecycle) | 83% |
| **Total Phase 2** | **16-21** | **8 + 1 new opportunity** | **~45%** |

**Root cause of gap:** The original Phase 1C analysis categorized overrides by surface-level code structure (delegate, hook, trivial) without verifying data source differences, sentinel edge cases, or error handling divergence. The Override Reduction Review Protocol (now in `.claude/CLAUDE`) exists to prevent this.

---

## 2. Master Plan Alignment Check

### Original M2 Targets (from MASTER_PLAN.md)

| Phase | Target | Actual |
|---|---|---|
| 2A | 39→24-29 (10-15 eliminated) | 39→36 (3 eliminated) |
| 2B | –6 more (24-29→18-23) | 36→31 (5 eliminated) |
| 2B.5 | –2-3 more (optional, SQ unification) | 1 safe (JudgeTaskFinish), 1 pending (IsTaskExcuted) |
| 2C | Evaluate remaining ~17-21 | Remaining: ~25-30 |
| **M2 total target** | **39→~17-19** | **39→30 (realistic) or 25 (best case)** |

### Why the Gap?

1. **Override count ≠ eliminability.** The plan assumed most overrides were "easy" based on code structure. Reality: 17 of 31 remaining have genuine algorithmic differences (different data models, different hardware semantics, different APIs).

2. **Virtual hooks are already clean.** 7 overrides follow the pattern: base=no-op, David=real impl. This IS good OO design. Eliminating them means polluting Stream with David-specific data/logic.

3. **The 17-19 target assumed Phase 2C (StreamPlatformOps) would eliminate lifecycle + task management overrides.** The plan explicitly said this depended on 2C evaluation. So hitting ~25-30 before 2C is actually consistent with the plan's structure — 2C is where the hard decisions happen.

### Revised Targets

| Phase | Revised Target | Status |
|---|---|---|
| 2A+2B (done) | 39→31 (8 eliminated) | ✅ Complete |
| 2B.2 | 31→30 (JudgeTaskFinish) | Ready to execute |
| 2B.2 (stretch) | Resolve IsTaskExcuted, decide CntNotify | Investigation needed |
| **Pre-2C total** | **39→25-30** | |
| 2C | Evaluate remaining 25-30 → StreamPlatformOps decision | Planning needed |

**The master plan's overall vision is still valid** — the end-state of "DavidStream with only genuinely-different algorithms" is what we're converging on. The number is just higher than hoped (25-30 vs 17-19) because the genuine differences were underestimated.

---

## 3. Phase 2B.2 Scope

### Tier 1: Execute (safe, proven)

**JudgeTaskFinish elimination** (31→30)

Change in `Stream::JudgeTaskFinish` (stream.cc:3386):
```cpp
// Before:
const uint16_t sqTail = taskPosTail_.Value();

// After:
const uint16_t sqTail = static_cast<uint16_t>(GetTaskPosTail());
```

Then delete `DavidStream::JudgeTaskFinish` override (stream_david.cc:706-733, stream_david.hpp:44).

**Callers verified:** `JudgeHeadTailPos` (stream.cc:3419), `task_recycle_send_sync.cc:47` — both use virtual dispatch. ✅

**Commit:** ≤30 LOC production change. ≤4 files.

### Tier 2: Investigate (resolve before 2C)

**A. IsTaskExcuted** — write a targeted test:
1. Create Stars stream with `executeEndTaskid_ = MAX_UINT16_NUM`
2. Call `IsTaskExcuted(MAX_UINT16_NUM, 40000)` — current returns true (via TASK_ID_GEQ circular math), proposed returns false (via IsWaitFinish sentinel)
3. Verify which behavior is correct by checking how callers handle the result
4. If the false-positive is actually a bug → safe to change → eliminate
5. If callers depend on the true → keep

**B. Counting Notify (4 overrides)** — decision needed:
- **If yes:** Move `cntNotifyId_` (uint32_t), `recordVersion_` (Atomic<uint32_t>), `cntNotifyInfoLock_` (mutex) to Stream. ~52 bytes per stream. Eliminates 4 overrides.
- **If no:** Keep as virtual hooks. Already clean. 0 extra bytes.
- **Recommendation:** Keep as virtual hooks. The 4 overrides are small, self-contained, and David-only. Moving a mutex to every Stream for a feature only David uses is the wrong trade-off.

### Tier 3: Close out and document

Update these documents after execution:
- `MASTER_PLAN.md` — revise Phase 2 targets to match reality
- `session_state.md` — current progress
- `phase_2_override_reduction/plan.md` — mark all items with final disposition

---

## 4. Acceptance Criteria

- [ ] JudgeTaskFinish override eliminated (31→30)
- [ ] Build passes (`bash tests/build_ut.sh -u`)
- [ ] DavidStreamTest 41/41, David API 329/329, XpuStreamTest 16/16
- [ ] IsTaskExcuted investigation documented (eliminate or close with rationale)
- [ ] CntNotify decision documented
- [ ] MASTER_PLAN.md updated with revised Phase 2 targets
- [ ] session_state.md updated
- [ ] Phase 2 plan marked with final dispositions for all original candidates
