# Pending Questions

Questions that need answers from engineers, hardware team, or further investigation.

---

## Carried Over from P1

### Q1: David SQE Format Compatibility
- **Asked:** 2026-02-06 (P1 project)
- **Status:** BLOCKING (blocks David path unification)
- **Needed from:** Hardware team / NPU driver team
- **Context:**
  - David kernel launches use `rtDavidSqe_t` via `ToConstructDavidSqe()`
  - Stars kernel launches use `rtStarsSqe_t` via `ToConstructSqe()`
  - If we unify paths, does David hardware accept Stars SQE format?
- **Impact:** If compatible → unify paths. If incompatible → dual-path is correct.
- **Files:** `inc/stars/stars.hpp:451`, `inc/sqe/v200_base/stars_david.hpp:447`
- **Answer:** (pending)

### Q2: Why was isDavidPlatform added to CreateSubmitPipeline?
- **Asked:** 2026-02-06 (P1 project)
- **Status:** WAITING (not blocking)
- **Context:** Parameter exists but is `UNUSED()`. Investigate git history.
- **Answer:** (pending)

---

## New Questions

(Add new questions as they arise during this project)
