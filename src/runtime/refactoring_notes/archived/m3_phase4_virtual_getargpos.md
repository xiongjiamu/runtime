# M3 Phase 4: Virtual GetArgPos()

**Date:** 2026-02-06  
**Status:** ✅ COMPLETE (commit 9e44d826)

## Goal

Eliminate 42 platform casts by making `GetArgPos()` virtual on Stream base class.

## Verified Design

```cpp
// Stream base (stream.hpp)
virtual uint32_t GetArgPos() const { return UINT32_MAX; }

// DavidStream override
uint32_t GetArgPos() const override;

// XpuStream override  
uint32_t GetArgPos() const override;
```

## Implementation Steps

### Step 1: Add virtual GetArgPos() to Stream base ✅
- [x] Add `virtual uint32_t GetArgPos() const { return UINT32_MAX; }` to stream.hpp
- [x] Build to verify no conflicts

### Step 2: Add override to DavidStream ✅
- [x] Change `uint32_t GetArgPos();` to `uint32_t GetArgPos() const override;`
- [x] Update implementation in stream_david.cc (add const)
- [x] Build + test

### Step 3: Add override to XpuStream ✅
- [x] Change `uint32_t GetArgPos() const;` to `uint32_t GetArgPos() const override;`
- [x] Build + test

### Step 4: Update call sites (41 David + 1 XPU) ✅
Files updated:
- [x] stream_c.cc (15 sites)
- [x] event_c.cc (4 sites)
- [x] aicpu_c.cc (2 sites)
- [x] aix_c.cc (1 site)
- [x] memcpy_c.cc (4 sites)
- [x] dvpp_c.cc (3 sites)
- [x] fusion_c.cc (2 sites)
- [x] notify_c.cc (3 sites)
- [x] count_notify.cc (2 sites)
- [x] profiler_c.cc (2 sites)
- [x] model_c.cc (1 site)
- [x] cond_c.cc (1 site)
- [x] task_xpu.cc (1 site - XPU)

### Step 5: Final verification ✅
- [x] Build runtime_utest - PASS
- [x] Run ProgramTest - 17/17 PASS
- [x] Grep confirms 0 remaining DavidStream/XpuStream GetArgPos casts

## Acceptance Criteria

1. Zero `static_cast<DavidStream*>(...)->GetArgPos()` remaining
2. Zero `static_cast<XpuStream*>(...)->GetArgPos()` remaining
3. All 529 David tests pass
4. No regressions in other platforms
