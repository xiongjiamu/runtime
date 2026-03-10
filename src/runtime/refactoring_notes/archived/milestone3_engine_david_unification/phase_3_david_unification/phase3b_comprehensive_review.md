# Phase 3B Comprehensive Review: Before Mass Deletion

**Date:** 2026-02-05  
**Purpose:** Verify approach before deleting ~72 ApiImplDavid routing overrides

---

## The Claim

**Thesis:** ApiImplDavid routing overrides can be deleted because:
1. Base `ApiImpl` routes through `Context → Engine → Pipeline`
2. `DavidSubmitPipeline` handles David-specific SQE construction (Phase 3A)
3. David-specific validation can be moved INTO the pipeline
4. After deletion, calls fall through to base class → same end result

---

## Evidence Required

### 1. Path Equivalence

**Old Path (ApiImplDavid):**
```
rtKernelLaunch()
  → ApiImplDavid::KernelLaunch()
    → StreamLaunchKernelV1()
      → AllocTaskInfoForCapture()
      → SaveTaskCommonInfo()
      → DavidSendTask()
        → ToConstructDavidSqe()
        → halSqTaskSend()
```

**New Path (after deletion):**
```
rtKernelLaunch()
  → ApiImpl::KernelLaunch()
    → Context::LaunchKernel()
      → stm->AllocTask()
      → AicTaskInit()
      → Device::SubmitTask()
        → Engine::SubmitTask()
          → DavidSubmitPipeline::Submit()
            → EnsureCapacity() [David validation]
            → AllocTask()
            → BuildAndSend() [Direct SQE construction]
              → ToConstructDavidSqe()
              → halSqTaskSend()
```

**Key Question:** Do both paths produce identical:
- [ ] TaskInfo structure?
- [ ] SQE bytes?
- [ ] Hardware behavior?

### 2. Validation Equivalence

| ApiImplDavid Check | Base Class Check | Pipeline Check | Equivalent? |
|--------------------|------------------|----------------|-------------|
| `isLaunchVec` → NOT_SUPPORT | None | `type == AIVEC` → NOT_SUPPORT | ✅ Added |
| Context valid | Context valid | — | ✅ Same |
| Stream in context | Stream in context | — | ✅ Same |
| — | — | Device/stream abort | ✅ Pipeline adds |

### 3. Feature Parity

**Features that must work after deletion:**
- [ ] Kernel launch (stubFunc)
- [ ] Kernel launch with handle
- [ ] Kernel launch with tiling
- [ ] AICPU kernel launch
- [ ] Memcpy async
- [ ] Memset async
- [ ] Event record/wait
- [ ] Notify record/wait
- [ ] Stream sync
- [ ] Profiler trace
- [ ] Debug register

### 4. Test Coverage

| Test Suite | Count | Status |
|------------|-------|--------|
| David Task Tests | 200 | ✅ Pass |
| David API Tests | 329 | Need to verify |
| Cloud Tests | 3 | ✅ Pass |

---

## Risk Analysis

### High Risk Methods (delete last)
- `KernelLaunch` — highest traffic
- `KernelLaunchWithHandle` — high traffic
- `MemcpyAsync` — high traffic

### Medium Risk Methods
- Event operations — event subsystem coupling
- Notify operations — notify subsystem coupling
- Stream operations — stream state coupling

### Low Risk Methods (delete first)
- Debug/Profiling — rarely called
- Label operations — specific use case
- Model operations — specific use case

---

## Deletion Strategy

### Phase 3B-1: Prove the pattern (1-2 methods)
1. Delete `KernelLaunch` + `KernelLaunchWithHandle`
2. Run full test suite (529+ tests)
3. If pass → pattern is valid
4. If fail → analyze and fix

### Phase 3B-2: Low risk batch
- Delete Debug/Profiling (8 methods)
- Delete Label operations (3 methods)
- Delete Model operations (4 methods)

### Phase 3B-3: Medium risk batch
- Delete Stream operations (7 methods)
- Delete Event operations (6 methods)
- Delete Notify operations (10 methods)

### Phase 3B-4: High risk batch
- Delete Memory operations (7 methods)
- Delete remaining Kernel launch variants (8 methods)
- Delete Task launch (5 methods)

---

## Questions for Reviewer

1. **Path equivalence:** Is `Context::LaunchKernel` → Pipeline path functionally equivalent to `StreamLaunchKernelV1` → DavidSendTask path?

2. **TaskInfo compatibility:** Does Context layer populate TaskInfo identically to the _c.cc layer functions?

3. **Capture mode:** Does the new path handle capture mode correctly? (Stream graph capture)

4. **Lock ordering:** Does the new path maintain same lock ordering as old path?

5. **Error handling:** Are error codes and cleanup equivalent?

---

## Decision Checkpoint

Before proceeding with mass deletion:

- [ ] Reviewer confirms path equivalence
- [ ] Reviewer confirms validation equivalence  
- [ ] KernelLaunch deletion tested successfully
- [ ] Full test suite passes (529+ tests)

---

## References

- Phase 1D: Call-site audit (`1d_call_site_audit.md`)
- Phase 1B: ApiImplDavid categorization (`1b_apiimpldavid_categorization.md`)
- Phase 3A: DavidSubmitPipeline implementation (commit `fd1b62ea`)
