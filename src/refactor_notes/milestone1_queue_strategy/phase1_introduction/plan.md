# Phase 1: Queue Strategy Pattern Introduction — Detailed Plan

## CRITICAL: ZERO BEHAVIORAL CHANGE

**This is a PURE EXTRACTION refactoring.**

The experimental repo (runtime-dev_01202026_stream_consolidation) lost David-specific behaviors:
1. Lost postproc-only enqueue filtering → reclaimer traversed extra entries
2. Lost taskResTail three-way guard → lost RT_ERROR_INVALID_VALUE defensive path

**THIS IMPLEMENTATION MUST:**
- Produce IDENTICAL enqueue behavior (same tasks in queue)
- Produce IDENTICAL dequeue behavior (same comparison logic, same error codes)
- Pass ALL 6,895 tests with ZERO failures at every commit

**Verification at every phase:**
```bash
bash tests/build_ut.sh -u          # Full suite
# Expected: 6,895 tests, 0 failures
```

---

## Phase 0: Baseline Check (PREREQUISITE)

Before any code changes, establish a baseline:

1. **Build all UTs**: `bash tests/build_ut.sh -u`
2. **Run with timeout**: Each test binary gets 120s max execution time
3. **Record pre-existing issues** in `pre_existing_failed_ut.md`:
   - Failed tests
   - Hanging tests (>120s)
   - Segfaulting tests
   - Disabled tests
4. **Commit baseline** before starting Phase 1A

**Known pre-existing issues (from .claude/CLAUDE)**:
- `runtime_utest`: Timeout during teardown (CloudV2StarsEngineTest)
- `runtime_utest_task_david` (910_95): Hang on process exit after 202 tests pass
- `acl_rt_impl`: Linker error (JsonParser symbols)
- `runtime_utest_task_v201`: Linker error (ProfStop symbols)

---

## Overview

Introduce ITaskQueueStrategy interface and two implementations to encapsulate public queue management, then integrate into Stream replacing the current inline logic.

---

## Phase 1A: Interface + StandardTaskQueueStrategy (~150 LOC)

### Files to Create
- `src/runtime/feature/src/stream/task_queue_strategy.hpp` — Interface definition
- `src/runtime/feature/src/stream/standard_task_queue_strategy.hpp` — Stars implementation (header-only)

### Interface Design

**Design Principle (Lesson 5)**: Strategy receives only what it needs — NO `Stream*` back-pointer, NO friend access to 15+ members.

```cpp
namespace cce::runtime {

class ITaskQueueStrategy {
public:
    virtual ~ITaskQueueStrategy() = default;

    // Initialize with buffer, size, and mutex reference
    // Note: Mutex passed by reference because lock is acquired INSIDE Enqueue/GetHead
    virtual void Initialize(uint32_t* buffer, uint16_t size, std::mutex& mutex) = 0;

    // Enqueue a task (returns RT_ERROR_STREAM_FULL if full)
    // Note: Task contains id, pos, needPostProc — strategy uses what it needs
    // Note: Lock is acquired INSIDE this method (preserves current behavior)
    virtual rtError_t Enqueue(const TaskInfo* task, int32_t streamId) = 0;

    // Get next task to dequeue (returns RT_ERROR_STREAM_EMPTY if empty)
    // For Stars: tailTaskId is the current completion marker
    // For David: tailTaskId is compared against taskResTail (set via SetTaskResTail)
    // Note: Lock is acquired INSIDE this method (preserves current behavior)
    virtual rtError_t GetHead(uint16_t tailTaskId, uint16_t* delTaskId, int32_t streamId) = 0;

    // Advance head after successful dequeue
    // Note: Caller should hold lock (called inside locked section)
    virtual void PopHead(int32_t streamId) = 0;

    // Check if queue is empty (lock-free, uses atomic or caller holds lock)
    virtual bool IsEmpty() const = 0;

    // DFX: dump queue state
    virtual void DumpState(int32_t streamId) const = 0;

    // David-specific: set taskResTail for three-way comparison (no-op in Standard)
    virtual void SetTaskResTail(uint32_t taskResTail) {}
};

} // namespace cce::runtime
```

**Key Design Decisions (from Lesson 5 + Lock Analysis)**:
1. NO `Stream*` member — strategy is decoupled
2. Buffer + size + mutex passed at Initialize — strategy owns indices, not buffer
3. **Mutex passed by reference** — lock acquired INSIDE Enqueue/GetHead (preserves current behavior)
4. `SetTaskResTail()` with default no-op — keeps interface clean for Standard
5. `streamId` passed per-call for logging — no stored context

### StandardTaskQueueStrategy Implementation
- Store: `uint32_t* buffer_`, `uint16_t size_`, `uint32_t head_`, `uint32_t tail_`
- Enqueue: `buffer_[tail_ % size_] = task->id; tail_ = (tail_ + 1) % size_`
- GetHead: Use `TASK_ID_GT(relTaskId, tailTaskId)` for wrap-around comparison
- PopHead: `head_ = (head_ + 1) % size_`

### Acceptance Criteria (1A)
- [ ] Interface compiles cleanly
- [ ] StandardTaskQueueStrategy unit test passes
- [ ] No changes to Stream yet

---

## Phase 1B: RingBufferTaskQueueStrategy (~150 LOC)

### Files to Create
- `src/runtime/feature/src/stream/ringbuffer_task_queue_strategy.hpp` — David implementation

### RingBufferTaskQueueStrategy Implementation

**CRITICAL: Lessons from Experimental Review**
The experimental repo lost two David-specific behaviors. This implementation MUST preserve them:

1. **Enqueue filter**: Only accept `task->needPostProc == true` (Lesson 1)
2. **Dequeue guard**: Three-way comparison with `taskResTail` + `RT_ERROR_INVALID_VALUE` on equality (Lesson 2)

Key differences from Standard:
| Aspect | Standard | RingBuffer |
|--------|----------|------------|
| Enqueue filter | All tasks | `needPostProc == true` only |
| Stored value | `task->id` | `task->id` (id==pos on David) |
| GetHead comparison | `TASK_ID_GT` (int16 wrap) | Linear + taskResTail guard |
| Equality case | N/A | `RT_ERROR_INVALID_VALUE` |

### taskResTail Access Design

**Design Decision**: How to provide `taskResTail` to GetHead?
- (A) Add `taskResTail` parameter to interface — pollutes Stars path
- (B) Store via `SetTaskResTail()` before GetHead — keeps interface clean
- (C) Strategy holds `TaskResManageDavid*` — tight coupling

**Chosen**: Option (B) — `SetTaskResTail(uint32_t)` as no-op in Standard, functional in RingBuffer.

```cpp
class ITaskQueueStrategy {
    // ...
    virtual void SetTaskResTail(uint32_t taskResTail) {}  // No-op default
};

class RingBufferTaskQueueStrategy : public ITaskQueueStrategy {
    uint32_t taskResTail_{0};
    void SetTaskResTail(uint32_t taskResTail) override { taskResTail_ = taskResTail; }
    // GetHead uses taskResTail_ for three-way comparison
};
```

### Three-Way Guard Implementation

```cpp
rtError_t GetHead(uint16_t tailTaskId, uint16_t* delTaskId, int32_t streamId) override {
    // ... lock, get relTaskPos from buffer ...

    if (tailTaskId < taskResTail_) {
        if (tailTaskId >= relTaskPos || relTaskPos > taskResTail_) {
            *delTaskId = relTaskPos;
            return RT_ERROR_NONE;
        }
        return RT_ERROR_STREAM_INVALID;
    } else if (tailTaskId > taskResTail_) {
        if (relTaskPos <= tailTaskId && relTaskPos > taskResTail_) {
            *delTaskId = relTaskPos;
            return RT_ERROR_NONE;
        }
        return RT_ERROR_STREAM_INVALID;
    } else {
        // CRITICAL: Preserve this defensive guard (Lesson 2)
        return RT_ERROR_INVALID_VALUE;
    }
}
```

### Acceptance Criteria (1B)
- [ ] RingBufferTaskQueueStrategy unit test passes
- [ ] **Postproc-only filtering verified** (Lesson 1)
- [ ] Position-based comparison verified with boundary values
- [ ] **Three-way taskResTail guard verified** (Lesson 2)
- [ ] **RT_ERROR_INVALID_VALUE on equality verified** (Lesson 2)

---

## Phase 1C: Factory + Stream Integration (~200 LOC)

### Files to Modify
- `src/runtime/feature/src/stream/stream.hpp` — Add strategy member
- `src/runtime/feature/src/stream/stream.cc` — Replace inline queue logic with strategy calls

### Files to Create
- `src/runtime/feature/src/stream/task_queue_strategy_factory.hpp` — Factory

### Factory Design
```cpp
class TaskQueueStrategyFactory {
public:
    static std::unique_ptr<ITaskQueueStrategy> Create(const Device* device);
};
```

Factory uses `device->IsDavidPlatform()` internally — this is the ONLY place with platform check.

### Stream Integration Points

| Stream Method | Current Implementation | New Implementation |
|---------------|----------------------|-------------------|
| `Stream::AddTaskToList` | Inline enqueue logic | `queueStrategy_->Enqueue(task, streamId_)` |
| `Stream::StarsGetPublicTaskHead` | Inline dequeue logic | `queueStrategy_->GetHead(tailTaskId, delTaskId, streamId_)` |
| `DavidUpdatePublicQueue` | In DavidStream | `queueStrategy_->PopHead(streamId_)` |

### Member Addition to Stream
```cpp
protected:
    std::unique_ptr<ITaskQueueStrategy> queueStrategy_;
```

### Acceptance Criteria (1C)
- [ ] Stream compiles with new strategy member
- [ ] All existing tests pass
- [ ] DavidStream still works via base class strategy (temporarily)

---

## Phase 1D: Remove DavidStream Queue Overrides (~100 LOC removed)

### Files to Modify
- `src/runtime/feature/src/stream/stream_david.hpp` — Remove override declarations
- `src/runtime/feature/src/stream/stream_david.cc` — Remove override implementations
- Remove `publicQueueHead_`, `publicQueueTail_` members (now in strategy)

### Overrides to Remove
1. `DavidStream::AddTaskToList` — Base Stream now uses RingBufferTaskQueueStrategy
2. `DavidStream::StarsGetPublicTaskHead` — Base Stream now uses RingBufferTaskQueueStrategy
3. `DavidStream::DavidUpdatePublicQueue` — May keep or convert to strategy call

### Acceptance Criteria (1D)
- [ ] All 6,895 tests pass
- [ ] DavidStream queue override count reduced by 2-3
- [ ] No behavioral regressions on David platform tests

---

## CMakeLists Updates Required

Add new headers/sources to:
1. `src/runtime/feature/runtime.cmake`
2. `src/runtime/feature/tiny.cmake`
3. `tests/ut/runtime/runtime/CMakeLists.txt`
4. `tests/ut/runtime/runtime/test/platform/910B/CMakeLists.txt` (if separate list)

---

## Test Strategy

### New Unit Tests
- `tests/ut/runtime/runtime/test/stream/task_queue_strategy_test.cpp`
  - StandardTaskQueueStrategy: basic enqueue/dequeue, wrap-around at UINT16 boundary
  - RingBufferTaskQueueStrategy: postproc filter, position comparison, taskResTail guard

### Regression Tests
```bash
# Module-level
bash tests/build_ut.sh -u runtime

# Full suite
bash tests/build_ut.sh -u
```

---

## Risk Assessment

| Risk | Mitigation |
|------|------------|
| **Lost postproc-only filter** (Lesson 1) | RingBufferStrategy explicitly checks `needPostProc == true` |
| **Lost taskResTail guard** (Lesson 2) | Preserve three-way comparison with RT_ERROR_INVALID_VALUE |
| David position vs ID confusion | Both store `task->id`; id==pos on David (pool design) |
| TASK_ID_GT wrap semantics lost | Unit test with MAX_UINT16_NUM - 1 → 0 boundary |
| taskResTail availability | DavidStream sets via SetTaskResTail before recycle |
| Lock ordering violation | Strategy receives mutex reference at Init, acquires lock inside Enqueue/GetHead |
| **Deep friend access** (Lesson 5) | Narrow interface: buffer+size at Init, no Stream* stored |
| **No isolated tests** (Lesson 7) | Create dedicated strategy unit tests, not just Stream integration |

---

## Commit Plan

| Commit | Content | Estimated LOC |
|--------|---------|---------------|
| 1A | Interface + StandardTaskQueueStrategy + UT | ~180 |
| 1B | RingBufferTaskQueueStrategy + UT | ~180 |
| 1C | Factory + Stream integration | ~250 |
| 1D | Remove DavidStream overrides | ~-100 (deletion) |

Total new production code: ~500 LOC (spread across 4 commits, each ≤300 LOC)
