# What's Next: Stream Queue Management Refactoring

## Project Status: CLOSED

All planned milestones are either delivered or deferred with documented justification. This document provides guidance for anyone continuing related work.

---

## Completed Work

| Milestone | Deliverable | Impact |
|-----------|------------|--------|
| M1: Queue Strategy Pattern | ITaskQueueStrategy interface, 2 implementations, factory, integration | DavidStream queue overrides eliminated, queue algorithms composable |
| M2: Davinci Queue Extraction | DEFERRED (documented) | N/A — low value |
| M3 Tier 1: Feature-Driven Factory | 3 feature flags, factory driven by device capabilities, 2 platform checks replaced | Queue strategy selection decoupled from class hierarchy |

## Remaining Candidates (NOT blocking anything)

### Tier 2: Synchronize/Query Family (4 checks)

**What**: Replace `IsStarsPlatform()` with `IsSupportFeature(RT_FEATURE_STREAM_DIRECT_SQ_SYNC)` in:
- P5: `Synchronize` (stream.cc:1685) — Stars uses StarsWaitForTask, non-Stars uses event-based wait
- P6: `Query` (stream.cc:1758) — Stars reads SQ head/tail directly, non-Stars checks pendingNum
- P7: `QueryWaitTask` (stream.cc:2513) — Stars gets last task ID from RTSQ
- P10: `GetLastFinishTaskId` (stream.cc:3562) — Same family as P5

**How**: Follow the exact pattern from Tier 1:
1. Add `RT_FEATURE_STREAM_DIRECT_SQ_SYNC` to `feature_type.h` (before `RT_FEATURE_TYPE_MAX`)
2. Register in all `isStars=true` platform dev_info_reg.cc files (same 9 platforms as `LOCAL_FAIL_MODE`)
3. Replace 4 `IsStarsPlatform()` calls in stream.cc

**Risk**: HIGH — these are core sync hot paths. Thorough regression required.

**Priority**: LOW — doesn't unlock any architectural capability. Mechanical repetition of Tier 1 pattern.

### Tier 3: Low-Priority / Defer

| ID | Check | Rationale to defer |
|----|-------|-------------------|
| P8 | ShowStmDfxInfo | Cosmetic DFX format difference. Zero functional impact. |
| P12/D1 | IsSeparateSendAndRecycle | `IsStarsPlatform()` is an intentional restriction, not a feature proxy. Already partially capability-driven. |
| P13 | Coprocessor MC2 | Already has `CheckFeatureSupport(TS_FEATURE_MC2_ENHANCE)`. Platform check may be redundant but needs TS feature registration verification. |
| S1-S6 | SQ/CQ manage | GENUINE_PLATFORM — hardware architecture (1:1 vs N:1 SQ/CQ mapping, driver API versions). Feature flags cannot meaningfully represent these. |
| P2-P4, P9 | Setup/TearDown/UpdateTaskPosHead | GENUINE_PLATFORM — memory-mapped SQ registers vs shared CQ memory. |

### Davinci Queue Extraction (if revisited)

If the davinci queue needs extraction in the future:
1. Create `DavinciTaskQueue` class (no interface needed — single algorithm)
2. Stream holds `unique_ptr<DavinciTaskQueue>`, created only when `isSupportASyncRecycle_` is true
3. 5 data members, ~60 lines of logic across 3 methods
4. External callers (engine.cc) continue calling Stream methods unchanged

---

## Architecture Guidance

### Composable Extraction Principle
Extract concerns into self-contained Lego blocks. Do NOT merge DavidStream into Stream. Each component should be independently testable.

### Key Files
| File | Purpose |
|------|---------|
| `task_queue_strategy.hpp` | ITaskQueueStrategy interface |
| `standard_task_queue_strategy.hpp` | Stars FIFO queue (TASK_ID_GT comparison) |
| `ringbuffer_task_queue_strategy.hpp` | David/Xpu position-based queue (three-way comparison) |
| `task_queue_strategy_factory.hpp` | Factory with QueueStrategyType + bool overloads |
| `milestone3_feature_driven/audit.md` | Full inventory of 34 check sites with classifications |
| `milestone3_feature_driven/tier1_implementation.md` | Tier 1 implementation details + bilateral verification |

### External Head/Tail Pointer Design
Strategy objects do NOT own index state. They receive `uint32_t &head, &tail` references at `Initialize()` and operate on the caller's actual fields. This prevents index divergence with other code that reads these fields directly.

### Bilateral Verification Protocol
For any new feature flag replacement:
1. List ALL platforms that have `isStars=true` (currently 9)
2. Determine which use V100 (base Stream) vs V200 (DavidStream) via `REGISTER_PLATFORM_LIB_INFO`
3. Register the flag on EXACTLY the platforms where the old check returned the expected value
4. Run full regression (22 binaries, ~2,066 tests)
