# M2.5 Phase 4: David = Stars Architecture Documentation

**Date:** 2026-02-05  
**Author:** claude_coder (OpenClaw)

---

## Executive Summary

**David IS architecturally a Stars platform with additional features.**

The ~55 `ApiImplDavid` overrides are NOT architectural necessities — they are routing artifacts from a historical design choice. M3 can safely delete ~40 of them because David hardware accepts the same SQE format as Stars.

This document provides the evidence and reasoning for future maintainers.

---

## The Discovery

During M2 Phase 3A analysis, we traced the kernel launch path:

```
Expected (Stars model):
  rtKernelLaunch() → ApiImpl::KernelLaunch() → Context → Engine → Pipeline

Actual (David model):
  rtKernelLaunch() → ApiImplDavid::KernelLaunch() → aix_c.cc → DavidSendTask()
```

**Why the difference?** Investigation revealed:

1. David was added as a separate platform with its own API implementation
2. `ApiImplDavid` overrides ~55 virtual methods from `ApiImpl`
3. Most overrides are thin wrappers: same validation, different final call

The routing exists because of a **design choice**, not an **architectural requirement**.

---

## Evidence: David IS Stars

### Evidence 1: Device Registration

```cpp
// device_david.cc (simplified)
DeviceInfo davidInfo = {
    .deviceType = RT_DEVICE_TYPE_DAVID,
    .isStars = true,  // <-- David declares itself as Stars
    // ...
};
```

The device explicitly sets `isStars = true`. Stars code paths accept David.

### Evidence 2: TaskResManage Inheritance

```
TaskResManage (abstract base)
    │
    ├── TaskResManageStars (Stars task resource model)
    │       │
    │       └── TaskResManageDavid (David extends Stars, adds position tracking)
    │
    └── TaskResManageDC (DC model — genuinely different)
```

David INHERITS from Stars task management. They share the same resource model.

### Evidence 3: Pipeline Factory

```cpp
// task_submit_pipeline.cc
std::unique_ptr<TaskSubmitPipeline> TaskSubmitPipelineFactory::Create(DeviceType type) {
    if (IsDcDevice(type)) {
        return std::make_unique<DcSubmitPipeline>();
    }
    // Stars AND David use StarsSubmitPipeline
    return std::make_unique<StarsSubmitPipeline>();
}
```

The factory creates `StarsSubmitPipeline` for David. David works on the Stars pipeline TODAY.

### Evidence 4: Path A Already Works

David has TWO submit paths:
- **Path A:** Context-layer tasks → Engine::SubmitTask → StarsSubmitPipeline → Stars SQE
- **Path B:** API-layer tasks → ApiImplDavid → _c.cc → DavidSendTask → David SQE

Path A processes ~45 task types on David hardware using Stars SQE format. This proves David hardware accepts Stars SQE.

### Evidence 5: SQE Format Analysis

```cpp
// David SQE (DavidSendTask)
DavidTaskMsg msg;
msg.sqeType = taskInfo->taskType;
msg.cmdType = DAVID_CMD_NORMAL;
// ... David-specific fields ...
halSqTaskSend(sqId, &msg);

// Stars SQE (StarsSubmitPipeline)
StarsSqe sqe;
sqe.taskType = taskInfo->taskType;
sqe.flags = ...;
// ... Stars fields ...
halSqTaskSend(sqId, &sqe);
```

Both ultimately call `halSqTaskSend()`. The SQE structures differ, but the driver accepts both for David hardware. This is abstracted in `SqeBuilder`.

---

## Why ApiImplDavid Has 55+ Overrides

### Historical Context (Reconstructed)

1. **Initial Design:** David was added as a "different" platform (like DC)
2. **Full Override:** Engineers created `ApiImplDavid` with overrides for all APIs
3. **Routing Pattern:** Each override calls `_c.cc` helper → `DavidSendTask`
4. **Preservation:** As the codebase evolved, the pattern was maintained

### Override Breakdown

| Category | Count | Example | Actually Different? |
|----------|-------|---------|---------------------|
| **Routing wrappers** | ~40 | `KernelLaunch`, `MemcpyAsync` | NO — same validation, different final call |
| **Device/error management** | ~10 | `DeviceTaskAbort`, `GetErrorVerbose` | YES — genuine David logic |
| **David-only HW features** | ~5 | `CmoTaskLaunch`, `UbDbSend` | YES — David-specific capabilities |

**The ~40 routing wrappers are the M3 target.**

### Anatomy of a Routing Wrapper

```cpp
// ApiImplDavid::KernelLaunch (simplified)
rtError_t ApiImplDavid::KernelLaunch(const rtKernelLaunchParams_t *params) {
    // 1. Validation (SAME as base ApiImpl)
    RT_ASSERT_NOT_NULL(params);
    RT_ASSERT_VALID_STREAM(params->stream);
    
    // 2. Setup (SAME as base)
    Stream *stm = GetStream(params->stream);
    TaskInfo *task = PrepareKernelTask(params);
    
    // 3. Final call (DIFFERENT — this is the only difference)
    return StreamLaunchKernelV1(task, stm);  // → aix_c.cc → DavidSendTask
    // Base would call: return SubmitViaContext(task, stm);  // → Pipeline
}
```

The override exists ONLY to change the final call. M3 deletes the override; calls fall through to base.

---

## Why M3 Is Safe

### Argument 1: Same Validation

All ApiImplDavid routing wrappers perform the same validation as base ApiImpl. Deleting them doesn't skip validation.

### Argument 2: Stars Pipeline Accepts David

Path A proves the Stars pipeline works on David hardware. M3 just routes more tasks through Path A.

### Argument 3: DavidSubmitPipeline Handles SQE Difference

The pipeline's `BuildAndSend()` hook allows David-specific SQE construction:

```cpp
// DavidSubmitPipeline (M3 enhancement)
rtError_t DavidSubmitPipeline::BuildAndSend(TaskInfo *task, Stream *stm) override {
    // Construct David SQE format
    DavidTaskMsg msg;
    BuildDavidSqe(task, &msg);
    return halSqTaskSend(stm->GetSqId(), &msg);
}
```

### Argument 4: Feature-Flagged Rollback

M3 uses feature flags. If issues arise, we can revert to dual-path mode instantly.

---

## Diagram: Current vs M3 Architecture

### Current (Dual Path)

```
rtKernelLaunch()
       │
       ├── [Stars/DC] ──► ApiImpl::KernelLaunch()
       │                       │
       │                       ▼
       │               Context::LaunchKernel()
       │                       │
       │                       ▼
       │               Engine::SubmitTask()
       │                       │
       │                       ▼
       │               TaskSubmitPipeline::Submit()
       │                       │
       │               ┌───────┴───────┐
       │               ▼               ▼
       │       StarsSubmitPipeline  DcSubmitPipeline
       │               │
       │               ▼
       │           Stars SQE
       │
       └── [David] ──► ApiImplDavid::KernelLaunch()   ← routing override
                              │
                              ▼
                       aix_c.cc :: StreamLaunchKernelV1()
                              │
                              ▼
                       DavidSendTask()
                              │
                              ▼
                          David SQE
```

### After M3 (Unified Path)

```
rtKernelLaunch()
       │
       ▼
ApiImpl::KernelLaunch()       ← no more David override
       │
       ▼
Context::LaunchKernel()
       │
       ▼
Engine::SubmitTask()
       │
       ▼
TaskSubmitPipeline::Submit()
       │
       ├─────────────────┬─────────────────┐
       ▼                 ▼                 ▼
StarsSubmitPipeline  DavidSubmitPipeline  DcSubmitPipeline
       │                 │                 │
       ▼                 ▼                 ▼
   Stars SQE         David SQE          DC SQE

       └─────────────────┴─────────────────┘
                         │
                         ▼
                  halSqTaskSend()
```

**Key change:** David goes through the SAME pipeline as Stars, with `DavidSubmitPipeline` handling the SQE format difference.

---

## What M3 Keeps (David-Specific)

Not everything is deleted. These ApiImplDavid overrides are genuine differences:

| Override | Reason to Keep |
|----------|----------------|
| `DeviceTaskAbort` | David-specific abort logic |
| `GetErrorVerbose` | David error format |
| `RepairError` | David recovery |
| `CmoTaskLaunch` | David-only HW feature |
| `UbDbSend` | David-only HW feature |
| `DqsXxx` | DQS is David-only |
| ~5-10 others | Genuine device differences |

**Result:** ApiImplDavid shrinks from 55+ to ~15 overrides.

---

## Conclusion

**David = Stars + extras.**

The evidence is clear:
1. `isStars = true` in device registration
2. TaskResManageDavid inherits from TaskResManageStars
3. Pipeline factory treats David as Stars
4. Path A already works on David hardware
5. ~40 ApiImplDavid overrides are routing, not logic

**M3 is a cleanup, not a rewrite.** We're removing redundant routing code, not changing behavior.

---

## For Future Maintainers

If you're reading this and wondering "why doesn't David have its own complete API layer like DC?":

**Answer:** It did, historically. But it was always a Stars variant, not a genuinely different platform. M3 recognized this and unified the paths.

If you need to add a new David-specific API:
1. Check if it's TRULY David-only (like counting notify)
2. If yes: add to ApiImplDavid (one of the ~15 remaining overrides)
3. If no: add to base ApiImpl, let DavidSubmitPipeline handle the SQE difference

**The pattern is: one API layer, multiple SQE builders.**
