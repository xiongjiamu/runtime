# Phase 2A: Enable DavidSubmitPipeline for David Platform

**Date:** 2026-02-09
**Status:** Ready for commit

## Summary

Enables `DavidSubmitPipeline` for David platform tasks going through `Engine::SubmitTask()`. This affects non-kernel tasks like memcpy, events, etc. Kernel launches continue to bypass the pipeline via `ApiImplDavid → DavidSendTask`.

## Changes

### 1. Header Guard (`task_submit_pipeline.hpp`)
- Added `#ifdef RT_HAS_DAVID_PIPELINE` around `DavidSubmitPipeline` class declaration
- Prevents vtable linkage issues in non-David builds

### 2. Factory Function (`task_submit_pipeline.cc`)
- Modified `CreateSubmitPipeline()` to return `DavidSubmitPipeline` when:
  - `isDavidPlatform == true` AND
  - `RT_HAS_DAVID_PIPELINE` is defined
- Updated comments to reflect Phase 2A dispatch logic

### 3. Production CMake (`v200.cmake`)
- Added source files to `david_series_common_task_src_file`:
  - `src/task/task_submit_pipeline.cc`
  - `src/task/task_submit/david_submit_pipeline.cc`
- Added compile definitions to `add_runtime_v200_library`:
  - `RT_USE_SUBMIT_PIPELINE`
  - `RT_HAS_DAVID_PIPELINE`

### 4. Test CMake (`CMakeLists.txt`)
- Added `RT_HAS_DAVID_PIPELINE` to `runtime_ut_david_static_lib`

## Build Verification

- ✅ David builds pass (runtime_utest_task_david, runtime_utest_api_david)
- ✅ Non-David builds pass (runtime_utest, runtime_utest_api)
- ✅ 101 DavidTaskTest tests pass

## Architecture

```
Engine::SubmitTask() path (non-kernel tasks):
├── David platform → DavidSubmitPipeline (NEW in Phase 2A)
├── Stars platform → StarsSubmitPipeline
└── DC platform    → DcSubmitPipeline

ApiImplDavid path (kernel launches):
└── DavidSendTask (unchanged, bypasses Engine::SubmitTask)
```

## Risk Assessment

**Low risk:**
- Only affects non-kernel David tasks through `Engine::SubmitTask()`
- Kernel launches unchanged (majority path for David)
- Feature-flagged via compile-time defines
- Easy to revert by removing v200.cmake changes

## Next Steps (Phase 2B)

1. Route more ApiImplDavid methods through `Engine::SubmitTask()`
2. Evaluate which David-specific kernel launch logic can be abstracted
3. Consider reducing direct `DavidSendTask` call sites
