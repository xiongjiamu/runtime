# Milestone 3: Engine + David Path Unification

**Status:** 🔧 IN PROGRESS (Phase 1-2 complete)  
**Predecessor:** Milestone 2 (Composition Over Inheritance) — complete  
**Branch:** TBD  
**Estimated Duration:** 2-3 weeks

---

## Goal

Achieve the **single unified kernel launch path** vision from the Master Plan:

1. **Fold StarsEngine into base Engine** — eliminate unnecessary inheritance
2. **Unify David's fast path into the pipeline** — eliminate ApiImplDavid routing overrides
3. **All platforms through one code path:** `ApiImpl → Context → Engine → TaskSubmitPipeline`

### Target End State

```
rtKernelLaunch() etc.
    │
    ▼
ApiImpl::KernelLaunch()               ← no David override (deleted)
    │
    ▼
Context::LaunchKernel() → Engine::SubmitTask()
    │
    ▼
TaskSubmitPipeline::Submit()
    ├─ StarsSubmitPipeline            ← Stars SQE
    ├─ DcSubmitPipeline               ← DC SQE
    └─ DavidSubmitPipeline            ← David SQE (NEW in M3)
```

---

## Key Finding (from M2 Analysis)

**David IS a Stars platform with additional features.** Evidence:
- `isStars = true` in device registration (910_95/dev_info_reg.cc:208)
- Path A (Stars SQE via Engine::SubmitTask) already works on David hardware
- `TaskResManageDavid` inherits Stars task resource management
- Factory creates `StarsSubmitPipeline` for David

**ApiImplDavid Override Categorization (55+ methods):**

| Category | Count | Description | Action |
|---|---|---|---|
| **Routing Overrides** | ~40 | Thin wrappers: same validation as base, redirect to `_c.cc → DavidSendTask` | DELETE |
| **Device/Error Mgmt** | ~10 | Genuinely different David logic (DeviceTaskAbort, GetErrorVerbose, etc.) | KEEP |
| **David-Only HW Features** | ~5 | David-specific capabilities (CmoTaskLaunch, UbDbSend, etc.) | KEEP |

The ~40 routing overrides exist because of a **routing choice**, not architectural necessity. Deleting them makes calls fall through to base `ApiImpl`, which routes through Context → Engine → Pipeline.

---

## Phase Structure

### Phase 1: Analysis & Preparation ✅ COMPLETE

| Phase | Description | Risk | Depends On | Status |
|---|---|---|---|---|
| 1A | StarsEngine override analysis | — | M2 | ✅ Done |
| 1B | ApiImplDavid full categorization (97 methods) | — | — | ✅ Done |
| 1C | Context → Engine path compatibility for David | — | 1B | ✅ Done |

### Phase 2: Engine Hierarchy Simplification

| Phase | Description | Risk | Depends On | Status |
|---|---|---|---|---|
| 2A | Evaluate StarsEngine::SendTask — fold or keep | Low | 1A | Pending |
| 2B | Evaluate StarsEngine::SubmitSend — fold or keep | Low | 2A | Pending |
| 2C | Fold remaining StarsEngine overrides (lifecycle, monitoring, recycling) | Med | 2B | Pending |

### Phase 3: David Path Unification

| Phase | Description | Risk | Depends On | Status |
|---|---|---|---|---|
| 3A | Build DavidSubmitPipeline (David SQE in pipeline) | Med | 1C, 2C | Pending |
| 3B | Delete ApiImplDavid routing overrides (~40 methods) | Med | 3A | Pending |
| 3C | Feature flag + validation + soak | Low | 3B | Pending |

---

## Phase 1: Analysis & Preparation

### Phase 1A: StarsEngine Override Analysis

**Objective:** Understand what `StarsEngine` adds over base `Engine` and whether these can be folded.

**StarsEngine overrides (17 methods):**

| Override | Category | Notes |
|---|---|---|
| `Init()` | Lifecycle | Creates monitor/recycle threads |
| `Start()` | Lifecycle | Starts threads |
| `Stop()` | Lifecycle | Stops threads |
| `Run()` | Thread | Monitor thread entry point |
| `~StarsEngine()` | Lifecycle | Destructor |
| `SyncTask()` | Sync | Stars-specific sync logic |
| `DvppWaitGroup()` | Stars feature | DVPP group wait |
| `TaskReclaim()` | Recycling | Task reclamation |
| `TaskReclaimByStm()` | Recycling | Per-stream reclamation |
| `TaskReclaimAllForNoRes()` | Recycling | Reclaim when no resources |
| `TryRecycleTask()` | Recycling | Opportunistic recycling |
| `CheckMonitorThreadAlive()` | Health | Thread health check |
| `WakeUpRecycleThread()` | Recycling | Wake recycle thread |
| `RecycleThreadDo()` | Recycling | Recycle thread logic |
| `RecycleSeparatedStmByFinishedId()` | Recycling | Separated stream recycling |
| **`SendTask()`** | Submit | Task send with SQE construction |
| **`SubmitSend()`** | Submit | High-level submit wrapper |

**Key insight:** Most overrides are lifecycle/recycling/monitoring — genuinely different from base Engine. The critical ones for unification are `SendTask()` and `SubmitSend()`.

**Analysis Tasks:**
1. Compare `StarsEngine::SendTask()` vs `Engine::SendTask()` (base is empty stub)
2. Compare `StarsEngine::SubmitSend()` vs `Engine::SubmitSend()` (base is empty stub)
3. Determine if pipeline already handles the submit path (making these dead code)
4. Document thread management approach differences

**Deliverable:** `phase_1_analysis/1a_stars_engine_analysis.md`

---

### Phase 1B: ApiImplDavid Full Categorization

**Objective:** Categorize every ApiImplDavid override method and confirm delete/keep decision.

**Method:**
1. List all ~55 methods in ApiImplDavid
2. For each, examine implementation:
   - Does it just validate + call `_c.cc` function? → ROUTING (delete)
   - Does it have genuinely different logic? → KEEP
   - Is it a David-only feature? → KEEP
3. Document the final keep list

**Expected Breakdown:**

| Category | Methods | Example |
|---|---|---|
| Kernel Launch routing | ~8 | KernelLaunch, KernelLaunchWithHandle, LaunchKernel, etc. |
| Memcpy routing | ~5 | MemcpyAsync, MemCopy2DAsync, MemsetAsync, etc. |
| Event routing | ~5 | EventCreate, EventRecord, EventReset, StreamWaitEvent, etc. |
| Notify routing | ~8 | NotifyWait, NotifyRecord, CntNotify*, etc. |
| Stream ops routing | ~8 | StreamClear, StreamActive, StreamSwitchN, etc. |
| Model ops routing | ~4 | ModelAbort, ModelEndGraph, ModelExit, etc. |
| Debug/DFX routing | ~4 | DatadumpInfoLoad, DebugRegister, ProfilerTrace, etc. |
| **Subtotal: Routing** | **~42** | → DELETE |
| Device/Error mgmt | ~8 | DeviceTaskAbort, GetErrorVerbose, RepairError, DeviceResourceClean, etc. |
| David-only HW | ~5 | CmoTaskLaunch, UbDbSend, UbDirectSend, GetDevResAddress, etc. |
| **Subtotal: Keep** | **~13** | → KEEP |

**Deliverable:** `phase_1_analysis/1b_apiimpldavid_categorization.md`

---

### Phase 1C: Context → Engine Path Compatibility

**Objective:** Verify that David can flow through the Context → Engine → Pipeline path.

**Analysis Tasks:**
1. Trace `ApiImpl::KernelLaunch()` → `Context::LaunchKernel()` → `Engine::SubmitTask()`
2. Identify any David-specific TaskInfo fields that Context layer doesn't populate
3. Verify pipeline's `DavidSubmitPipeline` can access all required task data
4. Document any gaps requiring code changes

**Key Questions:**
- Does Context create TaskInfo identically for David vs Stars?
- Are there David-specific SQE fields not available via TaskInfo?
- Does David's `AllocTaskInfoForCapture` (position-based) differ from Context's allocation?

**Deliverable:** `phase_1_analysis/1c_context_path_compatibility.md`

---

## Phase 2: Engine Hierarchy Simplification

### Phase 2A: StarsEngine::SendTask Evaluation

**Objective:** Determine if `StarsEngine::SendTask()` can be folded into base Engine.

**Current State:**
- `Engine::SubmitTask()` already uses pipeline via `RawDevice::GetSubmitPipeline()`
- Pipeline's `StarsSubmitPipeline::Submit()` handles Stars SQE construction
- `StarsEngine::SendTask()` also constructs Stars SQE via `ToConstructSqe()`

**Analysis:**
1. Is `StarsEngine::SendTask()` still called after pipeline activation?
2. Compare code paths: pipeline vs SendTask
3. If pipeline handles it, `SendTask()` is dead code → can fold/delete

**Possible Outcomes:**
- **Fold:** Move SendTask logic into base Engine (if still needed)
- **Delete:** Remove if pipeline makes it dead code
- **Keep:** If StarsEngine needs it for non-pipeline paths

**Deliverable:** `phase_2_engine/2a_sendtask_evaluation.md`

---

### Phase 2B: StarsEngine::SubmitSend Evaluation

**Objective:** Determine if `StarsEngine::SubmitSend()` can be folded.

**Current State (from M2 Phase 3B):**
- Non-fast path uses Engine virtual dispatch (correct for HWTS polymorphism)
- Only 40% code overlap with base
- Accepted delegation pattern in M2

**Re-evaluation:**
1. With pipeline handling submit, does SubmitSend become simpler?
2. Can delegation pattern be improved?
3. Document final decision

**Deliverable:** `phase_2_engine/2b_submitsend_evaluation.md`

---

### Phase 2C: Fold Remaining StarsEngine Overrides

**Objective:** Simplify Engine hierarchy by folding what can be folded.

**Candidates:**
- Lifecycle methods (Init/Start/Stop) — likely must stay (thread management)
- Recycling methods — likely must stay (Stars-specific recycling)
- Thread management — likely must stay

**Approach:**
1. For each override, ask: "Does base Engine need this behavior?"
2. If yes, move to base with platform flag
3. If no (Stars-only), keep as override

**Expected Outcome:** StarsEngine remains but with cleaner separation — submit logic in pipeline, only lifecycle/recycling in StarsEngine.

**Deliverable:** `phase_2_engine/2c_override_reduction.md`

---

## Phase 3: David Path Unification

### Phase 3A: Build DavidSubmitPipeline

**Objective:** Create a pipeline implementation that constructs David SQE format.

**Design:**

```cpp
class DavidSubmitPipeline : public TaskSubmitPipeline {
public:
    // Override to build David SQE instead of Stars SQE
    rtError_t BuildAndSend(TaskInfo *task, Stream *stream, 
                           rtTsCommand_t &cmd) override;
    
private:
    // David SQE construction (extract from DavidSendTask)
    void ToConstructDavidSqe(TaskInfo *task, rtDavidSqe_t &sqe);
};
```

**Implementation Steps:**
1. Create `david_submit_pipeline.hpp/cc` in `src/runtime/feature/src/task/`
2. Extract SQE construction from `DavidSendTask()` → `ToConstructDavidSqe()`
3. Implement pipeline hooks (ValidateStream, AcquireLock, BuildAndSend, etc.)
4. Wire up factory to create DavidSubmitPipeline for David devices
5. Feature-flag: `RT_USE_DAVID_PIPELINE`

**Key Challenge:** David's `_c.cc` functions do more than SQE construction:
- Lock acquisition/release patterns
- Position-based task allocation
- Capture mode handling
- Post-processing

Must ensure pipeline handles all of these, or they must be preserved in a different form.

**Deliverable:** `phase_3_david/3a_david_pipeline_impl.md` + code

---

### Phase 3B: Delete ApiImplDavid Routing Overrides

**Objective:** Remove ~40 routing overrides so calls fall through to base ApiImpl.

**Approach:**
1. Start with lowest-risk methods (rarely called)
2. Delete override, run tests
3. Verify calls flow through Context → Engine → Pipeline
4. Iterate until all routing overrides deleted

**Deletion Order (suggested):**
1. Debug/Profiling routing (~4 methods) — low traffic
2. Model ops routing (~4 methods) — specific use cases
3. Stream ops routing (~8 methods) — verify stream paths
4. Notify routing (~8 methods) — verify notify subsystem
5. Event routing (~5 methods) — verify event subsystem
6. Memcpy routing (~5 methods) — higher traffic, more risk
7. Kernel launch routing (~8 methods) — highest traffic, most risk

**Validation per batch:**
- Full UT suite (David API, David Task, Engine, 910B)
- Verify TaskSubmitPipeline::Submit() is called (logging/tracing)
- Performance sanity check

**Deliverable:** `phase_3_david/3b_override_deletion.md` + commits

---

### Phase 3C: Feature Flag + Validation + Soak

**Objective:** Safe rollout with ability to revert.

**Feature Flags:**
- `RT_USE_DAVID_PIPELINE` — enables DavidSubmitPipeline
- `RT_DISABLE_APIIMPLDAVID_ROUTING` — disables routing overrides

**Validation Checklist:**
- [ ] All David API tests pass (329+ tests)
- [ ] All David Task tests pass (200+ tests)
- [ ] All 910B tests pass (700+ tests)
- [ ] All Engine tests pass (100+ tests)
- [ ] Performance benchmarks show no regression
- [ ] Memory usage unchanged
- [ ] Lock ordering preserved (verify via instrumentation)

**Soak Period:**
- Run with flags enabled for 1 week in test environment
- Monitor for regressions
- Then remove flags and make new path permanent

**Deliverable:** `phase_3_david/3c_validation.md`

---

## Success Criteria

| Metric | M2 Baseline | M3 Target |
|---|---|---|
| ApiImplDavid overrides | 55+ | ~15 |
| DavidSendTask call sites | 67 | 0 (dead code) |
| Kernel launch paths | 2 (pipeline + David bypass) | 1 (all via pipeline) |
| Engine subclasses | 3 (Engine, StarsEngine, HwtsEngine) | 3 (cleaner separation) |
| Test regressions | 0 | 0 |

---

## Risk Register

| Risk | Likelihood | Impact | Mitigation |
|---|---|---|---|
| David SQE construction differs subtly from _c.cc paths | Medium | High | Extract exact logic from DavidSendTask, line-by-line audit |
| Lock ordering changes cause deadlocks | Medium | Critical | Preserve exact lock pattern from _c.cc paths |
| Performance regression on hot path | Medium | High | Benchmark before/after, feature-flag for rollback |
| Context layer doesn't populate all David TaskInfo fields | Low | Medium | Phase 1C analysis identifies gaps early |
| HwtsEngine affected by Engine base changes | Low | Medium | HwtsEngine unchanged, verify no regressions |

---

## Timeline Estimate

| Phase | Effort | Dependencies |
|---|---|---|
| Phase 1 (Analysis) | 2-3 days | M2 complete |
| Phase 2 (Engine) | 3-4 days | Phase 1 |
| Phase 3 (David) | 5-7 days | Phase 2 |
| Validation/Soak | 3-5 days | Phase 3 |
| **Total** | **~2-3 weeks** | |

---

## Documentation Index

| File | Contents |
|------|----------|
| `README.md` | This file |
| `phase_1_analysis/1a_stars_engine_analysis.md` | StarsEngine override analysis |
| `phase_1_analysis/1b_apiimpldavid_categorization.md` | Full ApiImplDavid method categorization |
| `phase_1_analysis/1c_context_path_compatibility.md` | Context → Engine path for David |
| `phase_2_engine/2a_sendtask_evaluation.md` | SendTask fold/keep decision |
| `phase_2_engine/2b_submitsend_evaluation.md` | SubmitSend fold/keep decision |
| `phase_2_engine/2c_override_reduction.md` | StarsEngine override reduction |
| `phase_3_david/3a_david_pipeline_impl.md` | DavidSubmitPipeline design + impl |
| `phase_3_david/3b_override_deletion.md` | ApiImplDavid override deletion log |
| `phase_3_david/3c_validation.md` | Validation checklist + results |
| `captains_log.md` | Chronological development log |
