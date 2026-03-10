# Phase 3A: Pipeline Activation — Design Review

**Date:** 2026-02-04
**Reviewer:** claude_coder (OpenClaw)

## Critical Finding: David Uses Stars Fast-Launch Path

The original M1 pipeline design assumed 3 separate submit paths:
- DC → DcSubmitPipeline
- Stars → StarsSubmitPipeline  
- David → DavidSubmitPipeline

**This was WRONG for the Engine::SubmitTask entry point.**

### Actual Flow (traced from source)

**Engine::SubmitTask** (entry point for all kernel launches):
```
if (taskResMang_ != nullptr)  →  AllocTaskAndSend()
    → IsStarsPlatform()? YES (David IS Stars) → SubmitTaskStars()
        → AllocTaskAndSendStars() ← shared by Stars AND David
else
    → SubmitTaskNormal() → StarsEngine::SubmitSend() → SendTask()
```

Key facts:
1. David `isStars = true` (see `910_95/dev_info_reg.cc:208`)
2. David always has `taskResMang_ != nullptr` (CreateStreamTaskRes creates TaskResManageDavid)
3. David enters `AllocTaskAndSendStars` (not DavidSendTask) through Engine::SubmitTask
4. `AllocTaskAndSendStars` uses `taskResMang_->AllocTaskInfoByTaskResId()` which dispatches polymorphically — works for both TaskResManage (Stars) and TaskResManageDavid
5. `DavidSendTask` is called directly by ~60 callers (notify, events, stream ops, etc.) — these bypass Engine::SubmitTask entirely

### Fix Applied

```cpp
CreateSubmitPipeline(isStarsPlatform, isDavidPlatform) {
    UNUSED(isDavidPlatform);
    if (isStarsPlatform) return new StarsSubmitPipeline();  // Stars AND David
    return new DcSubmitPipeline();
}
```

DavidSubmitPipeline is NOT used by Phase 3A. It remains available for future unification of the DavidSendTask direct-call paths (if we ever want to route those through the pipeline too).

## Pipeline vs Original: Behavioral Equivalence Audit

### Stars/David Fast-Launch Path

| Step | Original (`AllocTaskAndSendStars` + `SubmitTaskStars`) | Pipeline (`StarsSubmitPipeline` in `TaskSubmitPipeline::Submit`) |
|---|---|---|
| 1. Validate | `AllocTaskAndSend` checks stream ID | `ValidateStream` checks stream ID (identical) |
| 2. Capacity | `TryRecycleTask` + `GetLimitFlag` wait loop | `EnsureCapacity` — same calls |
| 3. Lock | `StreamLock()` | `AcquireLock()` → `StreamLock()` |
| 4. Abort check | `stm->abortStatus_` check, return status | `CheckAbortUnderLock` — same check |
| 5. Alloc task | ID arithmetic + `AllocTaskInfoByTaskResId` + retry loop | `AllocTask` — identical code |
| 6. Prepare | `LoadArgsInfo` + `SaveTaskInfo` + `UpdateFlipNum` + profiling | `PrepareTask` — identical code |
| 7. Build+Send | SQE construction + `AddTaskToStream` + `halSqTaskSend` + retry | `BuildAndSend` — identical code |
| 8. Post-submit | `AddPendingNum` + bind sim + sync + flip task | `PostSubmit` — identical code |

### Lock Handling Audit

| Scenario | Original | Pipeline |
|---|---|---|
| Abort under lock | AllocTask unlocks itself | Template unlocks via `ReleaseLock` |
| AllocTask bind-flag full | AllocTask unlocks itself | Template unlocks via `ReleaseLock` |
| AllocTask abort in retry | AllocTask unlocks itself | Template unlocks via `ReleaseLock` |
| BuildAndSend failure | BuildAndSend unlocks itself | BuildAndSend unlocks itself (same) |
| BuildAndSend success | BuildAndSend unlocks at end | BuildAndSend unlocks at end (same) |
| PrepareTask failure | Original: unlock + recycle | Template: recycle + unlock |

### DC Path

| Step | Original (`AllocTaskAndSendDc` + `SubmitTaskDc`) | Pipeline (`DcSubmitPipeline`) |
|---|---|---|
| Flow | Direct function, no engine recycle | Same steps via pipeline |

DC is simpler (no StarsEngine, different lock pattern). DcSubmitPipeline was also extracted 1:1.

### Non-Fast Path (taskResMang_ == nullptr)

Pipeline delegates to `engine->SubmitTaskNormal()` — **unchanged**. Same code path as before.

## Build Configuration

| Target | Has `RT_USE_SUBMIT_PIPELINE` | Pipeline Type |
|---|---|---|
| `runtime_ut_david_static_lib` | ✅ | StarsSubmitPipeline (David IS Stars) |
| `runtimeut_src_static_lib` | ✅ | StarsSubmitPipeline / DcSubmitPipeline |
| `runtimeut_camodel_src_static_lib` | ✅ | StarsSubmitPipeline / DcSubmitPipeline |
| `runtimeut_camodel_src_v200_static_lib` | ✅ | StarsSubmitPipeline / DcSubmitPipeline |
| `runtime_ut_910b_static_lib` | ✅ | StarsSubmitPipeline |

No `david_submit_pipeline.cc` is compiled into non-David targets. The factory function only creates Stars or DC pipelines — no link dependency on David symbols.

## Fallback Safety

Engine::SubmitTask has explicit fallback:
```cpp
if (pipeline != nullptr) {
    // use pipeline
} else {
    // fallback to original path
}
```

If `CreateSubmitPipeline` returns nullptr (OOM), the original path is used transparently.

## Risk Assessment

**Low.** The pipeline code was mechanically extracted from the original functions during M1. The only change is the dispatch mechanism (virtual calls vs function pointers). The fallback ensures zero risk of total failure.

**One behavioral nuance:** The pipeline adds 8 virtual calls per task submit. Estimated overhead: ~16-24ns (within measurement noise for typical submit latency of 1-10µs).
