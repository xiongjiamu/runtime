# M3 Phase 2: Engine Hierarchy Simplification

**Status:** 🔧 IN PROGRESS  
**Started:** 2026-02-05  
**Predecessor:** Phase 1 (Analysis & Preparation) — complete

---

## Goal

Evaluate and document the Engine class hierarchy. Determine what (if anything) can be simplified before Phase 3 (David Path Unification).

---

## Current Engine Hierarchy

```
Engine (base)
├── StarsEngine (Stars/David — lifecycle, recycling, monitoring)
├── DirectHwtsEngine (HWTS direct mode)
└── AsyncHwtsEngine (HWTS async mode)
```

### StarsEngine Overrides (17 methods)

From Phase 1A analysis:

| # | Override | Category | LOC | Decision |
|---|----------|----------|-----|----------|
| 1 | `Init()` | Lifecycle | ~50 | KEEP |
| 2 | `Start()` | Lifecycle | ~20 | KEEP |
| 3 | `Stop()` | Lifecycle | ~30 | KEEP |
| 4 | `Run()` | Thread | ~100 | KEEP |
| 5 | `~StarsEngine()` | Lifecycle | ~20 | KEEP |
| 6 | `SyncTask()` | Sync | ~150 | KEEP |
| 7 | `DvppWaitGroup()` | Stars feature | ~80 | KEEP |
| 8 | `TaskReclaim()` | Recycling | ~60 | KEEP |
| 9 | `TaskReclaimByStm()` | Recycling | ~40 | KEEP |
| 10 | `TaskReclaimAllForNoRes()` | Recycling | ~50 | KEEP |
| 11 | `TryRecycleTask()` | Recycling | ~30 | KEEP |
| 12 | `CheckMonitorThreadAlive()` | Health | ~20 | KEEP |
| 13 | `WakeUpRecycleThread()` | Recycling | ~10 | KEEP |
| 14 | `RecycleThreadDo()` | Recycling | ~200 | KEEP |
| 15 | `RecycleSeparatedStmByFinishedId()` | Recycling | ~80 | KEEP |
| 16 | `SendTask()` | Submit | ~791 | KEEP (fallback) |
| 17 | `SubmitSend()` | Submit | ~250 | KEEP (delegation) |

---

## Phase 2A: Evaluate StarsEngine::SendTask

### Current Role

`StarsEngine::SendTask()` (791 LOC) is the legacy submit path:

```cpp
rtError_t StarsEngine::SendTask(TaskInfo *submitTask, Stream *stm, 
                                 uint32_t *flipTaskId, int32_t timeout)
{
    TryRecycleTask(stm);           // Opportunistic recycling
    SendingWaitProc(stm);          // Wait if stream limited
    // ... SQE construction ...
    halSqTaskSend();               // Send to hardware
    // ... flip task handling ...
}
```

### With Pipeline Active

```
Engine::SubmitTask()
    │
    ├─ [RT_USE_SUBMIT_PIPELINE && pipeline != nullptr]
    │   └─ pipeline->Submit()  ← PRIMARY PATH (StarsSubmitPipeline)
    │
    └─ [else — fallback]
        └─ AllocTaskAndSend() → StarsEngine::SendTask()  ← FALLBACK
```

### Decision: KEEP

**Rationale:**
1. Pipeline is primary, but `SendTask()` is fallback for edge cases
2. Removing would require proving ALL paths go through pipeline
3. 791 LOC is significant risk for marginal benefit
4. M3 focus should be David unification, not Stars refactoring

**Action:** Document role, no code changes.

---

## Phase 2B: Evaluate StarsEngine::SubmitSend

### Current Role

`StarsEngine::SubmitSend()` (~250 LOC) handles the non-fast-launch path:

```cpp
rtError_t StarsEngine::SubmitSend(TaskInfo *submitTask, Stream *stm)
{
    // Process observers
    // ProcessTaskWait if needed
    // Software SQE handling
    // halSqTaskSend()
}
```

### With Pipeline Active

```
TaskSubmitPipeline::SubmitNormal()
    │
    └─ Engine::SubmitTaskNormal()
        │
        └─ engine->SubmitSend()  ← VIRTUAL DISPATCH
            │
            ├─ StarsEngine::SubmitSend()     ← Stars/David
            ├─ DirectHwtsEngine::SubmitSend() ← HWTS direct
            └─ AsyncHwtsEngine::SubmitSend()  ← HWTS async
```

### Decision: KEEP

**Rationale (from M2 Phase 3B):**
1. Different engine types have fundamentally different non-fast logic
2. Only 40% code overlap between Stars and HWTS paths
3. Template method abstraction would add complexity without benefit
4. Virtual dispatch is correct pattern for engine polymorphism

**Action:** Document role, no code changes.

---

## Phase 2C: Evaluate Remaining StarsEngine Overrides

### Category: Lifecycle (5 overrides)

| Override | Purpose | Fold? |
|----------|---------|-------|
| `Init()` | Create monitor/recycle threads | NO — Stars-specific threads |
| `Start()` | Start threads | NO — Stars-specific |
| `Stop()` | Stop threads | NO — Stars-specific |
| `Run()` | Monitor thread entry | NO — Stars-specific |
| `~StarsEngine()` | Cleanup | NO — Stars-specific |

**Decision: KEEP ALL** — Thread management is inherently platform-specific.

### Category: Recycling (7 overrides)

| Override | Purpose | Fold? |
|----------|---------|-------|
| `TaskReclaim()` | Reclaim by stream ID | NO — CQ-based |
| `TaskReclaimByStm()` | Per-stream reclaim | NO — CQ-based |
| `TaskReclaimAllForNoRes()` | Emergency reclaim | NO — CQ-based |
| `TryRecycleTask()` | Opportunistic | NO — CQ-based |
| `WakeUpRecycleThread()` | Wake thread | NO — Stars threads |
| `RecycleThreadDo()` | Recycle logic | NO — CQ-based |
| `RecycleSeparatedStmByFinishedId()` | Separated streams | NO — CQ-based |

**Decision: KEEP ALL** — CQ-based recycling is Stars-specific. HWTS engines have different recycling.

### Category: Monitoring (1 override)

| Override | Purpose | Fold? |
|----------|---------|-------|
| `CheckMonitorThreadAlive()` | Health check | NO — Stars threads |

**Decision: KEEP** — Stars-specific thread monitoring.

### Category: Features (1 override)

| Override | Purpose | Fold? |
|----------|---------|-------|
| `DvppWaitGroup()` | DVPP group wait | NO — Stars-only API |

**Decision: KEEP** — Stars-only feature.

---

## Phase 2 Summary

### Outcome: NO CODE CHANGES

All 17 StarsEngine overrides should remain:

| Category | Count | Decision |
|----------|-------|----------|
| Lifecycle | 5 | KEEP (Stars threads) |
| Recycling | 7 | KEEP (CQ-based) |
| Submit | 2 | KEEP (fallback + delegation) |
| Monitoring | 1 | KEEP (Stars threads) |
| Features | 1 | KEEP (Stars-only) |
| **Total** | **17** | **ALL KEEP** |

### Documentation Deliverable

This document serves as the Phase 2 deliverable:
- ✅ Evaluated all 17 overrides
- ✅ Documented rationale for each decision
- ✅ Confirmed no Engine hierarchy changes needed for M3

### Clarified Architecture

```
Engine (base)
├── SubmitTask() → delegates to pipeline (primary)
├── SubmitTaskNormal() → virtual SubmitSend() (non-fast)
└── Base stubs for lifecycle/recycling (no-op)

StarsEngine (Stars/David)
├── Lifecycle: Init/Start/Stop/Run/dtor (Stars threads)
├── Recycling: 7 methods (CQ-based recycling)
├── Submit: SendTask (fallback), SubmitSend (non-fast)
├── Monitoring: CheckMonitorThreadAlive
└── Features: DvppWaitGroup

Pipeline (composition, not inheritance)
├── StarsSubmitPipeline (Stars/David SQE)
├── DcSubmitPipeline (DC SQE)
└── DavidSubmitPipeline (David SQE — Phase 3A target)
```

---

## Next: Phase 3

With Phase 2 complete (documentation only, no changes), proceed to Phase 3:
- **3A:** Update DavidSubmitPipeline to construct David SQE directly
- **3B:** Delete ~72 ApiImplDavid routing overrides
- **3C:** Validation + capture mode tests
- **3D:** Gradual rollout
