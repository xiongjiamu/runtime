# Phase 2B Analysis: DavidSendTask Reduction

**Date:** 2026-02-10
**Status:** Analysis

## Current State

- **70 direct DavidSendTask call sites** (excluding comments/docs)
- Each caller manually manages: lock, alloc, init, send, unlock
- `DavidSubmitPipeline` exists but only used via `Engine::SubmitTask`

## Call Site Distribution

| File | Calls | Category |
|------|-------|----------|
| stream_c.cc | 21 | Stream C-API implementations (David-family) |
| model_c.cc | 11 | Model management |
| cond_c.cc | 5 | Conditional execution |
| memcpy_c.cc | 4 | Memory operations |
| event_c.cc | 4 | Event record/wait |
| profiler_c.cc | 4 | Profiling |
| aix_c.cc | 4 | AIX kernel launch |
| notify_c.cc | 3 | Notifications |
| dvpp_c.cc | 3 | Video processing |
| aicpu_c.cc | 3 | AICPU kernel launch |
| count_notify.cc | 2 | Count notifications |
| dqs_c.cc | 2 | DQS queue |
| Others | 4 | Misc |

## Common Pattern in Callers

```cpp
// 1. Check stream
error = CheckTaskCanSend(stm);

// 2. Lock + Alloc
stm->StreamLock();
error = AllocTaskInfoForCapture(&task, stm, pos, dstStm);
SaveTaskCommonInfo(task, dstStm, pos);

// 3. Task-specific init
error = SomeTaskInit(task, ...params...);
task->stmArgPos = dstStm->GetArgPos();

// 4. Send
error = DavidSendTask(task, dstStm);

// 5. Cleanup on error, unlock on success
stm->StreamUnLock();
```

## Reduction Strategies

### Strategy A: Template-based Submission Helper

Create a helper that wraps the common pattern:

```cpp
template<typename InitFunc>
rtError_t SubmitDavidTask(Stream *stm, TaskType type, InitFunc initFn) {
    // Check, lock, alloc, call initFn, send, unlock
}

// Usage:
error = SubmitDavidTask(stm, TASK_MEMCPY, [&](TaskInfo *task) {
    return MemcpyAsyncTaskInitV1(task, memcpyAddrInfo, count);
});
```

**Pros:** Minimal change to existing code structure
**Cons:** Still uses DavidSendTask internally, doesn't unify with pipeline

### Strategy B: Route Through Engine::SubmitTask

Modify callers to:
1. Create TaskInfo with task-specific data
2. Call `Engine::SubmitTask(taskInfo, ...)`
3. Let pipeline handle alloc/send

**Pros:** Unified path, uses DavidSubmitPipeline
**Cons:** Requires understanding how each task type maps to Engine interface

### Strategy C: DavidSubmitPipeline Direct Use

Export DavidSubmitPipeline methods for direct use by callers (not through Engine):

```cpp
DavidSubmitPipeline *pipeline = GetDavidPipeline(stm);
error = pipeline->Submit(taskInfo, stm, &flipId, timeout);
```

**Pros:** Uses pipeline abstraction, but allows direct access
**Cons:** Exposes pipeline internals

## Recommended Approach

**Hybrid Strategy A + C:**

1. Create `DavidTaskSubmitter` helper class that wraps the common pattern
2. Internally uses `DavidSubmitPipeline` when available
3. Provides clean API for callers:

```cpp
class DavidTaskSubmitter {
public:
    static rtError_t Submit(Stream *stm, TaskInfo *task);
    static rtError_t SubmitWithInit(Stream *stm, TaskType type, 
                                    std::function<rtError_t(TaskInfo*)> initFn);
};
```

## Phase 2B Implementation Plan

### Step 1: Create DavidTaskSubmitter (Low Risk) ✅ DONE
- Created `david_task_submitter.hpp` and `david_task_submitter.cc`
- Wraps: CheckTaskCanSend → Lock → AllocTaskInfoForCapture → Init → Send → Unlock
- Preserves capture mode support
- Added to v200.cmake and test cmake
- **Tests pass**

Example usage:
```cpp
error = DavidTaskSubmitter::Submit(stm, sqeNum,
    [&](TaskInfo *task) {
        return MemcpyAsyncTaskInit(task, src, dst, size);
    });
```

### Step 2: Migrate stream_c.cc (21 calls) (Medium Risk)
- Largest call site, good test bed
- Convert one function at a time
- Verify tests pass after each conversion

### Step 3: Migrate remaining files (Medium Risk)
- Priority order: memcpy_c.cc, event_c.cc, notify_c.cc
- Leave kernel launch files (aicpu_c.cc, aix_c.cc) for last

### Step 4: Kernel Launch Abstraction (Higher Risk)
- Extract David-specific kernel logic from ApiImplDavid
- Consider what belongs in DavidSubmitPipeline vs stays in launch files

## Key Finding: File Naming Convention

**Clarification (2026-02-10):** The `_c` suffix does NOT mean "common across platforms":

- `stream_c.cc` = C-style API implementations for **David-family** (v200, v201/DQS)
- `stream_xpu_c.cc` = C-style API implementations for **XPU** (much smaller, no task submission)
- `event_c.cc`, `memcpy_c.cc`, etc. = C-style API for David platforms

Evidence from v200.cmake:
```cmake
# david
set(libruntime_v200_stream_src_files
    src/stream/stream_c.cc      # David-family only
    src/stream/stream_david.cc
)
```

**Conclusion:** All `*_c.cc` files using `DavidSendTask` are David-platform code and appropriate for `DavidTaskSubmitter` migration.

## Key Finding: AllocTaskInfoForCapture Purpose

**RESOLVED:** `AllocTaskInfoForCapture` exists for **capture mode** (CUDA graph-style):
1. Checks `GetCaptureStatus()` — if stream is capturing, routes to graph
2. Falls through to `AllocTaskInfo()` for normal allocation

This is a **real constraint** — capture mode tasks MUST use this allocation path.

**Implication:** We can create `DavidTaskSubmitter` that:
- Uses `AllocTaskInfoForCapture` for allocation (preserves capture support)
- Routes send through `DavidSubmitPipeline` (not direct `DavidSendTask`)

The allocation and send are separate concerns — safe to wrap.

## Questions Resolved

1. ~~Does Engine::SubmitTask work for all task types?~~ → Different allocation pattern, don't mix
2. **Capture mode requires AllocTaskInfoForCapture** → Must preserve this
3. **DavidSendTask can be wrapped** → Send path is independent of allocation

## Metrics

- **Current:** 70 DavidSendTask call sites
- **Target:** < 20 (kernel launches + special cases only)
- **Success criteria:** All tests pass, no performance regression
