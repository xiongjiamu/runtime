# Phase 4D: David Unification Re-entry Plan

**Date:** 2026-02-08  
**Status:** Ready when blockers clear

---

## Prerequisites (Must Have Before Resuming)

### Blocker 1: SQE Format Compatibility (Q1)

**Question:** Does David hardware accept Stars SQE format (`rtStarsSqe_t`)?

**Who can answer:**
- NPU driver team
- Hardware architecture team
- Someone with David hardware spec access

**How to investigate:**
1. Check hardware documentation for SQE format requirements
2. Look for any existing tests that send Stars SQE to David
3. Ask in hardware team Slack/email

**If YES (compatible):**
- StarsSubmitPipeline can be used for David
- Phase 2 (delete overrides) is simpler
- CreateSubmitPipeline fix may not be needed

**If NO (incompatible):**
- Must fix CreateSubmitPipeline to return DavidSubmitPipeline for David
- Phase 2 proceeds after that fix

---

### Blocker 2: Fix CreateSubmitPipeline

**Current code:**
```cpp
TaskSubmitPipeline *CreateSubmitPipeline(bool isStarsPlatform, bool isDavidPlatform)
{
    UNUSED(isDavidPlatform);  // BUG: ignored!
    if (isStarsPlatform) {
        return new (std::nothrow) StarsSubmitPipeline();
    }
    return new (std::nothrow) DcSubmitPipeline();
}
```

**Required fix (if Q1 is NO):**
```cpp
TaskSubmitPipeline *CreateSubmitPipeline(bool isStarsPlatform, bool isDavidPlatform)
{
    if (isDavidPlatform) {
        return new (std::nothrow) DavidSubmitPipeline();
    }
    if (isStarsPlatform) {
        return new (std::nothrow) StarsSubmitPipeline();
    }
    return new (std::nothrow) DcSubmitPipeline();
}
```

**Risk:** Medium — changes platform selection
**Test:** Run David kernel launch tests after change

---

## Re-entry Steps (When Blockers Clear)

### Step 1: Enable RT_USE_SUBMIT_PIPELINE in Production

**File:** `src/runtime/feature/CMakeLists.txt` or equivalent

**Change:**
```cmake
add_definitions(-DRT_USE_SUBMIT_PIPELINE)
```

**Test:** Full UT suite
**Risk:** Low (only affects Engine::SubmitTask path)

---

### Step 2: Fix CreateSubmitPipeline (if needed)

Only if Q1 answer is "David requires David SQE format"

**File:** `task_submit_pipeline.cc`
**Test:** David kernel launch tests specifically
**Risk:** Medium

---

### Step 3: Add Logging to Verify Pipeline Path

Temporarily add logging to confirm DavidSubmitPipeline is called:

```cpp
rtError_t DavidSubmitPipeline::BuildAndSend(...) {
    RT_LOG(RT_LOG_INFO, "DavidSubmitPipeline::BuildAndSend called for stream_id=%d", stm->Id_());
    // ... rest of method
}
```

**Purpose:** Verify the fix worked before deleting overrides

---

### Step 4: Delete Kernel Launch Overrides

**Methods to delete from ApiImplDavid:**
1. `LaunchKernelV3`
2. `LaunchKernelByHandle`
3. `LaunchKernelByArgsWithType`
4. (Keep `CpuKernelLaunchExAll` — CPU kernel path is different)

**Test:** 
- All kernel launch tests pass
- Logging confirms DavidSubmitPipeline path used
- Performance regression check

---

### Step 5: Remove Temporary Logging

Remove the logging added in Step 3.

---

### Step 6: Clean Up Dead Code

After overrides deleted and stable:
- `StreamLaunchKernelV2` in `aix_c.cc` — check if still needed
- Reduce `DavidSendTask` call sites

---

## Validation Checklist

Before declaring unification complete:

- [ ] Q1 answered (SQE format compatibility)
- [ ] CreateSubmitPipeline fixed (if needed)
- [ ] RT_USE_SUBMIT_PIPELINE enabled
- [ ] All kernel launch tests pass
- [ ] DavidSubmitPipeline::BuildAndSend confirmed called
- [ ] ApiImplDavid kernel overrides deleted
- [ ] No performance regression
- [ ] Documentation updated

---

## Test Coverage Required

**Existing tests to run:**
```bash
./output/runtime_utest --gtest_filter="*Kernel*:*Launch*:*David*"
./output/runtime_utest --gtest_filter="*Pipeline*:*Submit*"
```

**Manual verification:**
- Build a simple David kernel and verify execution
- Compare timing before/after

---

## Rollback Plan

If unification causes issues:

1. **Immediate:** Disable RT_USE_SUBMIT_PIPELINE
2. **If overrides deleted:** Git revert the deletion commit
3. **If CreateSubmitPipeline changed:** Git revert that commit

All changes should be in separate commits for easy rollback.

---

## Timeline Estimate

| Step | Effort | Dependencies |
|------|--------|--------------|
| Answer Q1 | ? | Hardware team response |
| Step 1 (enable flag) | 1 hour | None |
| Step 2 (fix factory) | 2 hours | Q1 answered |
| Step 3-4 (delete overrides) | 4 hours | Step 2 verified |
| Step 5-6 (cleanup) | 2 hours | Step 4 stable |

**Total:** ~1-2 days of work, blocked on Q1

---

*Phase 4D complete — ready to resume when Q1 answered*
