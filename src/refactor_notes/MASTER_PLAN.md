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

### Milestone 2: Davinci Queue Extraction (Future)
Extract davinciTaskList_ management to separate strategy/component.

### Milestone 3: Feature-Driven Factory (Future)
Replace platform identity checks with feature capability queries.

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

## References

- Experimental repo analysis: `~/runtime-dev_01202026_stream_consolidation/src/refactor_notes/`
- Project rules: `.claude/CLAUDE`
- Refactoring skills: `.agent/skills/cann_refactoring_strategy/`
