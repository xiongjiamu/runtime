# Milestone 2: Stream Composition Over Inheritance — Detailed Plan

**Date:** 2026-01-30 (original), **Revised:** 2026-02-03 (post-Milestone 1 + Phase swap)  
**Status:** Phase 1 COMPLETE, Phase 2 NEXT  
**Predecessor:** Milestone 1 (`fecfb5b1` → `9af61ed4`)  
**Author:** claude_coder (OpenClaw)

### ⚠️ Phase Renumbering (Feb 3)

This document uses the original A–F naming internally. The canonical numbering is:

| Current Phase | Old Name | Description |
|---|---|---|
| **Phase 1** (✅ done) | Phase A (partial) | Cleanup: dynamic_cast elimination + analysis |
| **Phase 2A** | Phase B + trivials | Eliminate 10-14 easy overrides (hooks + delegates + trivials + redundant) |
| **Phase 2B** | Phase A (runtime-branch) | Merge 6 runtime-branch overrides into base |
| **Phase 2B.5** | — (new) | Optional: SQ algorithm unification via TaskResManage routing |
| **Phase 2C** | — | Evaluate remaining ~17-19 overrides |
| **Phase 3A** | Phase D | Activate TaskSubmitPipeline |
| **Phase 3B** | Phase E | Unify Engine::SubmitSend() |

Phase C (StreamPlatformOps) and Phase F (merge DavidStream) are **descoped** pending Phase 2C evaluation.

---

## 0. Revision Notes (Post-Milestone 1)

This plan was originally written Day 1 as the full-project master plan. It is now scoped to **Milestone 2 only** — the composition-over-inheritance work for Stream/DavidStream. Milestone 1 completed the preparatory trim-down. This revision incorporates lessons learned.

### What Changed From The Original Plan

| Original Assumption | Reality (Learned in M1) | Impact on M2 |
|---|---|---|
| `stars_david.cc` is 96K LOC | Actually 2,113 LOC (96K was likely with generated code) | SQE breakup already done in M1 (Phase 2) — no M2 work needed |
| Stream has ~105 data members | Now 74 after M1 extractions | Smaller starting point for further extraction |
| DavidStream has 27 overrides | Actually 39 overrides (detailed analysis in M1 Phase 4) | More work than expected for consolidation |
| Extracting sync/task/SQ managers from Stream is feasible | Sync has 50+ callers, 11 virtual overrides; Task has 51+ callers, 8 overrides; SQ/CQ has 51+ callers | **Cannot cleanly extract as composed objects** — too many cross-cutting callers and lock dependencies |
| `TaskSubmitter` interface needed | Already built as `TaskSubmitPipeline` (M1 Phase 1) | Submit unification already exists behind feature flag |
| DavidStream overrides are mostly TaskResManage redirects | Only 13/39 are pure redirects; 14 have custom logic; 7 are David-only features; 5 are DFX | **Cannot eliminate DavidStream by just making TaskResManage polymorphic** |

### Critical Insight: The Original Phase 3/4 Strategy Won't Work

The original plan proposed extracting 5 manager objects from Stream, then replacing DavidStream with different manager implementations. M1 proved this doesn't work because:

1. **Synchronization can't be extracted** — 50+ callers, cross-cuts every mutex in the ordered chain (`streamSyncMutex_` → `streamMutex_` → `recycleMutex_` → `publicTaskMutex_`)
2. **Task management can't be extracted** — 51+ callers, 8 virtual overrides, DavidStream completely reimplements via TaskResManageDavid
3. **SQ/CQ can't be extracted** — 51+ callers, deeply coupled to sync and task management
4. **Abort/Error can't be extracted** — cross-cuts sync, SQ/CQ, and task management

These are not peripheral concerns — they ARE Stream's core. Extracting them would just create proxy objects with 50+ forwarding methods and the same coupling.

---

## 1. Architecture — Current State (Post-Milestone 1)

### Class Hierarchy

```
Stream (base — 74 members, 4,445 LOC .cc, 1,417 LOC .hpp)
│   Composed sub-objects (from M1):
│   ├── StreamTimeline (4 members)
│   ├── StreamArgRecycleManager (5 members)
│   ├── StreamDfxHelper (10 members)
│   └── StreamCaptureManager (14 members)
│
├── DavidStream (39 overrides, 1,173 LOC) — v200 hardware
│   └── StreamWithDqs (4 overrides, 321 LOC) — v201 DQS extension
├── XpuStream (19 overrides, 496 LOC) — XPU accelerator
├── TschStream (79 LOC)
├── CtrlStream (154 LOC)
└── CoprocessorStream (59 LOC)
```

### DavidStream Override Categories

**M1 Phase 4 rough categories (superseded):** A=13 redirects, B=14 custom, C=7 features, D=5 DFX

**M2 Phase 1C detailed analysis (current — see `phase_1_cleanup_and_analysis/findings.md`):**

| Strategy | Count | Description |
|---|---|---|
| 🔴 KEEP | 18 | Genuinely different algorithms (lifecycle, sync, task mgmt, arg mgmt, DFX) |
| 🟡 RUNTIME-BRANCH | 6 | Position/pending tracking — mergeable with `if` in base |
| 🟢 HOOK | 9 | Base provides extension point (abort recovery, counting notify, factory, submit record) |
| 🔵 DELEGATE | 4 | Already works through virtual dispatch (IsTaskExcuted, JudgeHeadTailPos, DFX helpers) |
| ⚪ TRIVIAL/REDUNDANT | 3 | Delete or inline (GetAbortStatus is identical, GetLastTaskIdFromRtsq is no-op) |

### Kernel Launch Flow (Current)

```
API: rtsLaunchKernelWithConfig()
  │
  ▼
Kernel::Launch() → creates TaskInfo
  │
  ▼
Engine::SubmitTask() → SubmitTaskNormal() → SubmitSend() [virtual]
  │                                              │
  ├─ Engine::SubmitSend() [base — DC path]       │
  │    └─ Engine::SendTask()                     │
  │         └─ AllocTaskAndSendDc()              │
  │              └─ halSqMsgSend()               │
  │                                              │
  └─ StarsEngine::SubmitSend() [override — Stars/David path]
       └─ StarsEngine::SendTask()
            └─ StarsEngine::AddTaskToStream()
                 └─ Stream::StarsAddTaskToStream() [virtual]
                      ├─ Stream base: Stars path
                      └─ DavidStream override: David path
                           └─ SQE construction (6 builder files)
                                └─ halSqTaskSend()
```

**Note:** `TaskSubmitPipeline` (M1 Phase 1) exists as an alternative path behind `RT_USE_SUBMIT_PIPELINE` but is not yet activated.

### Engine Hierarchy

```
Engine (base, 1,318 LOC)
├── StarsEngine (1,952 LOC) — Stars/David task lifecycle  
└── HwtsEngine (198 LOC)
    ├── DirectHwtsEngine (1,193 LOC)
    └── AsyncHwtsEngine (537 LOC)
```

---

## 2. Revised Strategy

Instead of the original "extract managers → replace inheritance" approach, M2 uses a **progressive override elimination** strategy:

### Core Principle
Rather than trying to extract Stream's core responsibilities into separate objects (which M1 proved doesn't work), we **reduce DavidStream's overrides** until DavidStream becomes thin enough to fold into Stream with runtime checks, or until the remaining differences are encapsulated in already-extracted components (TaskResManage, sub-objects).

### Three Tracks

```
Track 1: Override Elimination (Stream/DavidStream) — Phases 2A → 2B → 2B.5 → 2C
  Phase 2A: Easy wins — delegates, hooks, trivials, redundant (39 → 24-29)
  Phase 2B: Runtime branches — position/pending routing (25 → 19)
  Phase 2B.5: (Optional) SQ algorithm unification (19 → ~17)
  Phase 2C: Evaluate remaining ~17-19

Track 2: Submit Path Unification (Engine) — Phase 3A → 3B
  Phase 3A: Activate TaskSubmitPipeline
  Phase 3B: Unify Engine::SubmitSend()

Track 3: DavidStream Elimination (stretch) — evaluated in Phase 2C
  If viable: StreamPlatformOps strategy + merge
  If not: accept DavidStream with ~17-19 clean, documented overrides
```

---

## 3. Phase Details

**⚠️ NOTE:** Sections 3–4 below use the original A–F phase naming from the initial plan. The **canonical execution plan** is in `phase_2_override_reduction/plan.md` (Phase 2A/2B/2B.5/2C). The sections below are kept for reference but the numbers/strategies have been revised — see the Phase 1C findings corrections.

### Phase A: Position/Pending Overrides via TaskResManage Routing

**Original goal (13→0):** Route through polymorphic TaskResManage.

**Revised (Phase 1C analysis):** The 13 old "Category A" overrides actually split into:
- 6 🟡 RUNTIME-BRANCH: GetTaskPosHead, GetTaskPosTail, GetCurSqPos, GetDelayRecycleTaskSqeNum, GetPendingNum, IsSeparateSendAndRecycle → merge with `if (taskResMang_)` routing (Phase 2B)
- 3 🔴 KEEP: GetTaskIdByPos, IsWaitFinish, StarsGetMaxTryCount → genuinely different algorithms
- 2 🔵 DELEGATE: IsTaskExcuted (→IsWaitFinish), JudgeHeadTailPos (→JudgeTaskFinish) → Phase 2A
- 2 🔴 KEEP (sync): SynchronizeDelayTime, QueryWaitTask → remain

**The Semantic Gap (still applies):**
```
Stars/DC:  Stream::GetTaskPosHead()  → returns taskPosHead_ (Atomic member on Stream)
David:     DavidStream::GetTaskPosHead() → returns taskResMang_->GetTaskPosHead()

These are DIFFERENT values tracked in DIFFERENT places.
```

---

### Phase B: Hook/Feature-Based Overrides

**Original goal (7→0):** Convert stubs/hooks to registered callbacks.

**Revised (Phase 1C):** 9 overrides are hooks (CreateStreamTaskRes, StreamRecoverAbort, ModelAbortById, StreamTaskClean, SubmitRecordTask, IsCntNotifyReachThreshold, ApplyCntNotifyId, ApplyCntValue, GetCntNotifyId).

Many are already clean virtual patterns (base provides no-op, David overrides). Per Luke's guidance: **accept feature-based APIs on Stream when there's no better option.** Counting notify (3 overrides) can move data to Stream. Abort hooks (2) are already clean as virtuals. SubmitRecordTask is a clean hook.

**GetAbortStatus:** ~~Base locks mutex; David reads directly~~ **CORRECTED:** Both are identical (`return abortStatus_`). Override is redundant — just delete. (Phase 2A)

**GetLastTaskIdFromRtsq:** David returns no-op. Base does SQ read. Capability flag or TaskResManage routing. (Phase 2A)

---

### Phase C: Hard Core Overrides (18 KEEP)

**Goal:** Reduce the 14 David-specific logic overrides by finding commonality or pushing differences into TaskResManage/sub-objects.

This is the hardest phase. Each override needs individual analysis:

**Likely eliminable (push into TaskResManage):**
- `CreateStreamTaskRes()` — factory method, can be pushed to device-level factory
- `AddTaskToList()` — differences are in queue tracking, could use polymorphic queue
- `ResClear()` — recycle loop differs because of position-based tracking

**Likely must remain as platform differences:**
- `Setup()` / `SetupByFlagAndCheck()` — fundamentally different SQ/CQ allocation
- `TearDown()` — different cleanup sequence
- `~DavidStream()` — different resource release
- `StarsAddTaskToStream()` — different task tracking, model kernel ID
- `StarsGetPublicTaskHead()` — uses David-specific `publicQueueHead_/Tail_`

**Approach:** For overrides that must remain, encapsulate them in a **StreamPlatformOps** strategy object:

```cpp
struct StreamPlatformOps {
    virtual rtError_t SetupSqCq(Stream* stm) = 0;
    virtual rtError_t TearDown(Stream* stm, bool terminal, bool flag) = 0;
    virtual rtError_t AddTaskToStream(Stream* stm, TaskInfo* tsk, uint32_t sqeNum) = 0;
    // ... etc
};

class DavidStreamOps : public StreamPlatformOps { ... };
class StarsStreamOps : public StreamPlatformOps { ... };  // base behavior
```

**Risk:** HIGH — this is the core of the consolidation. Requires understanding every behavioral difference.

---

### Phase D: Activate TaskSubmitPipeline

**Goal:** Enable `RT_USE_SUBMIT_PIPELINE` and validate the unified submit path.

**Prerequisites:**
- Add `delete submitPipeline_` to `RawDevice` destructor (or switch to `unique_ptr`)
- Add `SetSubmitPipeline(CreateSubmitPipeline(...))` call in device initialization
- Run full UT suite with flag enabled

**Deferred items from M1:**
- Pipeline lifetime management (`unique_ptr` vs raw pointer)
- Integration testing with real hardware

**Risk:** LOW-MEDIUM — code exists and was reviewed, just needs activation + testing.

---

### Phase E: Unify Engine::SubmitSend()

**Goal:** Single submit flow regardless of Engine type.

**Current:**
```
Engine::SubmitSend()        → Engine::SendTask() → AllocTaskAndSendDc/Stars()
StarsEngine::SubmitSend()   → StarsEngine::SendTask() → AddTaskToStream()
```

**Target:**
```
Engine::SubmitSend()  → TaskSubmitPipeline::Submit()  [all engines]
```

**Steps:**
1. `StarsEngine::SubmitSend()` delegates to `TaskSubmitPipeline::Submit()` (which already handles DC/Stars/David)
2. Make `Engine::SubmitSend()` non-virtual — uses pipeline for all paths
3. Remove old `AllocTaskAndSendDc()`, `AllocTaskAndSendStars()`, `DavidSendTask()` after validation
4. `StarsEngine::SendTask()` becomes dead code — remove

**Risk:** MEDIUM — changes the active submit path. Feature flag allows rollback.

---

### Phase F: Merge DavidStream Into Stream

**Goal:** Delete `DavidStream` class. `Stream` handles all hardware variants.

**Prerequisites:** Phases A–C must reduce DavidStream to only `StreamPlatformOps` differences + David-specific data members.

**Steps:**
1. Move David-specific data members (`publicQueueHead_`, `publicQueueTail_`, `cntNotifyId_`, `argManage_`, etc.) into Stream, guarded by presence of DavidStreamOps
2. `stream_creator_c.cc` creates `Stream` for all versions, injecting the right `StreamPlatformOps`
3. `StreamWithDqs` becomes `Stream` with DQS-capable ops
4. Delete `stream_david.cc`, `stream_david.hpp`

**Risk:** HIGH — final integration. Only after A–E are stable.

---

## 4. Execution Order & Dependencies

```
Phase 2A (delegates + hooks + trivials)  ──► Phase 2B (runtime branches)  ──► Phase 2B.5 (SQ unification)
                                                                                      │
                                                                                      ▼
Phase 3A (Activate Pipeline)  ──► Phase 3B (Unify Engine Submit)              Phase 2C (evaluate)
```

**Recommended order:** 2A → 2B → 3A → 2B.5 → 3B → 2C

- **2A first** — low risk, immediate override reduction (delegates, deletes, hooks)
- **2B next** — moderate risk, routes position/pending through TaskResManage
- **3A** — independent of Stream work, validates M1 Phase 1 investment
- **2B.5** — depends on 2B, unifies SQ algorithms
- **3B** — depends on 3A, unifies engine submit
- **2C** — final evaluation after all reductions are done

---

## 5. Key Metrics (REVISED)

| Metric | Current (Post-M1) | Target (Post-M2) | Notes |
|---|---|---|---|
| DavidStream overrides | 39 | ~17-19 (genuine diffs only) | Stretch: ~15 with SQ algo unification |
| XpuStream overrides | 19 | ~19 (not M2 scope) | Evaluate in M4 |
| Stream subclasses | 6 | 5 (–StreamWithDqs via flag) | DavidStream stays, but thinner |
| `stream_david.cc` | 1,173 LOC | ~600-700 LOC (KEEP overrides only) | ~50% reduction |
| Engine submit paths | 2 (Engine + StarsEngine) | 1 (unified via TaskSubmitPipeline) | Phase 3 |
| `dynamic_cast` remaining | 0 (done in Phase 1A) | 0 | ✅ Already achieved |
| Feature flags | `RT_USE_SUBMIT_PIPELINE` (off) | Activated and validated | Phase 3A |

**Design principle (from Luke):** Accept optional/feature-based APIs on Stream when there's no better option, but don't add useless APIs that only David uses. Limit blast radius. Zero overrides is ideal but not at the cost of polluting Stream's interface.

---

## 6. Risk Assessment

| Phase | Risk | Mitigation |
|---|---|---|
| A: TaskResManage routing | Low | M1 Phase 4 proved the polymorphism works. Incremental. |
| B: Category C hooks | Medium | Feature flags. One hook at a time. |
| C: Category B overrides | High | StreamPlatformOps pattern. Full UT after each override. |
| D: Activate pipeline | Low-Medium | Code reviewed in M1. Just needs activation + test. |
| E: Unify engine submit | Medium | Feature flag rollback. Parallel paths during transition. |
| F: Merge DavidStream | High | Only after A–E stable. Full integration test. |

---

## 7. Lessons From Milestone 1 (Applied Here)

1. **Don't extract what's tightly coupled** — sync, task, SQ/CQ stay on Stream. We reduce overrides instead.
2. **Compose by value** — any new sub-objects are direct members, not heap-allocated pointers.
3. **Feature flags for new paths** — every behavioral change is gatable.
4. **Check ALL platform CMakeLists** — 910B, David, XPU all have separate build lists.
5. **Analyze before coding** — M1's Phase 4 analysis saved weeks by identifying the 13 vs 14 vs 7 vs 5 category split upfront.
6. **Incremental commits, full UT after each** — zero regressions is the iron rule.
7. **Document lock ordering before touching sync** — the documented lock chain from M1 Phase 3C is the safety net for all Phase A/C work.

---

## 8. Open Questions

1. **XpuStream:** Should M2 also fold XpuStream into Stream? It has 19 overrides but fundamentally different hardware (XPU vs NPU). May be better as a separate milestone.

2. **StreamWithDqs:** If DavidStream is eliminated, StreamWithDqs needs a new parent. Options: (a) fold into Stream with DQS capability flag, (b) keep as separate subclass of Stream.

3. **HwtsEngine:** The Engine hierarchy (Engine → StarsEngine, HwtsEngine) has its own duplication. Should M2 tackle this or leave for M3?

4. **Performance validation:** M1 proved composition-by-value is zero-overhead. But StreamPlatformOps (Phase C) uses virtual dispatch. Need to verify the vtable indirection cost is acceptable on the submit hot path.

---

## 9. Out of Scope (Same as original + updates)

- **XpuStream consolidation** — separate hardware, separate milestone
- **RTS engine ops kernel store** — different layer
- **AICPU scheduler** — separate subsystem
- **v201 DQS ISA helpers** (`stars_dqs_cond_isa_helper.cc`) — separate effort
- **HwtsEngine hierarchy** — deferred to future milestone
