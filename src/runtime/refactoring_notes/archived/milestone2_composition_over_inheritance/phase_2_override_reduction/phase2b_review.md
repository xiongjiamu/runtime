# Phase 2B Review

**Date:** 2026-02-04  
**Reviewer:** claude_coder (OpenClaw)

---

## Commit: `4d89f8ad` — Phase 2B.1

### Changes Reviewed

| File | Change |
|------|--------|
| `stream.hpp` | 5 inline virtual getters → out-of-line declarations; added `useTaskResMangPositions_` (protected) |
| `stream.cc` | +40 LOC: 5 new method implementations with flag-based routing |
| `stream_david.cc` | –36 LOC: removed 5 override implementations |
| `stream_david.hpp` | –5 lines: removed 5 override declarations |
| `stream_xpu.cc` | –30 LOC: removed 4 override implementations |
| `stream_xpu.hpp` | –4 lines: removed 4 override declarations |

### Correctness Verification

**Behavioral equivalence for each eliminated override:**

| Override | Old David impl | New base impl (David path) | Equivalent? |
|----------|---------------|---------------------------|-------------|
| GetTaskPosHead | `taskResMang_->GetTaskPosHead()`, null → 0 via `COND_RETURN_DEBUG` | `taskResMang_->GetTaskPosHead()`, null → `taskPosHead_.Value()` (0 for uninitialized David) | ✅ Yes |
| GetTaskPosTail | Same as above | Same pattern | ✅ Yes |
| GetPendingNum | `taskResMang_->GetPendingNum()`, null → 0 | `taskResMang_->GetPendingNum()`, null → `pendingNum_.Value()` (0) | ✅ Yes |
| GetCurSqPos | `taskResMang_->GetTaskPosTail()` (no null check) | Same + null fallback | ✅ Yes (safer) |
| GetDelayRecycleTaskSqeNum | `taskResMang_->GetTaskPosTail()`, null → 0 | Same + null fallback to `taskPersistentTail_` (0) | ✅ Yes |

**Stars path preserved:** When `useTaskResMangPositions_ = false` (default), all methods return the original inline values (`taskPosHead_.Value()`, `taskPosTail_.Value()`, `pendingNum_.Value()`, `taskPersistentTail_.Value()`).

**XpuStream equivalence:** XpuStream had identical implementations to DavidStream for all 4 eliminated overrides. Same flag mechanism applies.

### Issues Found and Fixed

1. **🔴 CRITICAL: `useTaskResMangPositions_` was in `private:` section.** DavidStream/XpuStream constructors set it directly. This compiled only because UT builds use `-fno-access-control`. Production builds (`-fvisibility=hidden`, no access override) would fail. **Fixed:** Moved to `protected:`.

2. **🟡 STYLE: Missing blank line** between `EnterFailureAbort()` closing brace and `GetTaskPosHead()`. **Fixed.**

3. **🟡 STYLE: `GetDelayRecycleTaskSqeNum` parameter mismatch.** Header declares `(void)`, implementation had `()`. Functionally equivalent in C++ but inconsistent. **Fixed:** Implementation now uses `(void)`.

### Rule Compliance

| Rule | Status |
|------|--------|
| ≤300 LOC production code | ✅ +40/–66 = net –26 LOC (production only: stream.cc/hpp/david/xpu) |
| ≤10 files | ✅ 7 files (6 production + 1 doc) |
| Full UT pass | ✅ DavidStreamTest 41/41, David API 329/329, XpuStreamTest 16/16 |
| C++17, Google style, 120 cols, 4-space indent | ✅ Verified |
| `_GLIBCXX_USE_CXX11_ABI=0` | ✅ No ABI-affecting changes |
| Document decisions in refactor_notes/ | ✅ phase2b_plan.md updated |

### IsSeparateSendAndRecycle Investigation

**Conclusion: Keep as override. Not safe to merge.**

David adds `((Flags() & (RT_STREAM_AICPU | RT_STREAM_CP_PROCESS_USE)) == 0U)` to the base condition. This is a David-specific hardware constraint.

Evidence against merging:
- Stars streams can have `RT_STREAM_AICPU` flag (verified: `context.cc:3251`, `stream.cc:241`)
- Stars streams can have `RT_STREAM_CP_PROCESS_USE` flag (verified: `context.cc:2665`, `stream.cc:247`)
- Adding David's check to base would make these Stars streams return `false` instead of `true` from `IsSeparateSendAndRecycle()`
- This would disable separate send/recycle for Stars AICPU/CP_PROCESS streams — a behavioral change
- No tests cover this specific scenario (910B tests mock the method)

---

## Phase 2B Summary

### Completed
- **2B.1:** Position/pending routing via `useTaskResMangPositions_` flag (5 David + 4 Xpu overrides eliminated)

### Investigated and Closed
- **IsSeparateSendAndRecycle:** Keep as override (behavioral risk for Stars AICPU streams)

### Phase 2B Final Count
DavidStream overrides: **31** (was 36 entering Phase 2B)

### Cumulative M2 Progress: 39 → 31 (8 DavidStream overrides eliminated)

| Phase | Eliminated | Method |
|-------|-----------|--------|
| 2A.1 | GetAbortStatus | Deleted (redundant) |
| 2A.1 | PrintStmDfxAndCheckDevice | Deleted (base dispatches via virtual) |
| 2A.2 | JudgeHeadTailPos | Base delegates to JudgeTaskFinish |
| 2B.1 | GetTaskPosHead | `useTaskResMangPositions_` flag routing |
| 2B.1 | GetTaskPosTail | Same |
| 2B.1 | GetPendingNum | Same |
| 2B.1 | GetCurSqPos | Same |
| 2B.1 | GetDelayRecycleTaskSqeNum | Same |
