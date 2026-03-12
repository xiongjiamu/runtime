# M3 Proposal: Consolidate stmArgPos Assignment

**Date:** 2026-02-06  
**Status:** Proposal (REVISED after deep analysis)

## Problem

41 David + 1 XPU locations in launch code do this:
```cpp
task->stmArgPos = static_cast<DavidStream *>(stm)->GetArgPos();
```

This forces launch code to know about platform-specific stream types.

## Recheck Findings

### What stmArgPos Is For
- Tracks arg pool position for memory recycling
- `UINT32_MAX` = no arg pool used (skip recycling)
- Actual value = recycle up to this position when task completes

### Task Categories
| Type | Sets stmArgPos? | Why |
|------|-----------------|-----|
| Kernel/compute tasks (41) | ✅ Yes | Use arg pool |
| Config tasks (26) | ❌ No | Don't use arg pool |

### Why "Move into DavidSendTask" Was Wrong
- Not all tasks use arg pool
- Can't blindly set stmArgPos for all tasks
- 26 tasks intentionally leave it as UINT32_MAX

### Why GetArgPos() Is Called at Call Sites (Not Inside)

**stmArgPos is a HIGH-WATER MARK for in-order recycling, not a per-allocation tracker.**

Even tasks that don't allocate args (CCU, CMO, debug) call GetArgPos() to capture the current watermark:
```
Task 1 (kernel): allocates args, stmArgPos=100
Task 2 (CCU):    no args,        stmArgPos=100 ← captures current mark  
Task 3 (kernel): allocates args, stmArgPos=200
```

When Task 2 completes → recycle up to 100 (all preceding allocations).

**This is why GetArgPos() must be called AFTER all arg allocations for preceding tasks.** Moving it into DavidSendTask would be too late for the watermark to be useful.

The 26 config tasks that DON'T set stmArgPos (timeout, dump info, etc.) are intentionally excluded from this ordering mechanism because they don't participate in arg recycling.

## Correct Fix: Virtual GetArgPos()

Add to Stream base class:

```cpp
// stream.hpp
class Stream {
public:
    virtual uint32_t GetArgPos() const { return UINT32_MAX; }  // Default: no arg pool
    ...
};

// stream_david.hpp  
class DavidStream : public Stream {
public:
    uint32_t GetArgPos() const override;  // Returns actual arg pool position
    ...
};

// stream_xpu.hpp
class XpuStream : public Stream {
public:
    uint32_t GetArgPos() const override;  // Returns actual arg pool position
    ...
};
```

Then launch code becomes platform-agnostic:
```cpp
// Before (42 sites):
task->stmArgPos = static_cast<DavidStream *>(stm)->GetArgPos();

// After:
task->stmArgPos = stm->GetArgPos();  // Virtual dispatch, no cast
```

## Why This Works

| Platform | GetArgPos() returns | Effect |
|----------|---------------------|--------|
| David | Actual position | Enables arg recycling |
| XPU | Actual position | Enables arg recycling |
| Stars | UINT32_MAX (default) | Recycling skipped |

The 26 config tasks that don't call GetArgPos() → still get UINT32_MAX → correct behavior.

## Impact

- **42 platform casts** → eliminated (41 David + 1 XPU)
- **Launch code** → platform-agnostic
- **No behavioral change** → same recycling logic

## Implementation Steps

1. Add `virtual uint32_t GetArgPos() const { return UINT32_MAX; }` to Stream
2. Add `override` to DavidStream::GetArgPos()
3. Add `override` to XpuStream::GetArgPos()
4. Replace `static_cast<DavidStream*>(stm)->GetArgPos()` with `stm->GetArgPos()` (41 sites)
5. Replace `static_cast<XpuStream*>(stm)->GetArgPos()` with `stm->GetArgPos()` (1 site)
6. Run tests

## Remaining Platform Casts (18)

After GetArgPos virtualization, these casts remain:
- `LoadArgsInfo<T>()` (9 sites) - template method, needs different approach
- `ArgRelease*()` (4 sites) - cleanup path
- Task recycle (4 sites) - platform-specific recycling

These can be addressed separately with similar virtual method patterns.

## Risk Assessment

**Low risk:**
- Pure interface addition (no behavior change)
- Default returns UINT32_MAX (safe fallback)
- Existing tests cover recycling behavior
- Gradual rollout possible (one file at a time)

**Verification:**
- 529 David tests must pass
- Grep confirms no remaining casts
