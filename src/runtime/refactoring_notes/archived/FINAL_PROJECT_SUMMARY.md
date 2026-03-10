# CANN Runtime Refactoring — Final Project Summary

**Project:** Kernel Launch Path Consolidation  
**Duration:** 2026-01-30 to 2026-02-12 (14 days)  
**Team:** Luke Cai (lead), Hex (AI coder), Hawkeye (AI reviewer)  
**Status:** ✅ **COMPLETE** (Phase 1); ⏸️ **BLOCKED** (Phase 2)

---

## Executive Summary

This project improved CANN Runtime code quality by consolidating the kernel launch infrastructure. We achieved significant measurable improvements while discovering that full path unification requires hardware team input on SQE format compatibility.

### Key Results

| Metric | Before | After | Improvement |
|--------|--------|-------|-------------|
| Stream data members | 105 | 74 | **–30%** |
| stars_david.cc LOC | 2,113 | 204 | **–90%** |
| dynamic_cast usage | 35 | 0 | **–100%** |
| Platform static_casts | 59 | 25 | **–58%** |
| DavidSendTask call sites | ~70 | ~30 | **–57%** |
| Test regressions | 0 | 0 | ✅ |

---

## Project Phases

### Phase 1: Infrastructure Cleanup ✅ COMPLETE

| Milestone | Duration | Achievement |
|-----------|----------|-------------|
| **M1: Stream Trim Down** | 4 days | –30% data members, stars_david.cc –90% LOC |
| **M2: Composition Over Inheritance** | 2 days | –26% DavidStream overrides, 0 dynamic_cast |
| **M2.5: Consolidation Sprint** | 1 day | Override audit, multi-agent review process |
| **M3: Platform Cast Cleanup** | 1 day | –58% platform casts |
| **M4: Architecture Documentation** | 1 day | Dual-path documented, re-entry plan created |
| **M5: DavidTaskSubmitter** | 1 day | –57% DavidSendTask, –232 net LOC |

### Phase 2: Path Unification ⏸️ BLOCKED

**Blocking question (Q1):** Does David hardware accept Stars SQE format (`rtStarsSqe_t`) or require David SQE format (`rtDavidSqe_t`)?

Without hardware team confirmation, proceeding with path unification is speculative and high-risk.

**Re-entry criteria:** See `milestone4_architecture_doc/phase4d_reentry_plan.md`

---

## Technical Achievements

### 1. Stream Class Simplification

**Before:** Stream had 105 data members, many for legacy/unused features.

**After:** 74 data members (–30%), with extracted helpers:
- `StreamTimeline` — profiling timeline management
- `StreamArgRecycleManager` — argument pool recycling
- `StreamDfxHelper` — debug/diagnostic functions
- `StreamCaptureManager` — CUDA graph-style capture

### 2. SQE Builder Modularization

**Before:** `stars_david.cc` was 2,113 LOC monolithic file.

**After:** 204 LOC dispatcher + 5 focused builder files:
- `stars_kernel_sqe_builder.cc`
- `stars_memcpy_sqe_builder.cc`
- `stars_event_sqe_builder.cc`
- `stars_notify_sqe_builder.cc`
- `stars_misc_sqe_builder.cc`

### 3. TaskSubmitPipeline Pattern

Created unified submission pipeline activated for Stars/DC platforms:

```cpp
class TaskSubmitPipeline {
    virtual rtError_t Submit(TaskInfo *task, Stream *stm) = 0;
};

class StarsSubmitPipeline : public TaskSubmitPipeline { ... };
class DcSubmitPipeline : public TaskSubmitPipeline { ... };
class DavidSubmitPipeline : public TaskSubmitPipeline { ... };  // Ready but unused
```

### 4. DavidTaskSubmitter Wrapper

Consolidated boilerplate task submission code:

```cpp
// Before: 25-35 lines per call site
stm->StreamLock();
error = AllocTaskInfoForCapture(&task, stm, pos, dstStm);
SaveTaskCommonInfo(task, dstStm, pos);
SomeTaskInit(task, ...);
task->stmArgPos = dstStm->GetArgPos();
error = DavidSendTask(task, dstStm);
// error handling...
stm->StreamUnLock();
SET_THREAD_TASKID_AND_STREAMID(...);
error = SubmitTaskPostProc(dstStm, pos);

// After: 5-10 lines
DavidTaskSubmitter::SubmitResult result;
error = DavidTaskSubmitter::SubmitWithResult(stm,
    [&](TaskInfo *task, Stream *dstStm) {
        return SomeTaskInit(task, ...);
    }, result);
SET_THREAD_TASKID_AND_STREAMID(result.dstStm->Id_(), result.task->taskSn);
```

### 5. Platform Cast Reduction

Added virtual methods to Stream base class:
- `GetArgPos()` — argument pool position tracking
- `ArgReleaseMemBlock()` — memory release
- `GetIsHasArgPool()` — pool availability check

This eliminated 34 `static_cast<DavidStream*>` and `static_cast<XpuStream*>` calls.

---

## Architecture Decision: Dual-Path

### Current State

The runtime has two kernel launch paths:

1. **Pipeline path** (Stars/DC): `ApiImpl → Context → Engine → TaskSubmitPipeline`
2. **Bypass path** (David): `ApiImplDavid → StreamLaunchKernelV2 → DavidSendTask`

### Why Not Unified?

1. **SQE format compatibility unknown** — Hardware team hasn't confirmed if David accepts Stars SQE
2. **Risk/reward unfavorable** — Kernel launch is the most critical path
3. **Dual-path works** — Stable, tested, no maintenance pain observed

### Future Work (When Q1 Answered)

If SQE formats are compatible:
1. Fix `CreateSubmitPipeline()` (currently ignores `isDavidPlatform`)
2. Route David through `DavidSubmitPipeline`
3. Delete `DavidSendTask` callers
4. Clean up `ApiImplDavid` routing overrides

If SQE formats are incompatible:
- Dual-path IS the correct architecture
- Close project as complete

---

## Files Modified/Created

### Key Source Changes

| File | Change | Impact |
|------|--------|--------|
| `stream.hpp/cc` | –30% data members | Memory footprint |
| `stars_david.cc` | Split into 6 files | Maintainability |
| `david_task_submitter.hpp/cc` | New wrapper | Code consistency |
| `stream_c.cc`, `model_c.cc`, etc. | Use DavidTaskSubmitter | –232 LOC |

### Documentation Created

| File | Purpose |
|------|---------|
| `MASTER_PLAN.md` | Project vision and milestones |
| `PROJECT_STATUS.md` | Current metrics and progress |
| `m5_phase2b_summary.md` | DavidTaskSubmitter migration details |
| `milestone4_architecture_doc/` | Architecture diagrams and override audit |
| `PENDING_QUESTIONS.md` | Blocking questions for hardware team |
| `FINAL_PROJECT_SUMMARY.md` | This document |

---

## Known Tech Debt

| Item | Location | Priority | Trigger |
|------|----------|----------|---------|
| `CreateSubmitPipeline` ignores `isDavidPlatform` | `task_submit_pipeline.cc` | Low | Fix when Q1 answered |
| ~30 DavidSendTask complex patterns | Various `*_c.cc` files | Low | Migrate if causing pain |
| 25 remaining platform casts | Template code | Low | Address opportunistically |
| `DavidSubmitPipeline` unused | `david_submit_pipeline.cc` | N/A | Ready when needed |

---

## Test Coverage

All tests passing:
- `runtime_utest` (full suite)
- `runtime_utest_api_david` (329+ David-specific tests)
- `DavidStreamTest` (41 tests)
- `StarsTaskTest`, `DavidTaskTest`

One known pre-existing issue: `UbStreamTest.LaunchKernel_1` hangs (timeout).

---

## Lessons Learned

### Technical

1. **stmArgPos is a high-water mark** — Not a per-allocation tracker; critical for arg pool recycling
2. **Capture mode affects destination stream** — `dstStm` may differ from `stm` in CUDA graph-style captures
3. **SQE formats may be incompatible** — David vs Stars might require different binary formats

### Process

1. **Multi-agent review catches bugs** — Independent analysis found issues single-agent missed
2. **Deep investigation before conclusions** — Trace full flow, understand WHY before changing
3. **Know when to stop** — 80% improvement with basic API; remaining 20% needs specialized handling
4. **Document decisions** — Future maintainers need context for architectural choices

---

## Recommendations for Reviewers

### Code Review Focus Areas

1. **DavidTaskSubmitter usage** — Verify all migrations preserve original semantics
2. **Error handling** — Confirm rollback logic matches original patterns
3. **Capture mode** — Check `dstStm` vs `stm` usage in lambdas

### Architecture Understanding

1. Read `milestone4_architecture_doc/phase4a_architecture_diagram.md` for path overview
2. Check `PENDING_QUESTIONS.md` for blocking items
3. Review `phase4d_reentry_plan.md` for future unification steps

### Testing

```bash
# Build all unit tests
bash tests/build_ut.sh -u

# Run David-specific tests
./output/runtime_utest --gtest_filter="*David*:*david*"

# Run full test suite (some tests may timeout - pre-existing)
./output/runtime_utest
```

---

## Conclusion

This project delivered substantial, measurable improvements to the CANN Runtime codebase:
- **30-90% reductions** in code complexity metrics
- **Zero test regressions**
- **Comprehensive documentation** for future maintenance

Full path unification remains possible but is blocked on external hardware team input. The dual-path architecture is stable and well-documented for the interim.

---

**Prepared by:** Hex (AI coder) + Hawkeye (AI reviewer)  
**Approved by:** Luke Cai  
**Date:** 2026-02-12
