# Draft Plan: Complete Queue Extraction (Strategy Owns All State)

## Status: DRAFT — Not approved, not scheduled

## Motivation

The current strategy pattern (M1) extracts **queue algorithms** but not **queue resources**. The strategy receives external pointers to the stream's head/tail indices via `Initialize()`. This creates an implicit coupling: the wrong strategy paired with the wrong stream class produces silent critical failures (see MASTER_PLAN.md "Mismatch Scenario Analysis").

Complete extraction would make the strategy self-contained — owning the buffer, indices, mutex, and all access paths. This eliminates the mismatch risk entirely and enables the strategy to enforce its own invariants.

---

## Current State Analysis

### What the strategy already owns (logic)
- Enqueue algorithm (with platform-specific filtering)
- GetHead/PopHead dequeue algorithm
- PopFront (David-specific atomic peek-and-pop)
- SetTaskResTail (David-specific dequeue context)
- DumpState (diagnostic)

### What the stream still owns (state + bypass access)

**State (5 items per stream class)**:

| Resource | Owner | Used By |
|---|---|---|
| `taskPublicBuff_` (uint32_t*) | Stream (protected, line 1369) | Strategy + 6 bypass methods |
| `taskPublicBuffSize_` (uint16_t) | Stream (protected, line 1370) | Strategy + bypass methods |
| `publicTaskMutex_` (std::mutex) | Stream (protected, line 1376) | Strategy + bypass methods |
| `taskHead_` / `taskTail_` | Stream (private, lines 1400-1401) | StandardStrategy + bypass |
| `publicQueueHead_` / `publicQueueTail_` | David (private, 103-104) / Xpu (protected, 77-78) | RingBufferStrategy + DFX/reset |
| `earlyRecycleTaskHead_` | Stream (private, line 1431) | `TryDelRecordedTask`, `GetRecycleTaskHeadId` |
| `finishTaskId_` | Stream (protected, line 1373) | Set by strategy `PopFront`, read by callers |

**Bypass methods (8 methods that access queue state without going through strategy)**:

| # | Method | File:Lines | What It Does | Complexity |
|---|--------|-----------|--------------|------------|
| B1 | `TryDelRecordedTask()` | stream.cc:2038-2091 | Full dequeue: read head, peek buffer, advance head, set earlyRecycleTaskHead | HIGH — uses TASK_ID_GT, handles wrap |
| B2 | `GetPublicTaskHead()` | stream.cc:2093-2129 | Read-only peek: check head vs tail, read buffer[head] | MEDIUM |
| B3 | `TryDelPublicRecordedTask()` | stream.cc:3136-3164 | Full dequeue: similar to B1 but different caller path | HIGH |
| B4 | `GetRecycleTaskHeadId()` | stream.cc:2185-2198 | Peek using earlyRecycleTaskHead (secondary cursor) | LOW |
| B5 | `ShowStmDfxInfo()` / `DcShowStmDfxInfo()` | stream.cc:~2817-2900 | DFX diagnostic logging | LOW — read-only |
| B6 | `ResetStreamConstruct()` | stream.cc:3876-3894 | Reset head=0, tail=0 | LOW |
| B7 | `StarsShowPublicQueueDfxInfo()` | stream_david.cc:573-599 | David DFX diagnostic logging | LOW — read-only |
| B8 | `ResetDavidStreamConstruct()` | stream_david.cc:738-741 | Reset publicQueueHead=0, publicQueueTail=0 | LOW |

---

## Target Architecture

### Goal
The strategy object owns ALL queue state and provides ALL queue access methods. No stream class directly reads/writes buffer or indices.

### New Interface Methods (additions to ITaskQueueStrategy)

```
// Existing (already in interface):
Initialize(), Enqueue(), GetHead(), PopHead(), PopFront(), IsEmpty(), DumpState(), SetTaskResTail()

// New methods needed:
TryDelRecordedTask(tailTaskId) → rtError_t + taskId out  // Replaces B1
GetPublicTaskHead() → rtError_t + taskId out               // Replaces B2
TryDelPublicRecordedTask(tailTaskId) → rtError_t + taskId  // Replaces B3
GetRecycleTaskHeadId() → rtError_t + taskId out            // Replaces B4
DumpQueueState(logFn)                                       // Replaces B5, B7 (merge DFX)
Reset()                                                     // Replaces B6, B8
GetEarlyRecycleHead() → uint32_t                            // Expose secondary cursor
SetEarlyRecycleHead(uint32_t)                               // Update secondary cursor
GetHead/TailIndex() → uint32_t                              // For callers that need raw index
```

### State Migration

```
// Before (stream owns):
Stream::taskPublicBuff_, taskPublicBuffSize_, publicTaskMutex_
Stream::taskHead_, taskTail_, earlyRecycleTaskHead_
DavidStream::publicQueueHead_, publicQueueTail_

// After (strategy owns):
ITaskQueueStrategy::buffer_, size_, mutex_        // Already stored as pointers → change to owned
ITaskQueueStrategy::head_, tail_                  // Already stored as pointers → change to owned values
ITaskQueueStrategy::earlyRecycleHead_             // NEW: move from Stream
```

### Buffer Allocation Question

Currently `taskPublicBuff_` is allocated in `Stream::Setup()` and freed in `Stream::TearDown()`. Two options:

**Option A: Strategy allocates/frees buffer**
- Strategy's `Initialize()` takes `size` only, allocates internally
- Pro: Full encapsulation
- Con: Allocation context (device memory? host memory?) may require device APIs. The buffer may be allocated from a device-specific memory pool. Need to verify.

**Option B: Strategy receives pre-allocated buffer, owns the pointer**
- Stream allocates buffer, transfers ownership to strategy via `Initialize()`
- Strategy frees in destructor
- Pro: Keeps allocation in stream (where device context is available), strategy manages access
- Con: Partial encapsulation — allocation still external

**Recommendation**: Option B. The buffer allocation is tied to device context and stream lifecycle. Separating allocation from access control is a clean boundary.

---

## Implementation Phases

### Phase E1: Expand interface with bypass-equivalent methods

Add new virtual methods to `ITaskQueueStrategy`:
- `TryDelRecordedTask()`, `GetPublicTaskHead()`, `TryDelPublicRecordedTask()`
- `GetRecycleTaskHeadId()`, `Reset()`, `DumpQueueState()`
- `GetEarlyRecycleHead()`, `SetEarlyRecycleHead()`

Provide default implementations that delegate to the existing head/tail pointers (backwards compatible — no behavioral change).

**Risk**: LOW — additive only, existing code unchanged.

### Phase E2: Implement bypass methods in both strategies

Move the logic from stream.cc's 6 bypass methods into the strategy implementations:
- StandardStrategy gets the TASK_ID_GT versions (from base Stream)
- RingBufferStrategy gets the position-based versions (from David/Xpu)

**Critical**: Each strategy's bypass methods must match the semantics of the stream class that uses it. This is where the coupling is made explicit.

**Risk**: MEDIUM — logic duplication initially, must verify semantic equivalence.

### Phase E3: Replace bypass call sites in stream classes

Replace direct `taskHead_`/`taskPublicBuff_` access in stream.cc with `queueStrategy_->TryDelRecordedTask()` etc.

Similarly replace DavidStream's DFX/reset bypass calls.

**Risk**: HIGH — touches core recycler paths. Full regression required.

### Phase E4: Internalize indices

Change strategy from storing `uint32_t *head_` (pointer to external) to `uint32_t head_` (owned value). Remove head/tail members from Stream, DavidStream, XpuStream.

**Risk**: HIGH — must verify no remaining direct access. The `earlyRecycleTaskHead_` secondary cursor adds complexity.

### Phase E5: Internalize mutex

Move `publicTaskMutex_` ownership into the strategy. All locking goes through strategy methods.

**Risk**: MEDIUM — must verify no external code acquires this mutex directly.

### Phase E6: Buffer ownership transfer

Change `Initialize()` signature to take buffer by ownership (unique_ptr or raw pointer with ownership transfer). Strategy frees in destructor.

**Risk**: MEDIUM — lifecycle management change.

---

## Scope Estimate

| Phase | Files Changed | New LOC | Risk |
|---|---|---|---|
| E1: Interface expansion | 1 (task_queue_strategy.hpp) | ~40 | LOW |
| E2: Strategy implementations | 2 (standard + ringbuffer) | ~200 | MEDIUM |
| E3: Replace bypass calls | 2 (stream.cc + stream_david.cc) | ~30 changed | HIGH |
| E4: Internalize indices | 4 (strategies + stream headers) | ~20 | HIGH |
| E5: Internalize mutex | 3 (strategies + stream.hpp) | ~10 | MEDIUM |
| E6: Buffer ownership | 3 (strategies + stream.cc) | ~20 | MEDIUM |
| Tests | 1 (rt_utest_task_queue_strategy.cc) | ~100 | LOW |
| **Total** | **~10 files** | **~420 LOC** | **HIGH overall** |

---

## Key Risks

1. **earlyRecycleTaskHead_ is a second cursor on the same queue**: This secondary head is used by the early-recycle path (`TryDelRecordedTask`) independently of the primary head. The strategy would need to manage two head cursors, which complicates the interface.

2. **DFX logging reads raw indices for display**: Diagnostic methods format head/tail values for logging. The strategy would need to expose getters, or the DFX methods need to call through the strategy.

3. **ResetStreamConstruct resets more than just queue**: The reset methods (`stream.cc:3876`) reset many other fields beyond head/tail. Only the queue-related resets should migrate to the strategy.

4. **Buffer allocation depends on device context**: `taskPublicBuff_` allocation uses stream-specific sizing from `RT_STREAM_TASK_PUBLIC_BUFF_SIZE`. The strategy would need this constant or receive it as a parameter.

5. **No runtime mismatch assertion today**: Even after complete extraction, a wrong strategy type would still cause behavioral issues (wrong enqueue filter, wrong dequeue algorithm). Complete extraction reduces the blast radius (no bypass code divergence) but doesn't eliminate the semantic mismatch. A runtime assertion (`RING_BUFFER strategy requires SetTaskResTail before GetHead`) would be a stronger safeguard.

---

## Relationship to Current Project

This draft plan is the **natural next step** after the M1 strategy extraction. M1 extracted the algorithm; this plan would extract the resource. Together they would achieve full queue encapsulation.

However, the current design is **safe** as long as the bilateral verification protocol is followed (correct feature flag registration per platform). The mismatch risk is procedural, not architectural — it requires a human error in platform registration to trigger.

**Recommendation**: Defer until there is a concrete need (new platform, new queue variant, or a mismatch incident). The current design is sufficient for the existing platform matrix.

---

## Prerequisites

- M1 (Queue Strategy Pattern) — COMPLETED
- M3 Tier 1 (Feature-Driven Factory) — COMPLETED
- Full understanding of earlyRecycleTaskHead_ usage paths
- Full understanding of taskPublicBuff_ allocation/deallocation lifecycle
