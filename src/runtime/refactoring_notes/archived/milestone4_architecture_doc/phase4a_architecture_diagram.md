# Phase 4A: Kernel Launch Architecture Diagram

**Date:** 2026-02-08

---

## Overview: Two Paths to Hardware

The CANN Runtime currently has **two kernel launch paths** that reach the NPU hardware:

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                         KERNEL LAUNCH PATHS                                  │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                              │
│  PATH A: Unified Pipeline (Stars/DC)         PATH B: David Bypass           │
│  ═══════════════════════════════════         ═══════════════════            │
│                                                                              │
│  rtKernelLaunch() / API                      rtKernelLaunch() / API         │
│         │                                           │                        │
│         ▼                                           ▼                        │
│  ┌─────────────────┐                        ┌─────────────────┐              │
│  │ ApiImpl::       │                        │ ApiImplDavid::  │              │
│  │ KernelLaunch()  │                        │ LaunchKernelV2()│              │
│  └────────┬────────┘                        └────────┬────────┘              │
│           │                                          │                        │
│           ▼                                          ▼                        │
│  ┌─────────────────┐                        ┌─────────────────┐              │
│  │ Context::       │                        │ StreamLaunch    │              │
│  │ LaunchKernel()  │                        │ KernelV2()      │              │
│  └────────┬────────┘                        │ (in aix_c.cc)   │              │
│           │                                 └────────┬────────┘              │
│           ▼                                          │                        │
│  ┌─────────────────┐                                 │                        │
│  │ Device::        │                                 │                        │
│  │ SubmitTask()    │                                 │                        │
│  └────────┬────────┘                                 │                        │
│           │                                          │                        │
│           ▼                                          │                        │
│  ┌─────────────────┐                                 │                        │
│  │ Engine::        │                                 │                        │
│  │ SubmitTask()    │◄─── RT_USE_SUBMIT_PIPELINE     │                        │
│  └────────┬────────┘     (feature flag)              │                        │
│           │                                          │                        │
│   ┌───────┴───────┐                                  │                        │
│   │ if flag ON    │                                  │                        │
│   ▼               ▼                                  │                        │
│  ┌────────┐  ┌────────────┐                          │                        │
│  │Pipeline│  │AllocTask   │                          │                        │
│  │Submit()│  │AndSend()   │                          │                        │
│  └───┬────┘  └─────┬──────┘                          │                        │
│      │             │                                  │                        │
│      ▼             │                                  ▼                        │
│  ┌────────────────┐│                        ┌─────────────────┐              │
│  │ Stars/Dc       ││                        │ DavidSendTask() │              │
│  │ SubmitPipeline ││                        │ (in task_david) │              │
│  └───────┬────────┘│                        └────────┬────────┘              │
│          │         │                                  │                        │
│          ▼         ▼                                  ▼                        │
│  ┌─────────────────────────────────────────────────────────────┐             │
│  │                    halSqTaskSend()                           │             │
│  │                    (Driver API)                              │             │
│  └─────────────────────────────────────────────────────────────┘             │
│                              │                                                │
│                              ▼                                                │
│  ┌─────────────────────────────────────────────────────────────┐             │
│  │                    NPU HARDWARE                              │             │
│  └─────────────────────────────────────────────────────────────┘             │
│                                                                              │
└─────────────────────────────────────────────────────────────────────────────┘
```

---

## Path A: Unified Pipeline (Stars/DC platforms)

### When Used
- Stars platform kernel launches (when RT_USE_SUBMIT_PIPELINE enabled)
- DC platform kernel launches
- Non-David platforms

### Code Flow
```
1. API Layer
   rtKernelLaunch() → ApiImpl::KernelLaunch()
   
2. Context Layer
   ApiImpl::KernelLaunch() → Context::LaunchKernel()
   - Kernel lookup, validation, TaskInfo creation
   
3. Device Layer
   Context::LaunchKernel() → device_->SubmitTask()
   - Routes to Engine
   
4. Engine Layer
   Device::SubmitTask() → Engine::SubmitTask()
   - IF RT_USE_SUBMIT_PIPELINE defined:
     → pipeline->Submit() → Stars/DcSubmitPipeline
   - ELSE:
     → AllocTaskAndSend() → internal path
   
5. Pipeline Layer
   StarsSubmitPipeline::BuildAndSend()
   - Constructs rtStarsSqe_t via ToConstructSqe()
   - Calls halSqTaskSend()
   
6. Driver Layer
   halSqTaskSend() → NPU hardware
```

### Key Files
| Layer | File | Function |
|-------|------|----------|
| API | `api_impl.cc` | `ApiImpl::KernelLaunch()` |
| Context | `context.cc` | `Context::LaunchKernel()` |
| Device | `raw_device.hpp` | `RawDevice::SubmitTask()` |
| Engine | `engine.cc:147` | `Engine::SubmitTask()` |
| Pipeline | `stars_submit_pipeline.cc` | `StarsSubmitPipeline::BuildAndSend()` |
| SQE | `stars.hpp` | `ToConstructSqe()` |

---

## Path B: David Bypass (David platform)

### When Used
- David platform kernel launches (ALL of them currently)
- Via ApiImplDavid overrides

### Code Flow
```
1. API Layer
   rtKernelLaunch() → ApiImplDavid::LaunchKernelV2()
   - Override intercepts before base ApiImpl
   
2. Stream Helper Layer
   ApiImplDavid::LaunchKernelV2() → StreamLaunchKernelV2()
   - In aix_c.cc (David-specific helper)
   - Direct task allocation via AllocTaskInfoForCapture()
   - Arg loading via davidStm->LoadArgsInfo()
   
3. Task Submission
   StreamLaunchKernelV2() → DavidSendTask()
   - In task_david.cc
   - Constructs rtDavidSqe_t via ToConstructDavidSqe()
   - Calls halSqTaskSend()
   
4. Driver Layer
   halSqTaskSend() → NPU hardware
```

### Key Files
| Layer | File | Function |
|-------|------|----------|
| API | `api_impl_david.cc` | `ApiImplDavid::LaunchKernelV2()` |
| Helper | `aix_c.cc:438` | `StreamLaunchKernelV2()` |
| Task | `task_david.cc:263` | `DavidSendTask()` |
| SQE | `stars_david.hpp` | `ToConstructDavidSqe()` |

---

## Why Two Paths Exist

### Historical Context (inferred from code)
1. David platform was developed with its own submission path
2. `DavidSendTask()` was the original/only way for David
3. Unified pipeline (`TaskSubmitPipeline`) added later
4. `DavidSubmitPipeline` created to unify, but never activated

### Current Situation
- David overrides bypass the unified infrastructure
- `RT_USE_SUBMIT_PIPELINE` flag exists but doesn't affect David kernel launches
- `DavidSubmitPipeline` exists but `CreateSubmitPipeline()` never instantiates it

---

## SQE Format Difference

| Platform | SQE Type | Construction Function |
|----------|----------|----------------------|
| Stars | `rtStarsSqe_t` | `ToConstructSqe()` |
| DC | `rtDcSqe_t` | DC-specific builder |
| David | `rtDavidSqe_t` | `ToConstructDavidSqe()` |

**Open Question (Q1):** Are these formats interchangeable on David hardware?

---

## Feature Flag: RT_USE_SUBMIT_PIPELINE

| Defined | Behavior |
|---------|----------|
| YES (tests) | Engine uses `pipeline->Submit()` |
| NO (production) | Engine uses `AllocTaskAndSend()` |

**But:** David kernel launches never reach `Engine::SubmitTask()` anyway — they go through `StreamLaunchKernelV2()` directly.

---

## Path to Unification (When Blockers Clear)

```
CURRENT                              UNIFIED (Target)
═══════                              ═══════════════

ApiImplDavid::LaunchKernelV2()       DELETE ──┐
       │                                      │
       ▼                                      │
StreamLaunchKernelV2()               DELETE ──┤
       │                                      │
       ▼                                      │
DavidSendTask()                      DELETE ──┘
       │                                      
       │                                      
       │         ┌────────────────────────────┘
       │         │
       │         ▼
       │    ApiImpl::KernelLaunch()
       │         │
       │         ▼
       │    Context::LaunchKernel()
       │         │
       │         ▼
       │    Engine::SubmitTask()
       │         │
       │         ▼
       │    DavidSubmitPipeline::Submit()  ◄── Fix CreateSubmitPipeline
       │         │                              to return this for David
       ▼         ▼
    halSqTaskSend()
```

---

## Summary Table

| Aspect | Path A (Pipeline) | Path B (David Bypass) |
|--------|-------------------|----------------------|
| Platforms | Stars, DC | David |
| Entry point | `ApiImpl::KernelLaunch` | `ApiImplDavid::LaunchKernelV2` |
| Task alloc | `Engine::SubmitTask` | `AllocTaskInfoForCapture` |
| SQE format | `rtStarsSqe_t` | `rtDavidSqe_t` |
| SQE builder | `ToConstructSqe` | `ToConstructDavidSqe` |
| Feature flag | `RT_USE_SUBMIT_PIPELINE` | N/A (always bypass) |
| Status | Active | Active |

---

*Phase 4A complete. Next: Phase 4B (override categorization)*
