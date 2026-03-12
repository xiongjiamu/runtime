# CANN Runtime Refactoring — Project Closure Dev Note

**Project:** Kernel Launch Path Consolidation  
**Duration:** 2026-01-30 to 2026-02-12 (14 days)  
**Authors:** Luke Cai, Hex (claude_coder), Hawkeye (code_reviewer)  
**Status:** ✅ CLOSED

---

## Executive Summary

This project consolidated the CANN Runtime kernel launch paths, achieving significant code quality improvements while maintaining 100% test compatibility. The work proceeded through 5 milestones, with the final milestone (M5) achieving partial completion before diminishing returns led to project closure.

### Key Achievements

| Metric | Before | After | Change |
|--------|--------|-------|--------|
| Stream data members | 105 | 74 | **–30%** |
| DavidStream overrides | 39 | 29 | **–26%** |
| `dynamic_cast` calls | 35 | 0 | **–100%** |
| Platform `static_cast` | 59 | 25 | **–58%** |
| `stars_david.cc` LOC | 2,113 | 204 | **–90%** |
| DavidSendTask (targets) | 70 | 24 | **–66%** |
| Test regressions | 0 | 0 | ✅ |

---

## Milestone Summary

### M1: Stream Trim Down ✅
**Duration:** Jan 30 – Feb 3

- Reduced Stream from 105 to 74 data members (–30%)
- Broke up monolithic `stars_david.cc` (2,113 LOC → 204 LOC dispatcher + 5 focused builders)
- Created unified `TaskSubmitPipeline` abstraction (feature-flagged)
- Eliminated 35 `dynamic_cast` via polymorphic `TaskResManage`

### M2: Composition Over Inheritance ✅
**Duration:** Feb 3–4

- Reduced DavidStream overrides from 39 to 29 (–26%)
- Reduced XpuStream overrides from 19 to 15 (–21%)
- Activated `TaskSubmitPipeline` for Stars/DC paths
- Achieved zero `dynamic_cast` remaining

### M2.5: Consolidation Sprint ✅
**Duration:** Feb 5

- Full override audit completed
- Architecture documentation created
- Multi-agent code review process established

### M3: Platform Cast Cleanup ✅
**Duration:** Feb 6

- Reduced platform-specific `static_cast` from 59 to 25 (–58%)
- Added virtual methods to Stream base: `GetArgPos()`, `ArgRelease*()`, `GetIsHasArgPool()`
- Key finding: `stmArgPos` is a HIGH-WATER MARK for ring buffer recycling (independently verified)

### M4: Architecture Documentation ✅
**Duration:** Feb 8

- Created comprehensive architecture diagrams
- Full audit of 88 ApiImplDavid overrides (61 genuine, 27 potential unification)
- Documented re-entry plan for future David unification
- Created PENDING_QUESTIONS.md for blocking questions

### M5: David Path Unification 🔄 (66% Complete)
**Duration:** Feb 9–12

- Created `DavidTaskSubmitter` wrapper class
- Migrated 46 of 70 DavidSendTask call sites (66%)
- Net LOC reduction: –232 lines
- Remaining 24 calls are complex patterns (documented as tech debt)

---

## Architecture Overview

### Current State (Post-Refactoring)

```
Kernel Launch Paths:

Path A: Stars/DC (Unified Pipeline)
┌─────────────────────────────────────────────────────────────┐
│  rtKernelLaunch() → ApiImpl::KernelLaunch()                │
│       │                                                     │
│       ▼                                                     │
│  Context::LaunchKernel() → Engine::SubmitTask()            │
│       │                                                     │
│       ▼                                                     │
│  TaskSubmitPipeline::Submit()                              │
│       │                                                     │
│       ├── StarsSubmitPipeline → halSqTaskSend()            │
│       └── DcSubmitPipeline → halSqTaskSend()               │
└─────────────────────────────────────────────────────────────┘

Path B: David (Bypass Path - Stable)
┌─────────────────────────────────────────────────────────────┐
│  rtKernelLaunch() → ApiImplDavid::StreamLaunchKernelV2()   │
│       │                                                     │
│       ▼                                                     │
│  DavidSendTask() → halSqTaskSend()                         │
│                                                             │
│  [Many calls now routed through DavidTaskSubmitter wrapper] │
└─────────────────────────────────────────────────────────────┘
```

### Key Files Modified

| File | Purpose | Changes |
|------|---------|---------|
| `task_submit_pipeline.cc` | Unified submission pipeline | Factory pattern for platform dispatch |
| `david_task_submitter.cc` | Wrapper for David tasks | Encapsulates lock/alloc/init/send/unlock |
| `stars_david.cc` | SQE builders | Broke into 5 focused files |
| `stream.hpp` | Stream base class | Added virtual methods for arg management |
| `model_c.cc`, `stream_c.cc`, etc. | API layer | Migrated to DavidTaskSubmitter |

---

## Deferred Work & Tech Debt

### Full David Path Unification — DEFERRED

**Blocking Question (Q1):** Does David hardware accept Stars SQE format (`rtStarsSqe_t`) or require David-specific format (`rtDavidSqe_t`)?

Until hardware team answers this question, full unification is speculative.

**Re-entry Criteria:**
- Q1 answered by hardware team
- Business requirement mandates single path
- Dual-path causes maintenance problems
- Excess bandwidth with no higher-priority work

### Remaining DavidSendTask Calls (24)

These calls were intentionally not migrated due to complex patterns:

| File | Calls | Reason |
|------|-------|--------|
| aix_c.cc | 4 | Conditional kernel launch paths |
| profiler_c.cc | 3 | Void return, non-standard flow |
| dvpp_c.cc | 3 | Similar to aix_c.cc |
| aicpu_c.cc | 3 | Similar to aix_c.cc |
| stream_c.cc | 2 | Cross-stream submit, complex notify |
| event_c.cc | 2 | State restoration, timeout handling |
| count_notify.cc | 2 | Standard (could migrate) |
| dqs_c.cc | 2 | Standard (could migrate) |
| fusion_c.cc | 1 | Conditional path |
| device_error_proc_c.cc | 1 | Standard (could migrate) |
| api_impl_david.cc | 1 | Comment only |

**Note:** The ~7 "standard" calls could be migrated but offer diminishing returns.

### XPU Path Unification — DEFERRED

XPU uses different driver (TPRT vs NPU HAL) with incompatible SQE format. Unification would share zero code. Current XPU code is clean (142 LOC, 1 dispatch point, 3K+ tests). Low value.

---

## Test Validation

All tests passing at project close:

| Test Suite | Count | Status |
|------------|-------|--------|
| runtime_utest_api_david | 329+ | ✅ |
| DavidStreamTest | 41 | ✅ |
| StarsTaskTest | Various | ✅ |
| DavidTaskTest | Various | ✅ |
| Full UT suite | 1000+ | ✅ |

**Known pre-existing issues:**
- `UbStreamTest.LaunchKernel_1` — hangs (unrelated to refactoring)
- `DeviceTest.Eventid_FreeEventIdFromDrv` — null param check

---

## Design Decisions & Rationale

### 1. DavidTaskSubmitter Wrapper

**Decision:** Create wrapper class instead of modifying DavidSendTask directly.

**Rationale:**
- Preserves backward compatibility
- Allows incremental migration
- Easier rollback if issues found
- Clear separation of concerns

### 2. Stop at 66% Migration

**Decision:** Accept 24 remaining DavidSendTask calls as tech debt.

**Rationale:**
- Remaining patterns are genuinely complex
- Forcing them would complicate the wrapper API
- Diminishing returns (80/20 rule)
- Full unification blocked by Q1 anyway

### 3. Keep Dual Launch Paths

**Decision:** Maintain separate Stars/DC and David paths.

**Rationale:**
- SQE format compatibility unconfirmed
- David bypass path is stable and tested
- Risk/reward unfavorable for forced unification
- Architecture documented for future work

---

## Lessons Learned

### Technical

1. **Independent verification catches bugs:** Reviewer agent found `CreateSubmitPipeline` bug that main agent missed.
2. **Trace full flow before conclusions:** `stmArgPos` analysis required understanding ring buffer recycling.
3. **Know when to stop:** 58% cast reduction with proven pattern > chasing 100%.

### Process

1. **Multi-agent review works:** Two perspectives catch more issues.
2. **Document deferral criteria:** Clear re-entry conditions prevent scope creep.
3. **Incremental commits + full UT:** Zero regressions throughout 93 commits.

### Project Management

1. **Stable end goal, flexible milestones:** Adapted plan as we learned.
2. **Risk/reward assessment:** Rejected appealing but risky changes.
3. **Fresh eyes after breaks:** Reassessment caught drift from original goals.

---

## File Reference

### Documentation

| File | Purpose |
|------|---------|
| `MASTER_PLAN.md` | Project vision and milestone history |
| `PROJECT_STATUS.md` | Current metrics and status |
| `PENDING_QUESTIONS.md` | Blocking questions (Q1 = SQE format) |
| `m5_phase2b_summary.md` | M5 migration details |
| `milestone4_architecture_doc/` | Architecture diagrams and audits |
| `david_path_unification/` | Unification analysis (deferred) |

### Key Source Files

| File | Changes |
|------|---------|
| `src/runtime/feature/src/task/task_submit_pipeline.cc` | Unified pipeline |
| `src/runtime/feature/src/task/task_submit/david_task_submitter.cc` | David wrapper |
| `src/runtime/feature/inc/task/david_task_submitter.hpp` | Wrapper API |
| `src/runtime/feature/src/sqe/v200_base/stars_david.cc` | Slimmed dispatcher |

---

## Conclusion

This refactoring achieved its primary goals:
- **Cleaner architecture:** –30% Stream members, –90% stars_david.cc LOC
- **Better abstractions:** TaskSubmitPipeline, DavidTaskSubmitter
- **Reduced coupling:** –58% platform casts, –100% dynamic_cast
- **Documented tech debt:** Clear re-entry criteria for future work
- **Zero regressions:** 93 commits, 100% test compatibility

The remaining work (full David unification, remaining 24 DavidSendTask calls) is documented and can be addressed when blocking questions are resolved or business needs require it.

---

**Signed off by:**
- Hawkeye (code_reviewer) — 2026-02-12
- Pending: Hex (claude_coder), Luke Cai (human lead)
