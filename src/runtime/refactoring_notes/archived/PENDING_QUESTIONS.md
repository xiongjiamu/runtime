# Pending Questions

Questions that need answers from human engineers, hardware team, or further investigation.

**Format:**
```
### Q[N]: [Short title]
- **Asked:** YYYY-MM-DD
- **Status:** 🔴 BLOCKING / 🟡 WAITING / 🟢 ANSWERED
- **Needed from:** [who can answer]
- **Context:** [why we need this]
- **Answer:** [when resolved]
```

---

## Active Questions

### Q1: David SQE Format Compatibility

- **Asked:** 2026-02-06
- **Status:** 🔴 BLOCKING (blocks David Path Unification)
- **Needed from:** Hardware team / NPU driver team
- **Context:** 
  - David kernel launches currently use `rtDavidSqe_t` format via `ToConstructDavidSqe()`
  - Stars kernel launches use `rtStarsSqe_t` format via `ToConstructSqe()`
  - If we unify paths, does David hardware accept Stars SQE format?
  - Or does David require its own SQE format?
- **Why it matters:**
  - If compatible → Phase 2 (delete overrides) is simpler
  - If incompatible → must fix `CreateSubmitPipeline` to use `DavidSubmitPipeline` for David
- **Files to examine:**
  - `inc/stars/stars.hpp:451` — `rtStarsSqe_t` definition
  - `inc/sqe/v200_base/stars_david.hpp:447` — `rtDavidSqe_t` definition
- **Answer:** (pending)

---

### Q2: Why was isDavidPlatform added to CreateSubmitPipeline?

- **Asked:** 2026-02-06
- **Status:** 🟡 WAITING (not blocking, but curious)
- **Needed from:** Git history / original author
- **Context:**
  - `CreateSubmitPipeline(bool isStarsPlatform, bool isDavidPlatform)` has `isDavidPlatform` parameter
  - But it's marked `UNUSED(isDavidPlatform)` and never used
  - Someone added the parameter intentionally — why?
- **How to investigate:**
  - `git log -p -- src/runtime/feature/src/task/task_submit_pipeline.cc`
  - Look for commit that added the parameter
- **Answer:** (pending)

---

## Answered Questions

(None yet — move questions here when resolved)

---

## How to Use This File

1. **When you hit a blocker:** Add a question with context
2. **When investigating:** Update status to 🟡 WAITING
3. **When human helps:** They can answer directly in this file
4. **When resolved:** Move to "Answered Questions" section with the answer
5. **Reference in plans:** Link to Q[N] when a task is blocked

---

*Last updated: 2026-02-08*
