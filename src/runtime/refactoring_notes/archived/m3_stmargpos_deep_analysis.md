# stmArgPos Deep Analysis: High-Water Mark Design

**Date:** 2026-02-06  
**Status:** ✅ VERIFIED (independently confirmed by reviewer)

## Key Discovery

`stmArgPos` is NOT a per-task allocation tracker. It's a **HIGH-WATER MARK** for in-order arg pool recycling.

## Evidence

### 1. Tasks That Don't Allocate Args Still Call GetArgPos()

From `stream_c.cc`:
```cpp
// StreamCCULaunch - doesn't call LoadArgsInfo, but still:
ccuLaunchTask->stmArgPos = static_cast<DavidStream *>(dstStm)->GetArgPos();
```

Same pattern in: CMO tasks, debug tasks, write-value tasks, nop tasks, etc.

### 2. The Recycling Mechanism

From `arg_manage_david.cc:RecycleStmArgPos`:
```cpp
if ((stmArgPos == UINT32_MAX) || (devArgResBaseAddr_ == nullptr)) {
    return true;  // Skip if UINT32_MAX
}
// ...
stmArgHead_.Set(stmArgPos);  // Advance HEAD to this position
```

When a task completes, all arg pool memory BEFORE stmArgPos is recycled.

### 3. Sequential Ordering Example

```
Task 1 (kernel): allocates args at pos 0-100,   stmArgPos=100
Task 2 (CCU):    no args allocated,             stmArgPos=100 (captures current mark)
Task 3 (kernel): allocates args at pos 100-200, stmArgPos=200
Task 4 (CCU):    no args allocated,             stmArgPos=200 (captures current mark)
```

When tasks complete in order:
- Task 1 completes → HEAD advances to 100, memory 0-100 recycled
- Task 2 completes → HEAD stays at 100 (no change)
- Task 3 completes → HEAD advances to 200, memory 100-200 recycled

## Why GetArgPos() Is Called at Call Sites

1. **Watermark timing**: Must capture position AFTER all preceding allocations
2. **Cross-task ordering**: CCU task's stmArgPos includes kernel task's allocations
3. **Lock protection**: All calls are within StreamLock, ensuring serialization

## Why 26 Tasks Don't Set stmArgPos

Config/metadata tasks (timeout, dump info, load info) are excluded from recycling:
- They don't allocate args
- They don't need to participate in watermark tracking
- Leaving stmArgPos=UINT32_MAX causes RecycleStmArgPos to skip them

## Implications for Refactoring

### What Works: Virtual GetArgPos() on Stream
```cpp
// Stream base
virtual uint32_t GetArgPos() const { return UINT32_MAX; }

// DavidStream/XpuStream override
uint32_t GetArgPos() const override { return argManage_->GetStmArgPos(); }
```

- Call sites become `stm->GetArgPos()` - no casts
- Stars returns UINT32_MAX → recycling skipped (correct)
- Watermark semantics preserved

### What Doesn't Work: Move into DavidSendTask
- Would lose watermark ordering
- Config tasks would incorrectly get watermarks
- Breaks the in-order recycling design

## Reviewer Verification Results

Independent reviewer investigation confirmed all findings:

| Finding | Main Agent | Reviewer | Match |
|---------|------------|----------|-------|
| stmArgPos purpose | High-water mark for in-order recycling | Ring buffer watermark for arg pool recycling | ✅ |
| Why at call sites | Captures position after allocation | Captures tail AFTER args allocated | ✅ |
| Config tasks | 26 don't set (leave UINT32_MAX) | ~30% don't set (config tasks) | ✅ |
| Virtual GetArgPos() | Would work | Would work cleanly | ✅ |

**Verdict:** Both agents independently reached the same conclusion through different investigation paths.

## Code References

- `GetArgPos()`: `stream_david.cc:1008`, `stream_xpu.cc:307`
- `GetStmArgPos()`: `arg_manage_david.cc:187`
- `RecycleStmArgPos()`: `arg_manage_david.cc:69`
- `ArgReleaseSingleTask()`: `stream_david.cc:954`
- Call sites: `stream_c.cc`, `event_c.cc`, `notify_c.cc`, etc. (41 total)
