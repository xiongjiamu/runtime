# MASTER_PLAN: Stream Queue Management Refactoring

## CRITICAL PRINCIPLE: ZERO BEHAVIORAL CHANGE

**THIS IS A PURE EXTRACTION REFACTORING.**

The strategy pattern introduction MUST preserve **exact behavioral equivalence** with the current implementation. This means:

1. **Same enqueue filtering**: David only enqueues `needPostProc == true` tasks → strategy MUST do the same
2. **Same dequeue algorithm**: David uses three-way `taskResTail` comparison → strategy MUST do the same
3. **Same error codes**: David returns `RT_ERROR_INVALID_VALUE` on `tailTaskId == taskResTail` → strategy MUST do the same
4. **Same lock semantics**: Same mutex usage patterns
5. **Same traversal behavior**: Reclaimer sees identical queue contents

**The experimental repo FAILED this principle** — it lost David-specific behaviors. This implementation will NOT repeat that mistake.

**Verification**: Every phase must run the full UT suite (~2,200 tests across 21 binaries) and verify zero behavioral regressions. (Note: original 6,895 figure was stale; actual buildable test count verified at 2,200.)

---

## Project Vision

Transform the monolithic Stream class's queue management from inheritance-based polymorphism to **composition with strategy pattern**, enabling:
1. Clean separation of queue algorithms from stream lifecycle
2. Elimination of DavidStream queue-related virtual overrides
3. Foundation for future feature-driven platform abstraction

## Architectural Principle: Composable Extraction, Not Premature Merging

**The goal is to extract concerns into composable, self-contained pieces — like Lego blocks — that can be assembled for complex applications with manageable complexity.**

This means:
- **DO** extract queue algorithms, lifecycle concerns, and platform behaviors into separate components
- **DO NOT** merge DavidStream into Stream or flatten the class hierarchy prematurely
- Each extracted component should be independently testable and composable
- The Stream/DavidStream/XpuStream class hierarchy remains intact; what changes is how their internal concerns are organized
- Complexity is managed by making each piece small and understandable, not by reducing the number of pieces

## Current State (Baseline)

- **Stream**: 1,530 lines header, 4,742 lines impl, ~130 data members, 65 virtual methods
- **DavidStream**: 114 lines header, 1,176 lines impl, 39 virtual overrides
- **Queue structures**: 3 distinct queues embedded in Stream, DavidStream shadows indices

## Design Principles

1. **Composition over Inheritance** — Extract queue logic into strategy objects
2. **Zero external caller changes** — Stream API unchanged, forwarding wrappers
3. **Platform isolation** — No `if (IsStarsPlatform)` in strategy implementations
4. **Incremental migration** — One queue at a time, maintain test baseline

## Milestone Roadmap

### Milestone 1: Queue Strategy Pattern Introduction
**Goal**: Introduce ITaskQueueStrategy interface and extract public queue management

| Phase | Description | Target LOC | Actual LOC | Status |
|-------|-------------|------------|------------|--------|
| 1A | Interface + StandardTaskQueueStrategy | ≤200 | 199 prod + 234 test | DONE (bb78bf1) |
| 1B | RingBufferTaskQueueStrategy (David) | ≤200 | 165 prod + 237 test | DONE (806c49d) |
| 1C | Factory + Stream integration | ≤300 | 53 prod + 0 test | DONE (9c0d77f) |
| 1D | David/Xpu integration + override removal | ≤200 | +64/-153 prod (net -89), +64 test | DONE |

**Status: COMPLETED**

**Success Criteria** (all met):
- All ~2,200 tests pass across 21 binaries (zero new regressions) — VERIFIED
- DavidStream::AddTaskToList override removed — DONE (base class + RingBuffer strategy)
- XpuStream::AddTaskToList override removed — DONE
- DavidStream::StarsGetPublicTaskHead thinned to 5-line wrapper — DONE
- XpuStream::StarsGetPublicTaskHead thinned to 5-line wrapper — DONE
- DavidStream::DavidUpdatePublicQueue thinned to 5-line wrapper — DONE
- XpuStream::DavidUpdatePublicQueue thinned to 5-line wrapper — DONE
- No external caller changes — VERIFIED
- 31 strategy unit tests (12 Standard + 19 RingBuffer) — ALL PASS

### Milestone 2: Davinci Queue Extraction — DEFERRED

**Status**: Deferred (2026-02-06)

**Original scope**: Extract davinciTaskList_ management to separate strategy/component.

**Justification for deferral**:

The davinci queue was analyzed in detail and found to be low-value for extraction at this time:

1. **Single algorithm, no variants**: Unlike the public queue (which needed two strategies for Stars vs David), the davinci queue has exactly one algorithm — a simple ring buffer with TASK_ID_GT comparison. No platform-specific variants exist.
2. **Stars-only, no overrides**: `isSupportASyncRecycle_` is always false for David/Xpu. The davinci queue lives entirely in the base Stream class with zero subclass overrides.
3. **Small, contained footprint**: 5 data members, ~60 lines of queue logic across 3 methods (enqueue in AddTaskToList, dequeue in TryDelDavinciRecordedTask, batch finalize in BatchDelDavinciRecordedTask). The DFX logging reads indices directly.
4. **No architectural impediment**: The davinci queue's presence in Stream does not block any other refactoring. It doesn't create override proliferation or hidden semantic differences across platforms.
5. **Cost vs benefit**: Extracting it would add a new class (~80 LOC) to replace ~60 LOC of inline code, with no reduction in complexity or improvement in testability. The existing code is already simple and correct.

**If revisited**: Create a concrete `DavinciTaskQueue` class (no interface needed). Stream holds `unique_ptr<DavinciTaskQueue>`, created only when `isSupportASyncRecycle_` is true. External callers (engine.cc) continue calling Stream methods unchanged.

### Milestone 3: Feature-Driven Factory
**Goal**: Replace platform identity checks with feature capability queries where appropriate.

**Status**: Tier 1 COMPLETE. Tier 2 pending.

**Audit findings** (see `milestone3_feature_driven/audit.md`):
- 20 platform identity checks in stream subsystem, 13 feature checks, 1 TS feature check
- 11 checks are GENUINE_PLATFORM (SQ/CQ hardware architecture) — keep as-is
- 7 checks are REPLACEABLE_NEW (behavior toggles that could be feature flags) — candidates
- 3 checks are HYBRID (partially capability-driven already) — defer

**Tier 1 implementation** (see `milestone3_feature_driven/tier1_implementation.md`):
- 3 new feature flags: `RT_FEATURE_STREAM_RING_BUFFER_QUEUE`, `RT_FEATURE_STREAM_LOCAL_FAIL_MODE`, `RT_FEATURE_STREAM_ALWAYS_TASK_RES`
- Queue strategy factory made feature-driven (bool overload + 3 call sites replaced)
- P1 (CreateStreamTaskRes) and P11 (SetFailMode) replaced with IsSupportFeature()
- Registered across 10 platform dev_info_reg.cc files with bilateral verification
- 2,066 tests passed, 0 new failures

**Tier 2: Synchronize/Query family — DEFERRED**

Candidates: P5 (Synchronize), P6 (Query), P7 (QueryWaitTask), P10 (GetLastFinishTaskId) — 4 checks replaceable with 1 feature flag `RT_FEATURE_STREAM_DIRECT_SQ_SYNC`.

Justification for deferral:
1. **Project vision fulfilled**: All 3 original goals (queue separation, override elimination, feature-driven foundation) are delivered by M1 + M3 Tier 1.
2. **Pattern proven**: Tier 1 demonstrates the feature-flag replacement pattern end-to-end (3 flags, 10 platforms, bilateral verification). Tier 2 is mechanical repetition of the same pattern.
3. **High risk, low architectural return**: The Synchronize/Query methods are the core sync hot path. Replacing their platform checks carries HIGH risk but doesn't unlock any new architectural capability — it's incremental cleanup.
4. **Self-documenting handoff**: The audit document (`audit.md` Section 5, Tier 2) provides exact line numbers, proposed flag name, and platform mapping. Anyone can pick this up later.
5. **Diminishing returns**: After Tier 1, 3 of 7 REPLACEABLE_NEW checks are done. The remaining 4 (plus 1 low-priority DFX check) don't block any downstream work.

**PROJECT STATUS: CLOSED** — All milestones delivered or deferred with documented justification.

---

## Lessons from Experimental Repo (CRITICAL)

The experimental repo (`~/runtime-dev_01202026_stream_consolidation/`) attempted full stream consolidation. Key lessons that MUST guide this implementation:

### Lost Behaviors to Preserve

| # | What was lost | Impact | This implementation |
|---|---------------|--------|---------------------|
| 1 | David postproc-only enqueue | Reclaimer traverses more entries | RingBufferStrategy filters by needPostProc |
| 2 | David taskResTail three-way guard | Lost RT_ERROR_INVALID_VALUE defensive path | Preserve in GetHead implementation |

### Design Debt Identified

1. **Implicit queue semantics**: Same `taskPublicBuff_` has different content contracts per platform
2. **Platform-specific interface names**: `RemoveDavinciTask` violates ISP
3. **Deep friend access**: Strategies accessed 15+ Stream private members

### Validated Architectural Decisions

1. **Keep two strategies**: FIFO (Standard) vs position-based (David) dequeue is genuine difference
2. **Feature-driven infrastructure exists**: 212 feature enum, 214 feature checks vs 119 platform checks
3. **Factory is the only platform identity check**: RingBuffer has zero internal platform checks

---

## Risk Mitigation

1. **Semantic Differences**: Both store task->id, but on David id==pos (explicit assignment at task_david.cc:304)
2. **Dequeue Algorithm**: TASK_ID_GT (int16 wrap) vs position comparison — keep as separate strategies
3. **postProcOnly Optimization**: David only enqueues postproc tasks — RingBufferStrategy MUST preserve this
4. **Defensive Guard**: David's `tailTaskId == taskResTail` returns `RT_ERROR_INVALID_VALUE` — MUST preserve
5. **Interface Coupling**: Define narrow interface, avoid 15+ member friend access

---

## Post-Delivery Analysis: Strategy-Stream Coupling & Mismatch Risk

### Current Scope Limitation

The current strategy pattern extracts **queue algorithms** (enqueue/dequeue logic) but NOT **queue resources** (buffers, head/tail indices, mutexes). Each stream class still owns its own queue state:

| Stream Class | Head/Tail Owned | Strategy Type | Shared State |
|---|---|---|---|
| Stream (V100) | `taskHead_` / `taskTail_` (private, stream.hpp:1400-1401) | Standard | `taskPublicBuff_`, `publicTaskMutex_` |
| DavidStream | `publicQueueHead_` / `publicQueueTail_` (private, stream_david.hpp:103-104) | RingBuffer | Same buffer/mutex from base |
| XpuStream | `publicQueueHead_` / `publicQueueTail_` (protected, stream_xpu.hpp:77-78) | RingBuffer | Same buffer/mutex from base |

The strategy receives external pointers to the caller's head/tail via `Initialize()`. This prevents index divergence with bypass code, but it means the strategy and stream class are **implicitly coupled** — the wrong pairing will silently produce critical failures.

### Strategy Behavioral Contract Differences

| Behavior | StandardTaskQueueStrategy | RingBufferTaskQueueStrategy |
|---|---|---|
| Enqueue filter | All tasks | Only `needPostProc == 1U` |
| GetHead comparison | TASK_ID_GT (int16 wrap-around) | Three-way position vs `taskResTail_` |
| PopFront | No-op (returns STREAM_EMPTY) | Implemented (used by DavidUpdatePublicQueue) |
| SetTaskResTail | No-op | Stores state for GetHead |

### Mismatch Scenario Analysis

**Scenario A: DavidStream + StandardStrategy** (if RING_BUFFER flag missing from a David platform):
1. **Enqueue floods queue** — All tasks enqueued instead of postproc-only → premature queue full, wrong recycler behavior
2. **GetHead uses wrong algorithm** — TASK_ID_GT instead of position comparison; `SetTaskResTail()` context lost (no-op) → tasks recycled out of order or recycling stalls
3. **PopFront is dead** — `DavidUpdatePublicQueue()` calls `PopFront()` which returns STREAM_EMPTY unconditionally → `finishTaskId_` never updates → **task recycling stalls completely → resource exhaustion**

**Scenario B: Base Stream + RingBufferStrategy** (if RING_BUFFER flag mistakenly set on a Stars platform):
1. **Enqueue silently drops tasks** — Only postproc tasks enqueued; rest are lost → resource leak
2. **GetHead with uninitialized taskResTail** — Base Stream never calls `SetTaskResTail()` → `taskResTail_` stays 0 → wrong dequeue decisions; `tailTaskId == 0` returns `RT_ERROR_INVALID_VALUE` which callers don't handle
3. **Bypass methods see mismatched queue** — 6 methods in base Stream directly access `taskHead_`/`taskTail_`/`taskPublicBuff_` assuming all tasks were enqueued → inconsistent state

**Both scenarios**: No immediate crash, but stream becomes non-functional (stall or resource exhaustion).

### Bypass Surface (Code That Accesses Queue State Without Strategy)

| Method | File | Lines | Access Pattern |
|---|---|---|---|
| `TryDelRecordedTask()` | stream.cc | 2038-2091 | Reads head, peeks buffer, advances head |
| `GetPublicTaskHead()` | stream.cc | 2093-2129 | Reads head, peeks buffer |
| `TryDelPublicRecordedTask()` | stream.cc | 3136-3164 | Reads, peeks, advances head |
| `GetRecycleTaskHeadId()` | stream.cc | 2185-2198 | Reads earlyRecycleTaskHead_, peeks buffer |
| `ShowStmDfxInfo()` | stream.cc | ~2817-2900 | DFX logging, reads around head/tail |
| `ResetStreamConstruct()` | stream.cc | 3876-3894 | Resets head/tail to 0 |
| `StarsShowPublicQueueDfxInfo()` | stream_david.cc | 573-599 | DFX logging |
| `ResetDavidStreamConstruct()` | stream_david.cc | 738-741 | Resets head/tail to 0 |

These methods are safe today because the external pointer design ensures strategy and bypass code operate on the same memory locations. But they represent the scope that would need migration for complete queue encapsulation.

### Current Safety Net

The mismatch is prevented solely by **correct platform flag registration**: `RT_FEATURE_STREAM_RING_BUFFER_QUEUE` must be registered on exactly V200+XPU platforms, never on V100. There is no compile-time or runtime assertion. The bilateral verification protocol (documented in `tier1_implementation.md`) is the procedural safeguard.

### Scope Justification for Future Work

Complete queue extraction (strategy owns buffer, indices, mutex, and all access paths) would eliminate the mismatch risk entirely. However, this requires migrating 8 bypass methods and moving buffer allocation into the strategy — a significantly larger scope. See `future_complete_queue_extraction.md` for a draft plan.

## References

- Experimental repo analysis: `~/runtime-dev_01202026_stream_consolidation/src/refactor_notes/`
- Project rules: `.claude/CLAUDE`
- Refactoring skills: `.agent/skills/cann_refactoring_strategy/`
