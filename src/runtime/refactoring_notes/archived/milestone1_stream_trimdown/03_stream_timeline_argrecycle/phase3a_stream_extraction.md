# Phase 3A: Stream Base Class Slimdown — Timeline & ArgRecycle Extraction

**Date:** 2026-02-02  
**Author:** claude_coder (OpenClaw)  
**Risk Level:** LOW — Minimal blast radius, no virtual dispatch changes

---

## 1. Summary

Extracted two self-contained responsibility clusters from the Stream god class (4,686 LOC, ~105 data members) into focused helper classes:

1. **StreamTimeline** — Per-stream timeline slot management for event synchronization
2. **StreamArgRecycleManager** — Ring buffer for deferred argument release

Both extractions preserve the existing public API via inline forwarding wrappers on Stream. No external callers need modification (verified: 2 callers for Timeline, 5 callers for ArgRecycle).

---

## 2. StreamTimeline Extraction

### What Moved
| Item | From | To |
|------|------|----|
| `AcquireTimeline()` | stream.cc (40 LOC) | stream_timeline.cc |
| `ReleaseTimeline()` | stream.cc (20 LOC) | stream_timeline.cc |
| `GetTimelineValue()` | stream.cc (25 LOC) | stream_timeline.cc |
| `Destroy()` (new) | destructor inline in stream.cc | stream_timeline.cc |
| `timelineMutex_` | stream.hpp private | stream_timeline.hpp private |
| `timelineOffset_` | stream.hpp private | stream_timeline.hpp private |
| `timelineAddr_` | stream.hpp private | stream_timeline.hpp private |
| `timelineBase_` | stream.hpp private | stream_timeline.hpp private |

### Forwarding Wrappers (stream.hpp, inline)
```cpp
rtError_t AcquireTimeline(uint64_t &base, uint32_t &offset) {
    return timeline_.AcquireTimeline(device_, streamId_, base, offset);
}
rtError_t ReleaseTimeline(const uint64_t base, const uint32_t offset) {
    return timeline_.ReleaseTimeline(streamId_, base, offset);
}
uint64_t GetTimelineValue(const uint64_t base, const uint32_t offset) {
    return timeline_.GetTimelineValue(device_, streamId_, base, offset);
}
```

### Dependencies
- StreamTimeline needs `Device*` (for `Driver_()`, `Id_()`) and `streamId` (for logging)
- Both passed as parameters, no stored back-pointer needed

### External Callers (unchanged)
- `src/runtime/feature/src/event/event.cc` — `GetTimelineValue()`
- `src/runtime/feature/src/task/task_info/event_task.cc` — `AcquireTimeline()`, `ReleaseTimeline()`, `GetTimelineValue()`

### Test Impact
- `rt_utest_stream.cc:1989` — Updated from `stream->timelineOffset_.insert(0)` to `stream->timeline_.timelineOffset_.insert(0)` (test uses `-fno-access-control`)

---

## 3. StreamArgRecycleManager Extraction

### What Moved
| Item | From | To |
|------|------|----|
| Ring buffer data structure | stream.hpp public | stream_arg_recycle_manager.hpp private |
| `CreateArgRecycleList()` | stream.cc (25 LOC) | `Create()` in manager |
| `DestroyArgRecycleList()` | stream.cc (12 LOC) | `Destroy()` in manager |
| `GetNextRecycleArg()` | stream.cc (15 LOC) | `Dequeue()` in manager |
| `argRecycleList_` | stream.hpp public | manager private |
| `argRecycleListSize_` | stream.hpp public | manager private |
| `argRecycleListHead_` | stream.hpp public | manager private |
| `argRecycleListTail_` | stream.hpp public | manager private |
| `argRecycleListMutex_` | stream.hpp public | manager private |

### What Stayed on Stream (virtual methods)
- `AddArgToRecycleList()` — virtual, overridden by DavidStream (different task type handling)
- `ProcArgRecycleList()` — virtual, overridden by DavidStream (different release mechanism)

Both were updated to use the manager's `Lock()/GetTailEntry()/AdvanceTail()/Unlock()` and `Dequeue()` primitives instead of directly accessing the ring buffer.

### Manager API
```cpp
class StreamArgRecycleManager {
    rtError_t Create(uint32_t size);     // Allocate ring buffer
    void Destroy();                       // Free ring buffer
    bool IsFull() const;                 // Check capacity
    bool HasPending() const;             // Check non-empty
    RecycleArgs *GetTailEntry();         // Get slot for enqueue (caller holds lock)
    void AdvanceTail();                  // Commit enqueue (caller holds lock)
    RecycleArgs *Dequeue();              // Dequeue from head (self-locking)
    void Lock() / Unlock();             // Manual lock for check+enqueue atomicity
    bool IsInitialized() const;          // Check if buffer allocated
};
```

### DavidStream Updates
- `DavidStream::AddArgToRecycleList()` — now uses `ArgRecycleManager().Lock()/GetTailEntry()/AdvanceTail()/Unlock()` instead of raw member access
- `DavidStream::ProcArgRecycleList()` — unchanged (already used `GetNextRecycleArg()`)
- `DavidStream::~DavidStream()` — changed `DestroyArgRecycleList(argRecycleListSize_)` to `argRecycleManager_.Destroy()`
- `DavidStream::ResClear()` — changed `argRecycleListHead_ != argRecycleListTail_` to `argRecycleManager_.HasPending()`

### External Callers (unchanged)
- `engine.cc:471` — `AddArgToRecycleList()` (virtual dispatch)
- `engine.cc:1197,1200` — `ProcArgRecycleList()` (virtual dispatch)
- `task_recycle.cc:315` — `ProcArgRecycleList()`
- `task_recycle_common_base.cc:132` — `AddArgToRecycleList()`

---

## 4. Build System Changes

### New Files
| File | LOC | Purpose |
|------|-----|---------|
| `src/runtime/feature/src/stream/stream_timeline.hpp` | 60 | StreamTimeline class declaration |
| `src/runtime/feature/src/stream/stream_timeline.cc` | 110 | StreamTimeline implementation |
| `src/runtime/feature/src/stream/stream_arg_recycle_manager.hpp` | 70 | StreamArgRecycleManager declaration |
| `src/runtime/feature/src/stream/stream_arg_recycle_manager.cc` | 95 | StreamArgRecycleManager implementation |

### Modified CMake Files
- `src/runtime/feature/runtime.cmake` — Added both .cc files to `libruntime_stream_common_src_files`
- `src/runtime/feature/tiny.cmake` — Added both .cc files to `libruntime_stream_common_src_files`
- `tests/ut/runtime/runtime/CMakeLists.txt` — Added both .cc files to `runtimeut_common_src_stream_list`

---

## 5. Code Metrics

| Metric | Before | After | Delta |
|--------|--------|-------|-------|
| stream.hpp LOC | 1,524 | ~1,510 | -14 (data members removed, includes added) |
| stream.cc LOC | 4,686 | ~4,480 | -206 (methods removed, comments added) |
| stream.hpp data members | ~105 | ~98 | -7 (4 timeline + 5 argRecycle → 2 composed objects) |
| New files | 0 | 4 | +4 (2 .hpp + 2 .cc) |
| New LOC | 0 | ~335 | +335 (includes boilerplate headers) |
| Net stream reduction | — | — | ~200 LOC moved out |

---

## 6. Test Results

- **69 UT binaries executed** (13 runtime + 56 other)
- **6,895 tests passed, 0 failures**
- **1 pre-existing timeout**: `runtime_utest` binary times out at 120s due to commented-out CloudV2StarsEngineTest hangs (same as baseline)
- **No new regressions introduced**

---

## 7. Risk Assessment

### What Could Go Wrong
1. **Lock ordering** — StreamArgRecycleManager introduces `Lock()/Unlock()` as public API. Callers (Stream::AddArgToRecycleList, DavidStream::AddArgToRecycleList) must not hold other stream mutexes while calling these. **Verified**: both callers acquire only the arg recycle lock, matching pre-extraction behavior.

2. **Composition vs inheritance** — StreamTimeline is held by value. If Stream is ever copied/moved (it currently isn't — inherits from NoCopy), the mutex inside StreamTimeline would prevent it. **Mitigated**: StreamTimeline is explicitly non-copyable/non-movable.

3. **DavidStream raw member access** — DavidStream previously accessed `argRecycleList_`, `argRecycleListHead_`, etc. directly (public members). Now goes through manager. **Verified**: all 3 access points updated and tested.

### What Went Right
- Zero blast radius on external callers — all 7 external call sites unchanged
- Clean forwarding wrappers — no performance regression (inline)
- DavidStream virtual overrides preserved exactly

---

## 8. Next Steps (Phase 3B)

Per the plan in `phase3_stream_slimdown_plan.md`:
- **Extract StreamDfxHelper** (~400 LOC, 5 external callers, LOW-MEDIUM risk)
- **Extract StreamCaptureManager** (~250 LOC, 17 external callers, MEDIUM risk)
- Gate: Run full test suite, regression test capture/graph flows
