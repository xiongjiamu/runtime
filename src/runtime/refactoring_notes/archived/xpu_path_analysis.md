# XPU Path Unification Analysis

**Date:** 2026-02-08  
**Status:** 🔵 ANALYSIS IN PROGRESS

---

## 1. Current Architecture

### XPU Kernel Launch Path
```
ApiImplV200::LaunchKernelV2()
    │
    ├─ IS_SUPPORT_CHIP_FEATURE(RT_FEATURE_XPU)?
    │   │
    │   YES → XpuLaunchKernelV2()        ← XPU bypass path
    │             │
    │             ▼
    │         XpuStreamLaunchCpuKernelExWithArgs()
    │             │
    │             ▼
    │         XpuSendTask()              ← Direct send, bypasses Engine::SubmitTask
    │             │
    │             ▼
    │         TprtSqPushTask()           ← TPRT driver call
    │
    NO → LaunchKernelByArgsWithType()    ← Normal pipeline path
             │
             ▼
         Engine::SubmitTask()
             │
             ▼
         TaskSubmitPipeline::Submit()
```

### Key Differences from David

| Aspect | David | XPU |
|--------|-------|-----|
| Dispatch points | 88 ApiImplDavid overrides | 1 check in ApiImplV200 |
| Kernel types | All (AICore, AICPU, etc.) | **AICPU only** |
| Send function LOC | ~500+ | 142 |
| SQE type | `rtDavidSqe_t` | `TprtSqe_t` |
| Driver call | `halSqTaskSend()` | `TprtSqPushTask()` |
| Call sites | 70+ | **1** |

### Files Involved
```
xpu_aicpu_c.cc          — XpuLaunchKernelV2 (entry), XpuStreamLaunchCpuKernelExWithArgs
task_xpu.cc             — XpuSendTask, XpuAllocTaskInfo, XpuSaveTaskCommonInfo (142 LOC)
task_manager_xpu.cc     — ToConstructXpuSqe (SQE builder)
stream_xpu.hpp/cc       — XpuStream class (19 overrides)
api_impl_v200.cc:94     — Single dispatch point
```

---

## 2. Scope Assessment

### What Unification Would Require

**Phase 1: Create XpuSubmitPipeline**
- Extract from `XpuSendTask` (similar to DavidSubmitPipeline)
- Implement `BuildAndSend()` with `TprtSqe_t` format
- Add to `CreateSubmitPipeline()` factory

**Phase 2: Route Through Engine::SubmitTask**
- Modify `api_impl_v200.cc` to remove XPU bypass
- Or modify `XpuLaunchKernelV2` to call `Engine::SubmitTask`

**Phase 3: Test & Cleanup**
- Validate on XPU hardware
- Remove `XpuSendTask` callers

### Estimated Effort
| Phase | Effort | Risk |
|-------|--------|------|
| Create XpuSubmitPipeline | 0.5 days | Low |
| Route through Engine | 0.5 days | Medium |
| Testing | 1 day | High (needs hardware) |
| **Total** | **2 days** | **Medium** |

---

## 3. Key Questions

### Q1: Does XPU use the same SQE format as Stars/David?
- XPU uses `TprtSqe_t` (TPRT format)
- David uses `rtDavidSqe_t`
- Stars uses `rtStarsSqe_t`
- **Answer needed:** Are these compatible or do we need XpuSubmitPipeline?

### Q2: Why is XPU AICPU-only?
- `XpuLaunchKernelV2` checks `RT_KERNEL_REG_TYPE_NON_CPU` and `RT_ARGS_CPU_EX`
- Is this a hardware limitation or software choice?
- **Impact:** Simpler scope, but may limit unified path usefulness

### Q3: Is XPU actively maintained?
- Chip type `CHIP_XPU = 20`
- How many production deployments?
- What's the hardware roadmap?

### Q4: Can we test without XPU hardware?
- Do UTs cover XPU paths?
- Is there an emulator?

---

## 4. My Initial Assessment

### Pros of Proceeding
1. **Much smaller scope** — 1 dispatch point, 142 LOC vs David's 88 overrides
2. **Lower risk** — Isolated path, AICPU only
3. **Good practice case** — Simpler than David, validates pipeline approach
4. **Foundation exists** — Pipeline pattern proven in M1-M4

### Cons of Proceeding
1. **Same blocker** — Need XPU hardware for testing
2. **Unknown SQE format** — Is `TprtSqe_t` compatible with pipeline?
3. **Unknown maintenance value** — Is XPU actively used?
4. **Creates precedent** — If we unify XPU, should unify David too

### My Recommendation (Pending Reviewer Input)
**PROCEED with caution** — XPU is simpler and lower risk. Could serve as a proof-of-concept before tackling David. But need answers to Q1-Q4 first.

---

## 5. Questions for Reviewer

Please investigate independently:

1. **Look at `TprtSqe_t` vs pipeline SQE types** — Are they compatible?
2. **Check XPU test coverage** — Can we validate without hardware?
3. **Assess the dispatch simplicity** — Is routing really just 1 line change?
4. **Risk assessment** — What breaks if XpuSendTask goes through pipeline?
5. **Your recommendation** — PROCEED, DEFER, or something else?

---

## 6. Comparison Matrix

| Aspect | Main Agent View | Reviewer View | Resolution |
|--------|-----------------|---------------|------------|
| Scope | Small (1 dispatch) | **Confirmed** — Single dispatch at api_impl_v200.cc:93-94 | ✅ Agreement |
| Risk | Low-Medium | **Medium-High** — Driver incompatibility is major | ⚠️ Disagree |
| SQE compatibility | Unknown | **NOT COMPATIBLE** — Different driver, different format | 🔴 Key finding |
| Testing feasibility | Unknown | **Good** — 3,071 LOC of XPU tests with mocks, no hardware needed | ✅ Good news |
| Recommendation | PROCEED with caution | **DEFER** — Low value, some risk | ⚠️ Disagree |

---

## 7. Reviewer Independent Analysis

**Date:** 2026-02-08  
**Reviewer:** subagent:reviewer

### 7.1 SQE Format Analysis (Q1)

I examined the actual type definitions:

**TprtSqe_t (XPU) — from tprt_sqe_cqe.h:**
```c
union TprtSqe_t {
    TprtStarsCommonSqe_t commonSqe;
    TprtStarsAicpuSqe aicpuSqe;  // Only 2 types total
};

struct TprtStarsAicpuSqe {
    TprtStarsSqeHeader_t header;  // sqId, taskSn
    uint64_t startPcAddr;
    uint64_t argsAddr;
    uint32_t timeout;
    uint32_t res[9];
};
```

**rtStarsSqe_t — from stars.hpp:**
```c
union rtStarsSqe_t final {
    rtStarsCommonSqe_t commonSqe;
    RtStarsKernelSqe fftsKernelSqe;
    RtStarsAicpuKernelSqe aicpuSqe;
    // ... 25+ more types: event, memcpy, DVPP, RDMA, etc.
};
```

**Key Findings:**
1. **Different driver APIs**: XPU uses `TprtSqPushTask()` (TPRT driver), Stars/David use `halSqTaskSend()` (NPU HAL)
2. **Different SQE structure**: XPU is simple (2 types), Stars/David are complex (25+ types)
3. **Different task universe**: XPU only supports AICPU. No events, memcpy, DVPP, kernels other than AICPU

**Verdict: NOT COMPATIBLE** — Creating XpuSubmitPipeline would require:
- Completely different `BuildAndSend()` producing `TprtSqe_t`
- Different driver call path
- No actual code sharing with StarsSubmitPipeline or DavidSubmitPipeline

### 7.2 Why AICPU-Only (Q2)

From `task_manager_xpu.cc`:
```cpp
static void RegTaskToXpuSqefunc(void) {
    for (uint32_t i = 0U; i < TS_TASK_TYPE_RESERVED; i++) {
        g_toXpuSqeFunc[i] = nullptr;  // Default: unsupported
    }
    g_toXpuSqeFunc[TS_TASK_TYPE_KERNEL_AICPU] = &ConstructTprtAICpuSqeForDavinciTask;
    // Only AICPU is implemented
}
```

From `xpu_aicpu_c.cc`:
```cpp
COND_RETURN_ERROR_MSG_INNER(kernel->GetKernelRegisterType() == RT_KERNEL_REG_TYPE_NON_CPU,
    RT_ERROR_INVALID_VALUE,
    "Xpu Kernel launch only supports AICPU operators...");
```

**This is deliberate design** — The TPRT driver and XPU hardware are designed for AICPU workloads only. No AICore, no vector operations, no DVPP.

### 7.3 Test Coverage Assessment (Q4)

```
tests/ut/runtime/runtime/test/platform/910_95/xpu/
├── rt_utest_xpu_launch.cc      (710 lines) — covers XpuSendTask flow
├── rt_utest_xpu_stream.cc      (451 lines)
├── rt_utest_xpu_device.cc      (416 lines)
├── rt_utest_xpu_task.cc        (276 lines)
└── ... (10 more test files)
Total: 3,071 lines of XPU tests
```

Test approach:
- Uses `MOCKER(XpuSendTask)` and `MOCKER(TprtSqPushTask)` to stub driver calls
- Tests can run **without XPU hardware**
- Good coverage of launch flow, stream management, error handling

**Verdict: Testing is feasible** — Pipeline changes can be validated with existing mock infrastructure.

### 7.4 Routing Change Assessment (Q3)

The dispatch point at `api_impl_v200.cc:93-94`:
```cpp
if (IS_SUPPORT_CHIP_FEATURE(dev->GetChipType(), RtOptionalFeatureType::RT_FEATURE_XPU)) {
    return XpuLaunchKernelV2(kernel, blockDim, argsWithType, stm, taskCfg);
}
```

**Analysis:**
- Only 1 call site for `XpuLaunchKernelV2` (confirmed via grep)
- Change IS simple in terms of lines of code
- BUT: Routing through `Engine::SubmitTask` requires the pipeline to handle TPRT driver calls

### 7.5 Risk Assessment — What Breaks? (Q5)

If `XpuSendTask` went through `TaskSubmitPipeline::Submit()`:

| Step | Current XPU | Pipeline Requirement | Gap |
|------|-------------|---------------------|-----|
| ValidateStream | XpuCheckTaskCanSend | Similar | ✅ Compatible |
| EnsureCapacity | Waits on RT_ERROR_TASKRES_QUEUE_FULL | Stars/David logic | ⚠️ Different impl |
| AcquireLock | StreamLock() | Same | ✅ Compatible |
| AllocTask | XpuAllocTaskInfo | DavidTaskResManage | ✅ Uses same class |
| PrepareTask | XpuSaveTaskCommonInfo, XpuSetArgsAicpu | Custom | ⚠️ Different impl |
| **BuildAndSend** | `ToConstructXpuSqe` + `TprtSqPushTask` | `ToConstructSqe` + `halSqTaskSend` | 🔴 **INCOMPATIBLE** |
| PostSubmit | XpuSendTaskPostProc | Stars/David logic | ⚠️ Different impl |

**The `BuildAndSend` step is the blocker** — Cannot use existing pipeline because:
1. SQE format is different (`TprtSqe_t` vs `rtStarsSqe_t`)
2. Driver call is different (`TprtSqPushTask` vs `halSqTaskSend`)

### 7.6 Unification Value Assessment

**What would "unification" actually gain us?**

| Benefit | Reality |
|---------|---------|
| Shared code | ❌ No — Different SQE, different driver, different task types |
| Unified interface | ⚠️ Partial — Same method names, but completely different implementations |
| Simplified maintenance | ❌ No — Would add XpuSubmitPipeline class with 8 virtual hooks, same maintenance burden |
| Consistency | ⚠️ Marginal — XPU is already isolated, not causing confusion |

**What would we actually build?**

An `XpuSubmitPipeline` that:
- Implements all 8 virtual hooks with XPU-specific logic
- Calls `TprtSqPushTask` instead of `halSqTaskSend`
- Builds `TprtSqe_t` instead of `rtStarsSqe_t`
- **Shares nothing** with StarsSubmitPipeline except the abstract interface

This is **interface unification without code sharing** — questionable value.

---

## 8. Reviewer Recommendation: **DEFER**

### Rationale

1. **Low unification value** — XPU uses fundamentally different infrastructure (TPRT driver, TprtSqe_t format, AICPU-only). Creating XpuSubmitPipeline provides interface consistency but zero code reuse.

2. **Current code is clean and working** — 142 LOC, single dispatch point, 3K+ lines of tests. The "smell" that triggered refactoring elsewhere (88 David overrides, 70+ call sites) doesn't exist here.

3. **Risk without reward** — Any pipeline change risks regressions. For David (many call sites, complex types), the reward is consolidation. For XPU (1 call site, 1 type), the reward is... a different way of doing the same thing.

4. **Not a useful precedent** — XPU unification wouldn't prove anything about David unification because the challenges are completely different:
   - David: Same driver, similar SQE, need to consolidate 88 overrides
   - XPU: Different driver, different SQE, only 1 override

5. **Opportunity cost** — Engineering time spent on XPU unification could be spent on higher-value improvements.

### Alternative: If Unification is Mandated

If architectural consistency requires XPU to use the pipeline pattern:

1. **Create lightweight wrapper only** — Don't implement full 8-hook pipeline; create a minimal `XpuSubmitWrapper` that adapts the interface without restructuring internals
2. **Keep TPRT driver path intact** — Don't try to route through `halSqTaskSend`
3. **Add feature flag** — Allow rollback if issues discovered
4. **Limit scope** — Only touch `api_impl_v200.cc` dispatch, keep `XpuSendTask` internals unchanged

### Disagreement Summary

| Main Agent | Reviewer | Resolution Needed |
|------------|----------|-------------------|
| PROCEED with caution | **DEFER** | Discuss value proposition |
| XPU simpler = good practice | XPU different = poor test case | What are we trying to prove? |
| Could serve as proof-of-concept | Proves nothing about David | Different problems, different solutions |

**Key question for resolution:** What is the actual goal?
- If goal is "consistent interface everywhere" → Proceed, but acknowledge low ROI
- If goal is "reduce maintenance burden" → Defer, XPU maintenance burden is already minimal
- If goal is "validate pipeline approach before David" → Defer, XPU doesn't validate anything relevant to David
