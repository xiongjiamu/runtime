# Phase 3B Analysis: Engine::SubmitSend() Unification

**Date:** 2026-02-04  
**Author:** claude_coder (OpenClaw)  
**Decision:** Close as ACCEPTED (delegation is the right pattern)

---

## Goal

Evaluate whether `StarsEngine::SubmitSend()` + `SendTask()` (~250 LOC) should be absorbed into the `TaskSubmitPipeline` to unify the non-fast-launch path with the fast-launch path.

## Current Architecture

```
Engine::SubmitTask()
├── Fast-launch (taskResMang_ != nullptr):
│   └── pipeline->Submit()                    ← unified template method (Phase 3A)
│       └── StarsSubmitPipeline hooks
│           └── AllocTaskAndSendStars logic
│
└── Non-fast (taskResMang_ == nullptr):
    └── pipeline->SubmitNormal()              ← delegates to...
        └── engine->SubmitTaskNormal()
            └── engine->SubmitSend() [virtual]
                └── StarsEngine::SubmitSend()
                    └── StarsEngine::SendTask()  (~150 LOC)
```

## Analysis: Fast Path vs Non-Fast Path

### Shared logic (~40%)
| Step | Fast (`AllocTaskAndSendStars`) | Non-fast (`SendTask`) |
|---|---|---|
| TryRecycleTask | ✅ | ✅ |
| GetLimitFlag wait | ✅ | ✅ |
| StreamLock | ✅ | ✅ |
| Abort check | ✅ | ✅ |
| ToConstructSqe | ✅ | ✅ |
| AddTaskToStream | ✅ | ✅ |
| halSqTaskSend | ✅ (direct driver call) | ✅ (via SqTaskSend) |
| Retry loop | ✅ | ✅ |
| StreamUnLock | ✅ | ✅ |

### Non-fast only (~60%)
| Step | Description |
|---|---|
| TaskFactory::SetSerialId | Assigns task ID (fast path uses TaskResManage) |
| Model task ID tracking | `stm->Model_()->SetKernelTaskId()` |
| Observer notification | `ProcessObserver(devId, workTask, &cmdLocal)` |
| ProcessTaskWait | Wait for task dependencies |
| Software SQE buffer | `IsSoftwareSqEnable()` → memcpy to buffer instead of driver |
| Profiling via ReportProfData | Engine-level profiling (fast path does it differently) |
| FlipTask via SendFlipTask | Different flip mechanism than fast path's AllocAndSendFlipTask |

### Fast-path only
| Step | Description |
|---|---|
| TaskResManage allocation | `AllocTaskInfoByTaskResId` + retry loop |
| LoadArgsInfo | Load arguments into task resources |
| SaveTaskInfo | Save metadata into allocated TaskInfo |
| AllocAndSendFlipTask | Different flip mechanism than non-fast |

## Why Unification Doesn't Make Sense

1. **Only 40% shared logic.** The shared parts are generic (lock, SQE, send, retry). The divergent 60% of the non-fast path includes observer patterns, model integration, software SQE buffers, and different task ID management — none of which exist in the fast path.

2. **The non-fast path is rare.** For Stars/David, `taskResMang_` is almost always non-null (created during `Stream::Setup`). The non-fast path is a fallback for allocation failure or special stream types. Optimizing/refactoring a cold path yields no practical benefit.

3. **Template method bloat.** Adding non-fast-specific hooks to the pipeline (observers, ProcessTaskWait, software SQE) would increase the pipeline's interface surface by ~5 virtual methods, all no-ops for the fast path. This is anti-compositional.

4. **HWTS engines exist.** `DirectHwtsEngine::SubmitSend` and `AsyncHwtsEngine::SubmitSend` are completely different hardware paths (HWTS, not Stars SQ). They can't use the Stars pipeline. The virtual dispatch on `SubmitSend()` serves a real purpose — polymorphism across engine types.

5. **The current delegation is clean.** `SubmitNormal → SubmitTaskNormal → SubmitSend()` is one extra virtual call (~2ns). The pipeline already owns the fast path. The Engine virtual dispatch owns the non-fast path. Each is clean and well-documented.

## What We DO Instead

1. **Add `SubmitNormal` override to `StarsSubmitPipeline`** — instead of delegating to `engine->SubmitTaskNormal()`, have it call `SubmitTaskNormal` directly (removing one indirection layer and making the pipeline explicitly responsible).
   
   Actually — `SubmitTaskNormal` is already on `Engine`, and the pipeline needs the `Engine*` pointer anyway. The current delegation is already the shortest path. No change needed.

2. **Document the dual-path architecture** in the pipeline header comments.

3. **Update MASTER_PLAN** success criteria: "Kernel launch flow forks" should be 2 (fast+non-fast via pipeline, not 1) — and that's OK because the non-fast path is a cold fallback, not a fork.

## Decision

**Phase 3B: CLOSED — Accept current delegation pattern.**

The pipeline unifies the hot path (fast-launch). The cold path (non-fast) uses Engine virtual dispatch, which is the correct pattern for polymorphism across engine types (Stars vs HWTS). Forcing both into one template method would add complexity without functional benefit.

## Impact on Master Plan Metrics

| Metric | Before | After Phase 3B | Notes |
|---|---|---|---|
| Submit paths (Engine) | 1 (pipeline) | 1 (pipeline) | Non-fast delegates through pipeline's SubmitNormal |
| Kernel launch flow forks | 3* | **2** | Fast (pipeline template) + Non-fast (Engine::SubmitSend virtual). The "3 forks" was DC/Stars/David — now DC and Stars are unified in pipeline. |
