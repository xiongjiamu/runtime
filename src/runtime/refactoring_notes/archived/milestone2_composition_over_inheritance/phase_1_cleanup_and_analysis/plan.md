# Phase 1: Cleanup & Analysis (dynamic_cast Elimination + David Boundary Audit)

**Date:** 2026-02-03  
**Status:** 1A COMPLETE, 1B/1C PENDING  
**Risk:** LOW

---

## 0. Scope Revision

Original plan: eliminate Category A overrides (13 pure TaskResManage redirects) by routing Stream base methods through `taskResMang_`.

**Analysis result: This doesn't work.** Stars/DC and David track position/pending via completely different mechanisms:
- Stars: `Stream::taskPosHead_` / `taskPosTail_` / `pendingNum_` (Atomics on Stream)
- David: `TaskResManageDavid::taskResAHead_` / `taskResATail_` (Atomics on TaskResManage)

These are **different members tracking different things**. Routing base through `taskResMang_` would break Stars. The overrides exist because the data model diverges — they can only be eliminated when we unify the data model (Phase 2 territory).

**Revised scope:** Do what IS possible now:
1. Eliminate 9 remaining `dynamic_cast<TaskResManageDavid*>` (M1 missed task_submit/xpu and task_recycle)
2. Clean up the David data boundary on Stream

---

## 1. Sub-Phase A1: Eliminate Remaining dynamic_casts

### Target: 9 casts across 4 files

**File 1: `task_submit/xpu/task_xpu.cc`** (1 cast)
- Line 59: `dynamic_cast<TaskResManageDavid*>(stream->taskResMang_)` → calls `GetAllocNum()`
- `GetAllocNum()` is David-only (tracks cumulative allocations). Need to add virtual to base.
- Base default: `return 0;` (Stars never calls it)

**File 2: `task_recycle/xpu/task_xpu_recycle.cc`** (3 casts)
- Line 42: cast → used for general access, then calls `IsRecyclePosValid()`, `GetTaskInfo()`
- Line 121: cast → `RecycleTaskInfo(pos, sqeNum)`
- Line 329: cast → used for various David APIs

**File 3: `task_recycle/v200/task_recycle.cc`** (1 cast)
- Line 125: cast → calls `GetAllocNum()`

**File 4: `task_recycle/v200/task_recycle_common_base.cc`** (4 casts)
- Lines 151, 199: cast → `RecycleTaskInfo(pos, sqeNum)`
- Line 215: cast → `RecycleTaskInfo(pos, sqeNum)` + `GetTaskInfo()`
- Line 302: cast → `RecycleTaskInfo(pos, sqeNum)`

### Methods to Add as Virtual on TaskResManage Base

| Method | David Signature | Base Default | Rationale |
|---|---|---|---|
| `RecycleTaskInfo(uint32_t pos, uint32_t sqeNum)` | `bool RecycleTaskInfo(pos, sqeNum)` | `return false;` | Called 5× via cast. Position-based recycle is David-only but interface can live on base. |
| `GetAllocNum()` | `uint64_t GetAllocNum() const` | `return 0;` | Called 2× via cast. Allocation counter. |
| `IsRecyclePosValid(uint16_t pos)` | `bool IsRecyclePosValid(pos) const` | `return false;` | Called 1× via cast. |

`GetTaskInfo(pos)` is already virtual on base. ✅
`AllocTaskInfoAndPos(...)` is David-only (only called from `task_david.cc` which already knows the type) — NOT adding to base.

### Estimated diff: ~30 LOC changed across 5 files (4 .cc + 1 .hpp). Well within commit limit.

---

## 2. Sub-Phase A2: David Data Boundary Audit

Audit Stream's protected/public members to identify David-only state. Document which members should eventually move. This is analysis + documentation only — no code changes.

### Known David-only Members on Stream (protected)
- `publicQueueHead_` / `publicQueueTail_` — only written by DavidStream
- `abortStatus_` — DavidStream accesses directly (bypassing base's locked path)
- `latestConcernedTaskId_` — set by DavidStream::StarsAddTaskToStream
- `modelKernelTaskId_` — set by DavidStream::StarsAddTaskToStream

Need to verify which of these are truly David-only vs shared.

### Deliverable: `findings.md` with member audit table.

---

## 3. Sub-Phase A3: Override Strategy Analysis

Document for each of the 39 DavidStream overrides: what approach Phase 2 should take. Pure analysis, feeds into Phase 2 planning.

### Deliverable: Updated `findings.md` with per-override strategy.

---

## 4. Execution Order

1. **A1** (1 commit): Add 3 virtual methods to TaskResManage, replace 9 dynamic_casts
2. **A2** (0 commits, docs only): David data boundary audit → findings.md
3. **A3** (0 commits, docs only): Override strategy analysis → findings.md

1A is the only code commit. 1B and 1C are analysis that feeds Phase 2.

---

## 5. Phase 1A Results

**Commit:** `46b2a458`  
**Tests:** 6,895 passed, 0 failures, 69 binaries (matches baseline)

### Changes
| File | Change |
|---|---|
| `task_res.hpp` | +3 virtual methods: `RecycleTaskInfo(pos,sqeNum)`, `GetAllocNum()`, `IsRecyclePosValid(pos)` |
| `task_res_da.hpp` | Mark 3 methods as `override` |
| `task_submit/xpu/task_xpu.cc` | 1 `dynamic_cast` → `taskResMang_->GetAllocNum()` |
| `task_recycle/xpu/task_xpu_recycle.cc` | 3 `dynamic_cast` → polymorphic calls, removed `#include "task_res_da.hpp"` |
| `task_recycle/v200/task_recycle.cc` | 1 `dynamic_cast` → `taskResMang->GetAllocNum()`, removed `#include "task_res_da.hpp"` |
| `task_recycle/v200/task_recycle_common_base.cc` | 4 `dynamic_cast` → polymorphic calls, removed `#include "task_res_da.hpp"` |

### Cumulative dynamic_cast Status
| Milestone | dynamic_cast<TaskResManageDavid*> Count |
|---|---|
| Baseline | 44 |
| After M1 Phase 4 | 9 |
| After M2 Phase 1A | **0** |

### Build Note
Removing `#include "task_res_da.hpp"` without adding `#include "task_res.hpp"` causes "incomplete type" errors — the `task_res_da.hpp` header transitively provided `TaskResManage` definition. Fixed by replacing with `#include "task_res.hpp"` where needed.
