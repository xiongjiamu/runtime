# CANN Runtime Refactoring — Master Plan

**Project:** Consolidation of Kernel Launch Process  
**Started:** 2026-01-30  
**Closed:** 2026-02-12  
**Last Updated:** 2026-02-12  
**Authors:** Luke Cai + Hex (claude_coder) + Hawkeye (code_reviewer)  
**Status:** ✅ CLOSED — See `PROJECT_CLOSURE_DEV_NOTE.md` for full summary

---

## 1. Vision & End Goal

The CANN Runtime kernel launch path is fragmented across multiple class hierarchies, version directories, and duplicated code paths.

### 🎯 END GOAL (Stable)

**A single, unified kernel launch flow** from API call to hardware submission, regardless of the underlying NPU hardware variant (DC/Stars/David/DQS).

```
ALL API calls (any platform):
  rtKernelLaunch() / rtsLaunchKernelWithConfig() / etc.
      │
      ▼
  ApiImpl::KernelLaunch()               ← ONE entry point (no platform overrides)
      │
      ▼
  Context::LaunchKernel() → TaskInfo
      │
      ▼
  Engine::SubmitTask()
      │
      ▼
  TaskSubmitPipeline::Submit()          ← unified pipeline
      │
      ├─ StarsSubmitPipeline            ← Stars SQE
      ├─ DcSubmitPipeline               ← DC SQE
      └─ DavidSubmitPipeline            ← David SQE
```

### Success Criteria (End Goal vs Achieved)

| Metric | Baseline | End Goal | **Achieved** | Status |
|--------|----------|----------|--------------|--------|
| Kernel launch paths | 2 | 1 | **2** | ⏸️ Deferred (Q1 unanswered) |
| ApiImplDavid routing overrides | ~40 | 0 | **~40** | ⏸️ Deferred (Q1 unanswered) |
| DavidSendTask call sites | 70 | 0 | **24** | 🟢 66% reduced |
| Platform static_casts | 59 | <10 | **25** | 🟢 58% reduced |
| Stream data members | 105 | — | **74** | 🟢 30% reduced |
| dynamic_cast calls | 35 | 0 | **0** | ✅ 100% eliminated |
| Test regressions | 0 | 0 | **0** | ✅ |

**Note:** Full unification deferred pending hardware team answer to SQE format question (Q1).

---

## 2. Milestone History

### Milestone 1: Stream Trim Down ✅ COMPLETE

**Duration:** Jan 30 – Feb 3, 2026

**Achieved:**
- Stream: 105 → 74 data members (–30%)
- `stars_david.cc` 2,113 LOC → 204 LOC dispatcher + 5 focused builder files
- Unified `TaskSubmitPipeline` created (feature-flagged)
- 35 `dynamic_cast` eliminated via polymorphic `TaskResManage`
- Zero test regressions

---

### Milestone 2: Composition Over Inheritance ✅ COMPLETE

**Duration:** Feb 3–4, 2026

**Achieved:**
- DavidStream: 39 → 29 overrides (–26%)
- XpuStream: 19 → 15 overrides (–21%)
- Zero `dynamic_cast` remaining
- `TaskSubmitPipeline` activated for Stars/DC paths
- Phase 2C decision: 29 overrides accepted as genuine differences

---

### Milestone 2.5: Consolidation Sprint ✅ COMPLETE

**Duration:** Feb 5, 2026

**Achieved:**
- Override audit complete
- Architecture documentation
- Multi-agent code review process established

---

### Milestone 3: Platform Cast Cleanup ✅ COMPLETE

**Duration:** Feb 6, 2026

**Goal (revised from original plan):** Eliminate platform-specific `static_cast<DavidStream*>` and `static_cast<XpuStream*>` calls that couple launch code to specific stream types.

**What we did:**
- Added virtual methods to Stream base: `GetArgPos()`, `ArgRelease*()`, `GetIsHasArgPool()`
- Refactored `UseArgsPool()` to take `Stream*` instead of `DavidStream*`
- Removed unnecessary casts in task_recycle paths

**Results:**
| Metric | Before M3 | After M3 | Change |
|--------|-----------|----------|--------|
| DavidStream static_casts | 41 | 14 | –66% |
| XpuStream static_casts | 18 | 11 | –39% |
| **Total platform casts** | **59** | **25** | **–58%** |

**Key finding:** stmArgPos is a HIGH-WATER MARK for ring buffer recycling (independently verified by reviewer agent).

**Why we stopped at 58%:**
- Remaining 25 casts are in LoadArgsInfo templates (awkward to virtualize) or acceptable internal coupling
- Diminishing returns — pattern is proven, remaining work is grind
- Decision: document as tech debt, move on

**See:** `m3_closure_justification.md`, `m3_remaining_work_assessment.md`

---

### Milestone 5: David Path Unification 🔄 66% COMPLETE

**Duration:** Feb 9–12, 2026

**Goal:** Reduce direct DavidSendTask calls by routing through unified DavidTaskSubmitter wrapper.

**Achieved:**
- Created `DavidTaskSubmitter` wrapper class with clean API
- Migrated 46 of 70 DavidSendTask call sites (66%)
- Net LOC reduction: –232 lines
- Added `SubmitEx` API for complex patterns

**Why stopped at 66%:**
- Remaining 24 calls have complex patterns (cross-stream submit, state restoration, etc.)
- Forcing them would complicate the wrapper API
- Full unification still blocked by Q1 (SQE format question)
- Diminishing returns — 80/20 rule applies

**See:** `m5_phase2b_summary.md`, `PROJECT_CLOSURE_DEV_NOTE.md`

---

## 3. Remaining Work (To Reach End Goal)

### Gap Analysis: Current State vs End Goal

| Gap | Current | End Goal | Required Work |
|-----|---------|----------|---------------|
| **Kernel launch paths** | 2 | 1 | Delete ApiImplDavid routing overrides |
| **ApiImplDavid overrides** | ~88 total | ~25 genuine | Route through base ApiImpl → pipeline |
| **DavidSendTask** | 70+ call sites | 0 | Build DavidSubmitPipeline, delete callers |
| **Platform casts** | 25 | <10 | Optional — may address opportunistically |

---

### David Path Unification — DEFERRED

**Decision Date:** 2026-02-08  
**Decision:** DEFER until blocking questions resolved  
**Documented in:** `david_path_unification/UNIFIED_RECOMMENDATION_20260208.md`

#### Why Deferred

After independent analysis by main agent + reviewer agent:

1. **SQE format compatibility unanswered** — Does David hardware accept Stars SQE format (`rtStarsSqe_t`) or require David SQE format (`rtDavidSqe_t`)? Without hardware team confirmation, Phase 2 is speculative.

2. **CreateSubmitPipeline bug** — `isDavidPlatform` parameter is IGNORED. David platforms incorrectly get `StarsSubmitPipeline` instead of `DavidSubmitPipeline`. Must fix before unification.

3. **Dual-path architecture works** — The bypass path (`StreamLaunchKernelV2 → DavidSendTask`) is stable, tested, and not causing maintenance pain.

4. **Risk/reward unfavorable** — Breaking kernel launches = breaking the most critical path. Benefit is conceptual cleanliness, not functionality.

5. **M1-M3 were natural stopping point** — 30% Stream reduction, 58% cast reduction, major LOC cleanup. Real wins achieved.

#### Re-entry Criteria

Revisit David unification when ANY of:
- Dual-path causes actual maintenance problem
- Hardware team answers SQE format question
- Business requirement mandates single path
- Excess bandwidth with no higher-priority work

#### Tech Debt Noted

- `CreateSubmitPipeline()` ignores `isDavidPlatform` — fix opportunistically
- `DavidSubmitPipeline` exists but unused — ready when needed
- 88 ApiImplDavid overrides — ~25 are genuine, rest are routing

---

### Milestone 4: Architecture Documentation & Cleanup ✅ COMPLETE

**Duration:** Feb 8, 2026

**Goal:** Document the dual-path architecture clearly, clean up what we can safely, prepare for future unification.

**Achieved:**

| Phase | Deliverable |
|-------|-------------|
| 4A | Architecture diagram (ASCII), path comparison, key files mapped |
| 4B | Full audit of 88 overrides: 61 genuine, 27 potential unification |
| 4C | Fixed misleading comments; no safe code cleanups found |
| 4D | Re-entry plan with prerequisites, steps, validation checklist |

**Key findings:**
- 4 kernel launch overrides deletable when Q1 answered
- 23 event/notify/memory overrides could unify (future work)
- 61 overrides are genuine David differences (keep forever)

**Files created:**
- `milestone4_architecture_doc/phase4a_architecture_diagram.md`
- `milestone4_architecture_doc/phase4b_override_audit.md`
- `milestone4_architecture_doc/phase4c_cleanup_candidates.md`
- `milestone4_architecture_doc/phase4d_reentry_plan.md`
- `PENDING_QUESTIONS.md` — Q1 blocks unification

---

### Future Milestones (Part of This Project)

**XPU Path Unification:** ⏸️ **DEFERRED — LOW VALUE**
- Comprehensive review found XPU uses **different driver** (TPRT vs NPU HAL)
- `TprtSqe_t` format **incompatible** with `rtStarsSqe_t`
- XpuSubmitPipeline would share **zero code** with Stars/David pipelines
- Current code is clean: 142 LOC, 1 dispatch point, 3K+ tests
- **Decision (2026-02-08):** DEFER — interface unification without code reuse is low value
- **See:** `xpu_path_analysis.md`

**Dead Code Cleanup:** Remove DavidSendTask, XpuSendTask, legacy paths after unification stabilizes.

### Project Structure (Updated 2026-02-08)
```
Kernel Launch Path Consolidation (This Project)
├── M1-M4: Stream Cleanup ✅ COMPLETE
├── David Path Unification ⏸️ DEFERRED (SQE format question)
│   └── DavidSubmitPipeline exists, needs routing change
├── XPU Path Unification ❌ DEFERRED (different driver, zero code sharing)
│   └── Uses TPRT driver, incompatible with NPU HAL pipeline
└── DC Path: Already unified ✅
```

---

## 4. Key Design Principles

1. **End goal is stable; intermediate targets are flexible** — adapt as we learn
2. **Compose by value, not pointer** — sub-objects as direct members
3. **Feature flags for behavioral changes** — always allow rollback
4. **Incremental commits, full UT after each** — zero regressions non-negotiable
5. **Analyze before coding** — write plan, identify blast radius, then execute
6. **Multi-agent review** — independent verification before major changes

---

## 5. Project Timeline

| Milestone | Effort | Status |
|-----------|--------|--------|
| M1: Stream Trim Down | 4 days | ✅ Complete |
| M2: Composition Over Inheritance | 2 days | ✅ Complete |
| M2.5: Consolidation Sprint | 1 day | ✅ Complete |
| M3: Platform Cast Cleanup | 1 day | ✅ Complete |
| M4: Architecture Doc & Cleanup | 1 day | ✅ Complete |
| M5: David Path Unification | 4 days | 🔄 66% Complete |
| **PROJECT CLOSED** | **14 days total** | **2026-02-12** |

### Future Work (When Blockers Clear)
- Full David unification (blocked by Q1: SQE format)
- XpuStream consolidation (low value — different driver)
- Remaining 24 DavidSendTask migrations (optional)

---

## 6. Lessons Learned

### From M3 Cast Cleanup
- **Independent verification works:** Reviewer agent confirmed stmArgPos findings without seeing coder's reasoning
- **Deep investigation before conclusions:** Trace full flow, check WHY code is structured that way
- **Know when to stop:** 58% reduction with proven pattern > chasing 100%

### From David Unification Analysis (Deferred)
- **Two agents catch more bugs than one:** Main agent found kernel bypass issue; reviewer found CreateSubmitPipeline bug
- **Discuss before proposing major changes:** Independent analysis → collective proposal → unified recommendation
- **Risk/reward matters:** Working architecture > conceptual cleanliness when unknowns remain
- **Unanswered questions block progress:** SQE format compatibility was identified as critical but never resolved
- **Know when to defer:** Deferred tech debt with clear re-entry criteria > pushing forward on incomplete analysis

### Process Improvements
- Multi-round review until consensus
- Human oversight for scope decisions
- Document rationale for closure decisions
- **Separate reassessment after breaks** — fresh eyes catch drift
