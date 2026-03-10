# Phase 3A: Activate TaskSubmitPipeline

**Date:** 2026-02-04
**Goal:** Enable `RT_USE_SUBMIT_PIPELINE` in UT builds, wire up pipeline creation/teardown, validate all tests pass.

## What Already Exists

1. **TaskSubmitPipeline base class** — template method with 8 virtual hooks
2. **3 concrete pipelines** — `DcSubmitPipeline`, `StarsSubmitPipeline`, `DavidSubmitPipeline`
3. **Engine::SubmitTask()** — already has `#ifdef RT_USE_SUBMIT_PIPELINE` branch that calls pipeline
4. **RawDevice** — has `GetSubmitPipeline()`/`SetSubmitPipeline()` behind `#ifdef`
5. **Factory function** — `CreateSubmitPipeline(isStars, isDavid)` behind `#ifdef`

## What Needs to Be Done

### Step 1: Wire up pipeline creation

In `RawDevice::Init()` (raw_device.cc ~line 612), after `engine_` creation:
```cpp
#ifdef RT_USE_SUBMIT_PIPELINE
    submitPipeline_ = CreateSubmitPipeline(IsStarsPlatform(), IsDavidPlatform());
    if (submitPipeline_ == nullptr) {
        RT_LOG(RT_LOG_WARNING, "Failed to create submit pipeline, falling back to legacy path.");
    }
#endif
```

### Step 2: Wire up pipeline teardown

In `RawDevice::~RawDevice()` (raw_device.cc ~line 105), add:
```cpp
#ifdef RT_USE_SUBMIT_PIPELINE
    DELETE_O(submitPipeline_);
#endif
```

### Step 3: Enable the flag in UT builds

In `tests/ut/runtime/runtime/CMakeLists.txt`, add `RT_USE_SUBMIT_PIPELINE` to the relevant `target_compile_definitions`:
- `runtime_ut_david_static_lib` (David tests)
- `runtimeut_src_static_lib` (Stars/DC tests)
- And all test binaries that exercise submit paths

### Step 4: Verify

Build all UTs. Run all test binaries. Expect 0 regressions since the pipeline code was extracted 1:1 from the original paths.

## Risk Assessment

**Low risk.** The pipeline implementations were mechanically extracted from the existing functions during M1. The `#ifdef` provides immediate rollback. The fallback path (`pipeline == nullptr`) is already in Engine::SubmitTask.

## Blast Radius

- `raw_device.cc` — 2 lines (init + teardown)
- `CMakeLists.txt` — add define to compile definitions
- No changes to any pipeline code or engine code (already written)
