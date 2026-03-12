# Phase 2C: Override Disposition Acceptance

**Date:** 2026-02-04
**Decision:** Accept DavidStream with 29 overrides. No further override reduction.

## Rationale

After eliminating 10 overrides (39→29) through Phases 2A/2B, the remaining 29 fall into well-understood categories:

| Category | Count | Status |
|---|---|---|
| Genuine algorithmic difference | 16 | Cannot reduce without StreamPlatformOps (high cost, questionable benefit) |
| Virtual hook (base=no-op/default) | 7 | Clean inheritance pattern — this IS how it should work |
| David-only feature (CntNotify) | 4 | Moving to Stream costs ~52 bytes/stream for dead data on Stars — not worth it |
| Factory/lifecycle | 2 | Always different (Setup, destructor) |

### Why not StreamPlatformOps?

The 16 "genuine" overrides reflect real differences between Stars and David hardware:
- Different task resource models (ID-based vs position-based)
- Different SQ/CQ management and driver APIs
- Different synchronization/wait semantics
- Different DFX information available

A StreamPlatformOps strategy object would just move the same code into a different class — same complexity, more indirection, zero functional benefit. The inheritance hierarchy is already clean after our Phase 2 work.

### What we achieved in Phase 2

| Metric | Before M2 | After M2 | Change |
|---|---|---|---|
| DavidStream overrides | 39 | 29 | –10 (–26%) |
| dynamic_cast<David*> | 9 | 0 | –9 (–100%) |
| XpuStream overrides | 19 | 15 | –4 (–21%) bonus |
| Bugs found & fixed | 0 | 1 | IsTaskExcuted sentinel bug |

## Decision

**Phase 2 override reduction: CLOSED.**

Proceed to Phase 3: TaskSubmitPipeline activation (the real architectural win).
