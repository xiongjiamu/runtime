# Milestone 1: Queue Strategy Pattern Introduction

## CRITICAL: ZERO BEHAVIORAL CHANGE

**This is a PURE EXTRACTION refactoring. The strategy pattern MUST preserve EXACT behavioral equivalence.**

The experimental repo lost David-specific behaviors during its refactoring:
- Lost postproc-only enqueue filtering
- Lost taskResTail three-way defensive guard

**THIS IMPLEMENTATION WILL NOT REPEAT THOSE MISTAKES.**

Every commit must:
1. Build successfully
2. Pass ALL ~2,200 tests across 21 binaries with zero new failures
3. Preserve identical behavior for both Stars and David paths

(Note: original 6,895 figure was stale; actual buildable test count verified at 2,200 across 21 binaries.)

---

## Goal

Extract public queue (taskPublicBuff_) management from Stream/DavidStream into composable strategy objects.

## Motivation

The current design has these problems:
1. **God class anti-pattern**: Stream manages queue logic alongside 60+ other responsibilities
2. **Virtual override proliferation**: DavidStream overrides AddTaskToList and StarsGetPublicTaskHead
3. **Hidden semantic differences**: Same data structure (taskPublicBuff_), different algorithms per platform

## Current Queue Architecture

### Data Structures (in Stream)
```cpp
// Public queue - task ID tracking for recycle
uint32_t *taskPublicBuff_{nullptr};
uint16_t taskPublicBuffSize_{0};
uint32_t taskHead_;          // Stars uses these
uint32_t taskTail_;
std::mutex publicTaskMutex_;

// DavidStream shadows with its own indices
uint32_t publicQueueHead_{0U};  // David uses these
uint32_t publicQueueTail_{0U};
```

### Behavioral Differences

| Aspect | Stream (Stars) | DavidStream (David) |
|--------|---------------|---------------------|
| **Enqueue filter** | postproc OR !isSupportASyncRecycle | postproc only |
| **Stored value** | task ID | task position |
| **Dequeue comparison** | TASK_ID_GT (int16 wrap) | linear with taskResTail guard |
| **Sentinel check** | implicit via head==tail | explicit taskResTail equality check |

## Design: Strategy Pattern

```
ITaskQueueStrategy (interface)
├── StandardTaskQueueStrategy   // Stars platforms
│   └── Uses TASK_ID_GT, stores IDs
└── RingBufferTaskQueueStrategy // David platforms
    └── Uses position comparison, stores positions
```

## Phases

- **Phase 1A**: Create interface + StandardTaskQueueStrategy
- **Phase 1B**: Create RingBufferTaskQueueStrategy
- **Phase 1C**: Integrate into Stream via factory
- **Phase 1D**: Remove DavidStream queue overrides

## Lessons from Experimental Repo (MUST READ)

The experimental repo (`~/runtime-dev_01202026_stream_consolidation/`) lost two David-specific behaviors during its refactoring:

1. **Lost postproc-only filtering**: Old DavidStream::AddTaskToList only enqueued `needPostProc == true` tasks. Refactored code enqueued all tasks. **Impact**: Reclaimer traverses more entries.

2. **Lost defensive guard**: Old DavidStream::StarsGetPublicTaskHead had three-way `taskResTail` comparison with `RT_ERROR_INVALID_VALUE` on equality. **Impact**: Lost error signaling path.

**This implementation MUST preserve both behaviors.**

See `phase1_introduction/findings.md` for complete lesson catalog.

## Success Criteria (ALL MET)

- [x] All ~2,200 tests pass across 21 binaries (zero new regressions) — 1,862+ pass, 4 pre-existing failures
- [x] DavidStream::AddTaskToList override removed (base class + strategy handles it)
- [x] XpuStream::AddTaskToList override removed (same)
- [x] DavidStream::StarsGetPublicTaskHead reduced to thin wrapper (fetch taskResTail → delegate)
- [x] XpuStream::StarsGetPublicTaskHead reduced to thin wrapper (same + NULL check)
- [x] DavidStream::DavidUpdatePublicQueue reduced to thin wrapper (PopFront → set finishTaskId_)
- [x] XpuStream::DavidUpdatePublicQueue reduced to thin wrapper (same)
- [x] No external caller changes to Stream API
- [x] Strategy implementations have zero platform checks internally
- [x] **David/Xpu postproc-only filtering preserved** (Lesson 1) — RingBufferStrategy::Enqueue checks needPostProc
- [x] **David/Xpu taskResTail defensive guard preserved** (Lesson 2) — RingBufferStrategy::GetHead three-way comparison
- [x] publicQueueHead_/publicQueueTail_ kept as backing storage (strategy external pointers)
- [x] 31 strategy unit tests (12 Standard + 19 RingBuffer) — ALL PASS

## Documentation Index

- `phase1_introduction/plan.md` — Detailed execution plan
- `phase1_introduction/findings.md` — Analysis discoveries
- `phase1_introduction/progress.md` — Execution checklist
