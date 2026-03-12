# Architecture Notes — Stream Subsystem (Current State)

Last updated: 2026-03-11 (after M1 completion)

## Kernel Launch Paths

```
Path A: Stars/DC
  rtKernelLaunch() → ApiImpl::KernelLaunch()
    → Context::LaunchKernel() → Engine::SubmitTask()
      → stars_david.cc dispatch table → halSqTaskSend()

Path B: David (Bypass Path)
  rtKernelLaunch() → ApiImplDavid::StreamLaunchKernelV2()
    → DavidSendTask() → halSqTaskSend()
    [7 internal callers bypass ApiImplDavid entirely: stream teardown, error recovery]
```

Note: `TaskSubmitPipeline`, `DavidTaskSubmitter` etc. were P1 abstractions on a different repo.
They do NOT exist in this codebase.

## Stream Class Hierarchy

| Class | File | Members | Overrides | Notes |
|-------|------|---------|-----------|-------|
| Stream | stream.hpp/cc | ~126 (post-M1) | — | Base class. Was ~158 pre-M1. |
| DavidStream | stream_david.hpp/cc | + David-specific | 42 | Stars variant for David scheduling |
| XpuStream | stream_xpu.hpp/cc | + XPU-specific | ~15 | Uses TPRT driver (out of scope) |

## M1 Extracted Helpers (composed by value in Stream)

| Helper | File | Members Moved | Purpose |
|--------|------|---------------|---------|
| StreamTimeline | stream_timeline.hpp/cc | ~4 | Timeline allocation, offset, base translation |
| StreamArgRecycleManager | stream_arg_recycle_manager.hpp/cc | ~5 | Arg pool ring buffer recycling |
| StreamDfxHelper | stream_dfx_helper.hpp/cc | ~10 | Debug flags, profiling, overflow, task tags |
| StreamCaptureManager | stream_capture_manager.hpp (header-only) | ~13 | CUDA graph-style capture, task groups |

All helpers are composed by value (not pointer). Inline forwarding on Stream preserves
the external API. Virtual methods that DavidStream overrides stay on Stream.

## Key Files

| File | LOC | Purpose |
|------|-----|---------|
| stream.hpp | ~1600 | Stream base class declaration |
| stream.cc | ~4000 | Stream base implementation |
| stream_david.cc | ~1300 | DavidStream overrides + David-specific logic |
| stars_david.cc | 2221 | SQE builder dispatcher (M2 target: split to ≤300) |
| stars_david.hpp | — | SQE builder declarations |

## Lock Ordering

```
streamSyncMutex_ (outermost)
  → streamMutex_
    → recycleMutex_
      → publicTaskMutex_
        → davinciTaskMutex_

Independent (no ordering constraint between them):
  captureLock_, dfx locks, timeline mutex, argRecycle mutex
```

## Platform Notes

- Stars is the HW task scheduling framework. David and HWTS are scheduling module types.
- David is NOT a separate platform — it runs on the same 910B hardware.
- XPU uses TPRT driver with zero code sharing (out of scope for this refactoring).

## For P1 Architecture Analysis

See `archived/milestone4_architecture_doc/phase4a_architecture_diagram.md`
