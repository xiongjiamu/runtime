# Phase 4C: Opportunistic Cleanup Candidates

**Date:** 2026-02-08

---

## Constraints

- NO changes to kernel launch path
- NO changes requiring SQE format knowledge
- Full UT pass required
- Low risk only

---

## Cleanup Candidates Reviewed

### 1. Dead Code in CreateSubmitPipeline

**Location:** `task_submit_pipeline.cc:131-140`

```cpp
TaskSubmitPipeline *CreateSubmitPipeline(bool isStarsPlatform, bool isDavidPlatform)
{
    UNUSED(isDavidPlatform);  // <-- Dead parameter
    ...
}
```

**Status:** 🟡 NOT NOW
- Fixing this would be correct
- But it changes platform selection logic
- Defer until we're ready for unification
- Documented in Q2

---

### 2. Duplicate SQE Builder Files

**Checked:** Are there duplicate implementations of SQE building?

```
stars_david.hpp - ToConstructDavidSqe
stars.hpp - ToConstructSqe
```

**Status:** ✅ NOT DUPLICATES
- Different formats for different hardware
- Both needed

---

### 3. Unused DavidSubmitPipeline Methods

**Location:** `david_submit_pipeline.cc`

The entire `DavidSubmitPipeline` class exists but is never instantiated.

**Status:** 🟡 NOT NOW
- It's ready for when unification proceeds
- Removing it would lose work done in M3
- Keep as-is

---

### 4. Documentation/Comment Cleanup

**Checked:** Are there outdated comments?

In `api_impl_david.hpp`:
```cpp
// M3 Phase 3B: KernelLaunch, KernelLaunchWithHandle, LaunchKernel deleted
// isLaunchVec validation moved to DavidSubmitPipeline::EnsureCapacity
// Calls now fall through to ApiImpl → Context → Pipeline
```

**Status:** ⚠️ MISLEADING
- This comment suggests unification is complete
- But LaunchKernelV2/V3 still exist and bypass pipeline
- Should clarify

**Action:** Update comment to be accurate.

---

### 5. Feature Flag Documentation

**Location:** Various files reference `RT_USE_SUBMIT_PIPELINE`

**Status:** 🟢 ADD DOCUMENTATION
- No central doc explaining what the flag does
- Should document in MASTER_PLAN or dedicated file

**Action:** Already documented in Phase 4A architecture diagram.

---

## Safe Cleanup Actions

### Action 1: Fix Misleading Comment in api_impl_david.hpp

**Current:**
```cpp
// M3 Phase 3B: KernelLaunch, KernelLaunchWithHandle, LaunchKernel deleted
// isLaunchVec validation moved to DavidSubmitPipeline::EnsureCapacity
// Calls now fall through to ApiImpl → Context → Pipeline
```

**Fixed:**
```cpp
// M3 Phase 3B: KernelLaunch, KernelLaunchWithHandle, LaunchKernel deleted
// NOTE: LaunchKernelV2, LaunchKernelV3, LaunchKernelByHandle still exist
// and bypass the pipeline via StreamLaunchKernelV2 → DavidSendTask.
// Full unification blocked until SQE format compatibility confirmed (Q1).
```

---

## Conclusion

After review, there are **no safe code cleanups** that don't touch risky paths.

The only safe action is **documentation fixes** (misleading comments).

**Recommendation:** 
- Fix the misleading comment (1 line change)
- No other cleanup at this time
- Focus on Phase 4D (re-entry plan)

---

*Phase 4C complete — minimal cleanup needed*
