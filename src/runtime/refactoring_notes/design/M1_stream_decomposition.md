# M1 Design: Stream God-Class Decomposition

## Problem Statement

The `Stream` class (`stream.hpp`) has **158 data members**. It handles timeline management,
arg recycling, diagnostics/profiling, stream capture, task management, SQ/CQ management,
synchronization, error handling, and more. This is a god-class that needs decomposition.

## Design Approach

**Compose by value, inline forwarding wrappers.**

Each helper is a direct member of Stream (not a pointer). Forwarding wrappers on Stream
preserve the public API — zero caller changes. Virtual methods stay on Stream; they delegate
to helper primitives. Compiler inlines forwarding at -O2.

```cpp
class Stream {
    StreamTimeline timeline_;
    StreamArgRecycleManager argRecycleManager_;
    // ... remaining members
};

// Zero-cost forwarding:
rtError_t AcquireTimeline(uint64_t &base, uint32_t &offset) {
    return timeline_.AcquireTimeline(device_, streamId_, base, offset);
}
```

**Why compose by value?** No allocation, shared lifetime, no indirection, naturally
non-copyable (mutex members).

## Analysis Methodology

Each candidate cluster was analyzed for:
1. **All usages** of each member across the entire codebase (not just stream.cc)
2. **Co-access patterns** — what OTHER Stream members appear in the same functions
3. **DavidStream coupling** — overrides, direct member access from subclass
4. **External callers** — code outside stream*.cc that touches these members
5. **Lock boundaries** — whether the cluster has its own mutex or shares with others

---

## Extraction 1: StreamTimeline

### Verdict: EXTRACT — cleanest possible extraction

### Evidence

The 4 timeline members form a **fully independent cluster**:
- Dedicated mutex (`timelineMutex_`) — no lock ordering issues, never nested with other Stream mutexes
- Self-contained state — no other Stream members read/write these
- Clean lifecycle: acquire → use externally → release
- Only 2 external callers (event.cc, event_task.cc) — all through public methods
- Zero DavidStream impact (no timeline overrides)
- Read-only access to `device_` and `streamId_` (passed as params, no backpointer needed)

### Members (4)

| Member | Type | Line |
|--------|------|------|
| `timelineMutex_` | `std::mutex` | 1436 |
| `timelineOffset_` | `std::set<uint32_t>` | 1439 |
| `timelineAddr_` | `uint64_t*` | 1440 |
| `timelineBase_` | `uint64_t` | 1441 |

### Methods to move

| Method | LOC | Dependencies |
|--------|-----|-------------|
| `AcquireTimeline()` | ~40 | `device_->Driver_()`, `device_->Id_()`, `streamId_` (all read-only, passed as params) |
| `ReleaseTimeline()` | ~20 | `streamId_` (logging only) |
| `GetTimelineValue()` | ~25 | `device_->Driver_()`, `streamId_` (read-only) |
| Destroy logic (in ~Stream) | ~5 | `device_->Driver_()` |

### Forwarding wrappers: 3

### UT consideration

Test `rt_utest_stream.cc:1988-1989` accesses `stream->timelineOffset_` directly via
`-fno-access-control`. After extraction: `stream->timeline_.timelineOffset_`. No test
logic change — just access path change.

---

## Extraction 2: StreamArgRecycleManager

### Verdict: EXTRACT — independent data, but needs careful virtual method handling

### Evidence

The 5 members form a self-contained ring buffer with dedicated mutex:
- `argRecycleListMutex_` is dedicated — no shared locking
- Ring buffer logic (head/tail/size) is mechanically isolable
- NO external code accesses members by name (all through public methods)

**However, two complexities differ from timeline:**

1. **DavidStream overrides `AddArgToRecycleList()` and `ProcArgRecycleList()`** — these are
   virtual methods on Stream. DavidStream's overrides currently access the members directly
   (e.g., `stream_david.cc:516` checks `argRecycleListHead_ != argRecycleListTail_`).

2. **Members are currently `public:`** — DavidStream relies on this. After extraction, the
   manager encapsulates them. DavidStream must use manager API.

### Members (5)

| Member | Type | Line | Current access |
|--------|------|------|---------------|
| `argRecycleList_` | `RecycleArgs**` | 1508 | public |
| `argRecycleListSize_` | `uint16_t` | 1509 | public |
| `argRecycleListHead_` | `uint16_t` | 1510 | public |
| `argRecycleListTail_` | `uint16_t` | 1511 | public |
| `argRecycleListMutex_` | `std::mutex` | 1512 | public |

### Methods to move

| Method | LOC | What changes |
|--------|-----|-------------|
| `CreateArgRecycleList()` | ~20 | Becomes `Create()` |
| `DestroyArgRecycleList()` | ~12 | Becomes `Destroy()` |
| `GetNextRecycleArg()` | ~16 | Becomes `Dequeue()` — self-locking |

### Methods that STAY on Stream (virtual)

| Method | Why stays | What changes |
|--------|-----------|-------------|
| `AddArgToRecycleList()` | Virtual, overridden by DavidStream | Calls manager primitives instead of raw member access |
| `ProcArgRecycleList()` | Virtual, DavidStream uses `argManage_` | Calls `Dequeue()` instead of direct member access |

### Manager API design

```cpp
class StreamArgRecycleManager {
public:
    rtError_t Create(uint32_t size);
    void Destroy(uint32_t size);

    void Lock();
    void Unlock();
    RecycleArgs* GetTailEntry();  // For enqueue (caller holds lock)
    void AdvanceTail();           // Commit enqueue
    RecycleArgs* Dequeue();       // Self-locking dequeue

    bool IsFull() const;
    bool HasPending() const;
    bool IsInitialized() const;
};
```

### DavidStream changes required

1. `DavidStream::TearDown()` (line 516): change `argRecycleListHead_ != argRecycleListTail_`
   to `argRecycleManager_.HasPending()`
2. `DavidStream::AddArgToRecycleList()` override: use manager Lock/GetTailEntry/AdvanceTail
3. `DavidStream::ProcArgRecycleList()` override: use manager Dequeue()
4. `DavidStream::SetupByFlagAndCheck()` (line 531): call `argRecycleManager_.Create()`

### Call sites (external)

| Caller | File | Usage |
|--------|------|-------|
| `Engine::ProcessRecyclePublicTask` | engine.cc:447 | `AddArgToRecycleList()` (method, unchanged) |
| `Engine::RecycleThreadDo` | engine.cc:1174 | `ProcArgRecycleList()` (method, unchanged) |
| `TaskRecycle::ProcRecycleThread` | task_recycle.cc:319 | `ProcArgRecycleList()` (method, unchanged) |
| `TaskRecycleCommonBase::GetPublicRecycleTask` | task_recycle_common_base.cc:132 | `AddArgToRecycleList()` (method, unchanged) |

All external callers use the public method API — zero changes needed.

---

## Extraction 3: StreamDfxHelper — REDESIGNED vs P1

### Verdict: EXTRACT — but with a corrected member set

### P1 vs Our Analysis

P1 included `memContainOverflowAddr_` and `devTilingTblAddr` in the DFX cluster. Our
analysis shows **these are NOT DFX** — they are device memory allocations with lifecycle
management (only touched in destructors). They have no DFX logging or diagnostic function.

P1 included `syncMdlName_` and `syncMdlId_` — these are used in synchronization timeout
reporting. They're diagnostic metadata, but tightly tied to the sync path. Including them
is reasonable (set during sync, read during timeout DFX).

### What "DFX" actually means here

The DFX cluster is **profiling + debug + tagging** state — configuration and metadata that
supports diagnostics but is NOT read by the DFX logging functions themselves (those read
task management state like `taskHead_`, `taskTail_`, `pendingNum_`, etc.). This cluster is:
- Profiling addresses (3 void*)
- Debug mode flags (2 bools)
- GE operation tag (1 uint32_t)
- Per-task tagging with its own mutex (2 members)
- Sync model identification for timeout diagnostics (2 members)

### Members (10) — corrected from P1's 12

| Member | Type | Line | Role |
|--------|------|------|------|
| `onProfDeviceAddr_` | `void*` | 1415 | Online profiling device address |
| `onProfHostRtAddr_` | `void*` | 1416 | Online profiling host RT address |
| `onProfHostTsAddr_` | `void*` | 1417 | Online profiling host TS address |
| `isDebugRegister_` | `bool` | 1442 | Debug registration flag |
| `isOverflowSwitchOn_` | `bool` | 1443 | Overflow detection switch |
| `streamGeOpTag_` | `uint32_t` | 1460 | GE operation tag |
| `taskIdToTaskTagMapMutex_` | `std::mutex` | 1467 | Protects task tag map |
| `taskIdToTaskTagMap_` | `std::unordered_map<uint16_t, std::string>` | 1468 | Task ID → tag mapping |
| `syncMdlName_` | `std::string` | 1472 | Sync model name (timeout diagnostics) |
| `syncMdlId_` | `int32_t` | 1473 | Sync model ID (timeout diagnostics) |

**NOT included** (stays on Stream):
- `memContainOverflowAddr_` — resource lifecycle, not DFX
- `devTilingTblAddr` — resource lifecycle, not DFX

### Methods to move

| Method | LOC | Notes |
|--------|-----|-------|
| `AddTaskTag()` | 4 | Mutex-protected insert |
| `DelTaskTag()` | 4 | Mutex-protected erase |
| `GetTaskTag()` | 8 | Mutex-protected find |
| `FreeOnlineProf()` | 18 | Needs `Device*` param for memory free |

### Methods that STAY on Stream

`StarsShowStmDfxInfo()`, `DcShowStmDfxInfo()`, `ShowStmDfxInfo()` — these read 15+ members
across multiple clusters (task heads/tails, SQ positions, task resource manager, etc.).
They're diagnostic **views over the whole Stream**, not DFX-cluster-specific.

### Forwarding wrappers: ~16

All are trivial getters/setters plus `IsOverflowEnable()` which combines two flags.

### DavidStream impact: None

DavidStream overrides `StarsShowStmDfxInfo()` but doesn't access any DFX members directly
(it delegates to `taskResMang_->ShowDfxInfo()`).

---

## Extraction 4: StreamCaptureManager — REDESIGNED vs P1

### Verdict: EXTRACT — but capture and task-group as ONE unit (not two)

### Why keep them together despite being conceptually distinct?

Our analysis revealed capture and task-group are **two distinct concepts** with a dependency
invariant: `taskGroupStatus_ != NONE` implies `captureStream_ != nullptr`. They use
**separate mutexes** and could theoretically be separated.

However, extracting them together is the right call because:

1. **They share the same lifecycle** — all cleanup together in ~Stream()
2. **Cross-references in functions**: `AllocCaptureTaskWithoutLock()` reads both
   `captureStream_` and `IsTaskGroupBreak()` in the same decision path
3. **`UpdateCascadeCaptureStreamInfo()`** moves both capture state AND taskGroup between
   streams in one operation
4. **Context orchestration** (context.cc:4195-4701) always manages them as one unit
5. **Separate extraction adds indirection without reducing complexity** — the coupling
   between them would just become inter-object coupling instead of intra-object coupling

### Members (14)

| Member | Type | Line | Cluster |
|--------|------|------|---------|
| `captureStream_` | `Stream*` | 1475 | Capture |
| `captureSqeNum_` | `uint32_t` | 1476 | Capture |
| `captureStatus_` | `rtStreamCaptureStatus` | 1477 | Capture |
| `cacheOpInfoOriginSwitch_` | `mutable uint32_t` | 1478 | Capture |
| `cacheOpInfoSwitch_` | `mutable uint32_t` | 1479 | Capture |
| `captureLock_` | `std::mutex` | 1480 | Capture |
| `isOrigCaptureStream_` | `bool` | 1481 | Capture |
| `isLastLevelCaptureStream_` | `bool` | 1482 | Capture |
| `streamCaptureMode_` | `rtStreamCaptureMode` | 1483 | Capture |
| `taskGroupStatus_` | `StreamTaskGroupStatus` | 1484 | TaskGroup |
| `taskGroup_` | `std::unique_ptr<TaskGroup>` | 1485 | TaskGroup |
| `taskGroupMutex_` | `std::mutex` | 1486 | TaskGroup |
| `updateTaskGroup_` | `TaskGroup*` | 1487 | TaskGroup |
| `beginCaptureThreadId_` | `uint32_t` | 1500 | Capture |

**Not included** (stays on Stream):
- `recordDevMemAddr_` — used in destructor cleanup, also used by model task update code
  outside capture context

### Types extraction (prerequisite)

`StreamTaskGroupStatus` enum and `TaskGroup` struct are defined in `stream.hpp` (lines
123-129). Extracting the manager creates a circular include: `stream.hpp` includes
`stream_capture_manager.hpp` which needs these types, and `stream_capture_manager.hpp`
needs `Stream*` (for `captureStream_`).

Solution: `stream_capture_types.hpp` with:
- `StreamTaskGroupStatus` enum
- `TaskGroup` struct
- Forward declaration of `Stream`

### `mutable` requirement

`cacheOpInfoOriginSwitch_` and `cacheOpInfoSwitch_` are `mutable` because `const` Stream
methods modify them. The manager member on Stream must also be `mutable`.

### Methods to move

| Method | LOC | Notes |
|--------|-----|-------|
| `EnterCapture()` | ~20 | Sets capture state |
| `ExitCapture()` | ~12 | Clears capture state |
| `ResetCaptureInfo()` | ~10 | Full reset |
| `IsTaskGrouping()` | ~5 | State machine query |
| `IsTaskGroupBreak()` | ~15 | Complex check — reads captureStream_ AND taskGroup state |
| `UpdateTaskGroupStatus()` | ~10 | State machine transition |
| `SetTaskGroupErrCode()` | ~5 | Error propagation |

### Methods that STAY on Stream (too coupled)

| Method | Why stays |
|--------|-----------|
| `AllocCaptureTask()` / variants | Uses Context_, Device factories, task allocation machinery |
| `AllocCascadeCaptureStream()` | Context dependency, creates new Stream objects |
| `UpdateCascadeCaptureStreamInfo()` | Moves state between Stream objects |
| `PackingTaskGroup()` | Complex task SQE manipulation, deep task management coupling |
| `SingleStreamTerminateCapture()` | Traverses capture model hierarchy |

These methods stay on Stream but use `captureManager_` internally instead of raw members.

### Forwarding wrappers: ~29

### DavidStream impact: None (no capture overrides)

---

## What STAYS on Stream (119 members)

| Cluster | Count | Why stays |
|---------|-------|-----------|
| Core identity | 12 | `device_`, `streamId_`, `sqId_`, `cqId_`, `priority_`, `flags_`, `context_`, etc. — used everywhere |
| Task management | 25+ | Head/tail pointers, persistent buffers, davinci task lists — 107+ touchpoints |
| SQ/CQ management | 14+ | `sqAddr_`, `sqDepth_`, `sqeBuffer_`, `sqTailPos_` — coupled to submission hot path |
| Synchronization | 8+ | `streamMutex_`, `recycleMutex_`, `streamSyncMutex_` — IS the core of Stream |
| Error/abort | 8+ | `errCode_`, `abortStatus_`, `failureMode_` — cross-cuts every mutex |
| Resource lifecycle | 4 | `memContainOverflowAddr_`, `devTilingTblAddr`, `recordDevMemAddr_`, `argsHandle_` |
| Stars HW state | 6 | `taskPosHead_`, `taskPosTail_`, `wrRecordQueue_` — HW task scheduling core |
| Atomic flags | 6 | `pendingNum_`, `countingNum_`, `bindFlag_` — scattered usage |
| Model/label | 5 | `models_`, `labels_` — too few to extract, no cohesion |
| Misc | ~30 | Various flags, counters, misc state — no extractable clusters |

These are not extraction candidates because they either have too many touchpoints, cross-cut
multiple concerns, or are too few to justify extraction overhead.

---

## Performance Verification

### Theoretical Analysis

| Technique | Cost | Why |
|-----------|------|-----|
| Compose by value | 0 | Same memory layout, no heap allocation |
| Inline forwarding | 0 | Compiler eliminates at -O2 |
| Manager primitives | 0 | Same operations reorganized |
| Virtual methods unchanged | 0 | No vtable changes, same dispatch |

**No new virtual calls.** No new pointer indirections. No new allocations. The only change
is data organization within the same Stream object.

### Empirical Verification (required)

Theory is not enough — we measure on real 910B hardware using `rt_perf_test`.

**Benchmarks** (100 iterations each, 10 warmup):

| # | Benchmark | What it exercises |
|---|-----------|-------------------|
| 1 | Stream create + destroy | Resource allocation/teardown path |
| 2 | Empty sync | Scheduling overhead (sync with no pending tasks) |
| 3 | Memcpy H2D + sync (64KB, 1MB, 16MB) | Task submission + completion hot path |
| 4 | Memcpy roundtrip H2D+D2H + sync (1MB) | Full pipeline |
| 5 | Event record + sync | Timeline/event path (directly exercises StreamTimeline) |
| 6 | Multi-stream lifecycle (4 streams) | Concurrent stream creation/memcpy/sync/destroy |

**Statistics reported:** mean, stddev, min, p50, p95, max (in microseconds).

**Process:**
1. **Before M1**: Capture baseline on unmodified code (`rt_perf_test` × 3 runs)
2. **After M1**: Run same test on modified code (`rt_perf_test` × 3 runs)
3. **Compare**: Any metric regression >5% of mean → investigate before merging
4. Record results in `STATUS.md` performance section

**Test source:** `/tmp/rt_perf_test.c` — compiled on remote aarch64 with:
```bash
gcc -O2 -o rt_perf_test rt_perf_test.c \
    -I$CANN/include -L$CANN/lib64 -L$DRV -L$DRV/driver -L$DRV/common \
    -lascendcl -Wl,--allow-shlib-undefined -lm
```

---

## File Plan

### New files

| File | Contents |
|------|----------|
| `stream_timeline.hpp/.cc` | StreamTimeline (4 members, 4 methods) |
| `stream_arg_recycle_manager.hpp/.cc` | StreamArgRecycleManager (5 members, ring buffer API) |
| `stream_dfx_helper.hpp/.cc` | StreamDfxHelper (10 members, tag/prof methods) |
| `stream_capture_types.hpp` | StreamTaskGroupStatus, TaskGroup (breaks circular include) |
| `stream_capture_manager.hpp` | StreamCaptureManager (14 members, capture+taskgroup methods) |

Total: 7-8 new files (4 .hpp + 3-4 .cc)

### Modified files

| File | Changes |
|------|---------|
| `stream.hpp` | Add 4 helper members, forwarding wrappers, move type defs |
| `stream.cc` | Delegate to helpers |
| `stream_david.hpp` | No changes (overrides stay on Stream) |
| `stream_david.cc` | Use argRecycleManager_ API in override + teardown |
| `runtime.cmake` | Add new source files |
| `tiny.cmake` | Add new source files |
| `tests/ut/.../CMakeLists.txt` | Add new source files for 910B UT |

---

## PR Breakdown

### PR-M1.1: Extract StreamTimeline

- **Scope:** 4 members, 4 methods, 3 forwarding wrappers
- **Risk:** Lowest — fully independent, zero DavidStream impact
- **LOC:** ~150
- **Why first:** Proves the extraction pattern, catches any CMakeLists issues early

### PR-M1.2: Extract StreamArgRecycleManager

- **Scope:** 5 members, 3 moved methods, 2 virtual methods updated (stay on Stream)
- **Risk:** Medium — DavidStream override changes, public→private access change
- **LOC:** ~200
- **Why second:** More complex (DavidStream coupling), but mechanically straightforward

### PR-M1.3: Extract StreamDfxHelper

- **Scope:** 10 members, 4 moved methods, ~16 forwarding wrappers
- **Risk:** Low — zero DavidStream impact, purely mechanical
- **LOC:** ~250
- **Why third:** Largest forwarding wrapper count but simple logic

### PR-M1.4: Extract StreamCaptureManager — types

- **Scope:** Create `stream_capture_types.hpp`, move type definitions from stream.hpp
- **Risk:** Low — pure refactoring, no behavioral change
- **LOC:** ~80
- **Why separate:** Breaks circular include before main extraction

### PR-M1.5: Extract StreamCaptureManager — wiring

- **Scope:** 14 members, 7 moved methods, ~29 forwarding wrappers
- **Risk:** Medium — largest extraction, `mutable` handling, complex state machine
- **LOC:** ~300
- **Why last:** Benefits from types PR being merged first, most complex

---

## Expected Outcome

| Metric | Before | After M1 |
|--------|--------|----------|
| Stream data members | 158 | ~125 (–21%) |
| Composed helpers | 0 | 4 |
| New files | 0 | 7-8 |
| DavidStream code changes | — | ArgRecycle override + teardown only |
| Test regressions | — | 0 (target) |

---

## Risks and Mitigations

| Risk | Mitigation |
|------|-----------|
| UT `-fno-access-control` path changes | Access paths change (e.g., `stream->timelineOffset_` → `stream->timeline_.timelineOffset_`). Build UT after each PR. |
| Multiple CMakeLists | Check all 3: `runtime.cmake`, `tiny.cmake`, UT `CMakeLists.txt` |
| Circular includes (capture) | Solved by PR-M1.4 (types) before PR-M1.5 (wiring) |
| `mutable` capture members | Mark `captureManager_` as `mutable` |
| DavidStream raw member access | Convert to manager API in PR-M1.2 |

---

## Decisions & Rationale

| # | Decision | Rationale |
|---|----------|-----------|
| D1 | 4 extractions (timeline, argRecycle, dfx, capture) | Usage analysis confirms these are genuinely independent clusters |
| D2 | Exclude `memContainOverflowAddr_` and `devTilingTblAddr` from DFX | Analysis shows these are resource lifecycle (destructor-only), not diagnostics |
| D3 | Keep capture + taskGroup together | Shared lifecycle, cross-referenced in `AllocCaptureTask`, `UpdateCascadeInfo`. Separation adds coupling without reducing complexity |
| D4 | Don't extract task management (~25 members) | 107+ touchpoints, cross-cuts sync — IS the core of Stream |
| D5 | Don't extract SQ/CQ cluster | Tightly coupled to Stars HW task scheduling hot path |
| D6 | Timeline first, capture last | Increasing complexity; prove pattern early |
| D7 | Virtual methods stay on Stream | DavidStream overrides must remain at Stream level; helpers provide primitives |
