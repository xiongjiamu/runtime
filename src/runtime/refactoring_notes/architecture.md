# Architecture Notes — Stream Subsystem

## Dual-Path Kernel Launch (Post-P1)

```
Path A: Stars/DC (Unified Pipeline)
  rtKernelLaunch() → ApiImpl::KernelLaunch()
    → Context::LaunchKernel() → Engine::SubmitTask()
    → TaskSubmitPipeline::Submit()
      ├── StarsSubmitPipeline → halSqTaskSend()
      └── DcSubmitPipeline → halSqTaskSend()

Path B: David (Bypass Path)
  rtKernelLaunch() → ApiImplDavid::StreamLaunchKernelV2()
    → DavidSendTask() → halSqTaskSend()
    [Many calls now via DavidTaskSubmitter wrapper]
```

## Key Abstractions (Created by P1)

| Class | File | Purpose |
|-------|------|---------|
| TaskSubmitPipeline | task_submit_pipeline.cc | Unified submission for Stars/DC |
| StarsSubmitPipeline | (subclass) | Stars SQE construction + submit |
| DcSubmitPipeline | (subclass) | DC SQE construction + submit |
| DavidSubmitPipeline | david_submit_pipeline.cc | David SQE (exists but UNUSED) |
| DavidTaskSubmitter | david_task_submitter.cc | Wrapper around DavidSendTask boilerplate |
| StreamTimeline | (extracted) | Profiling timeline management |
| StreamArgRecycleManager | (extracted) | Argument pool recycling |
| StreamDfxHelper | (extracted) | Debug/diagnostic functions |
| StreamCaptureManager | (extracted) | CUDA graph-style capture |

## Platform Classes

- **Stream** — base class (74 data members post-P1)
- **DavidStream** — 29 overrides (genuine platform differences)
- **XpuStream** — 15 overrides (uses TPRT driver, not NPU HAL)

## Key Files

| File | Purpose |
|------|---------|
| stream.hpp/cc | Stream base class |
| stars_david.cc | SQE builder dispatcher (204 LOC post-P1) |
| stars_*_sqe_builder.cc | Focused SQE builders (5 files) |
| task_submit_pipeline.cc | Pipeline factory |
| david_task_submitter.cc | David submission wrapper |

## For Detailed P1 Architecture Analysis

See `archived/milestone4_architecture_doc/phase4a_architecture_diagram.md`
