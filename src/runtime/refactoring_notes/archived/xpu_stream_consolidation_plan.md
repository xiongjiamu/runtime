# XpuStream Consolidation Plan

**Status:** PLANNED (part of Kernel Launch Path Consolidation)  
**Created:** 2026-02-08  
**Prerequisite:** David Path Unification blockers resolved (or independent decision to proceed)

---

## 1. Relationship to Launch Path Consolidation

**XpuStream consolidation IS part of the same refactoring project as David Path Unification.**

| Aspect | David | XPU |
|--------|-------|-----|
| Direct send function | `DavidSendTask` | `XpuSendTask` |
| Pipeline exists? | `DavidSubmitPipeline` (unused) | ❌ None yet |
| Stream class | `DavidStream` | `XpuStream` |
| Override count | 29 | 19 |
| Chip type | CHIP_DAVID | CHIP_XPU (20) |
| Bypass pattern | `StreamLaunchKernelV2 → DavidSendTask` | `xpu_aicpu_c.cc → XpuSendTask` |

**Same architectural pattern:**
- Both have direct send paths that bypass `Engine::SubmitTask`
- Both need pipeline implementations to unify
- Both require routing changes to go through unified path

---

## 2. Current XpuStream Architecture

### Files
- `src/runtime/feature/src/stream/stream_xpu.hpp` — XpuStream class (19 overrides)
- `src/runtime/feature/src/stream/stream_xpu.cc` — Implementation
- `src/runtime/feature/src/stream/stream_xpu_c.cc` — C-style functions for kernel launch
- `src/runtime/feature/src/task/task_submit/xpu/task_xpu.cc` — `XpuSendTask` implementation
- `src/runtime/feature/src/launch/xpu_aicpu_c.cc` — Kernel launch entry point

### Current Kernel Launch Path (XPU)
```
ApiImpl (XPU feature check)
    │
    ▼
xpu_aicpu_c.cc → XpuLaunchKernel()
    │
    ▼
XpuSendTask()  ← direct path, bypasses Engine::SubmitTask
    │
    ▼
halSqTaskSend()
```

### 19 XpuStream Overrides
```
Setup, TearDown                    — lifecycle (2)
AddTaskToList, StarsAddTaskToStream — task management (2)
StarsGetPublicTaskHead, DavidUpdatePublicQueue — queue mgmt (2)
IsExistCqe, CreateStreamTaskRes    — resource mgmt (2)
EnterFailureAbort, CheckContextStatus — error handling (2)
GetFinishedTaskIdBySqHead          — task tracking (1)
GetSynchronizeError, SynchronizeExecutedTask, Synchronize — sync (3)
ArgReleaseStmPool, ArgReleaseSingleTask — arg management (2)
GetArgPos (added in M3)            — arg pool tracking (1)
```

---

## 3. Unification Requirements

### Phase 1: Create XpuSubmitPipeline
- Extract from `XpuSendTask` similar to `DavidSubmitPipeline`
- Implement `BuildAndSend()` with XPU-specific SQE format
- Add to `CreateSubmitPipeline()` factory

### Phase 2: Route Through Engine::SubmitTask
- Modify `xpu_aicpu_c.cc` to call `Engine::SubmitTask` instead of `XpuSendTask`
- Update pipeline factory to return `XpuSubmitPipeline` for XPU platforms
- Test end-to-end on XPU hardware

### Phase 3: Cleanup
- Evaluate which XpuStream overrides can be removed
- Delete `XpuSendTask` callers (if routing successful)
- Update documentation

---

## 4. Blockers & Prerequisites

### Same Blockers as David
1. **SQE format compatibility** — Does XPU have its own SQE format?
2. **Hardware testing** — Need XPU hardware to validate
3. **Risk/reward** — Is dual-path causing pain?

### Additional XPU-Specific Questions
1. What is the XPU hardware roadmap? (Is it actively maintained?)
2. Are there XPU-specific timing/ordering requirements?
3. How many production deployments use XPU?

---

## 5. Decision: Part of Same Project

**XpuStream consolidation should be treated as a sub-milestone of Kernel Launch Path Consolidation, NOT a separate project.**

Rationale:
- Same architectural pattern (direct send bypassing pipeline)
- Same solution (create pipeline, route through Engine::SubmitTask)
- Same blockers (SQE format, hardware testing, risk assessment)
- Same re-entry criteria (pain from dual-path, or business mandate)

### Suggested Project Structure
```
Kernel Launch Path Consolidation (Master Project)
├── M1-M4: Stream Cleanup ✅ COMPLETE
├── David Path Unification ⏸️ DEFERRED
│   └── DavidSubmitPipeline exists, needs routing
├── XPU Path Unification ⏸️ PLANNED
│   └── XpuSubmitPipeline needed, then routing
└── DC Path: Already unified ✅
```

---

## 6. Re-Entry Criteria

Revisit XpuStream consolidation when:
- XPU dual-path causes maintenance problem
- XPU hardware team answers SQE format question
- Business requirement mandates single path
- David unification completes successfully (reduces risk)

---

## 7. Effort Estimate

| Phase | Effort | Risk |
|-------|--------|------|
| Create XpuSubmitPipeline | 1-2 days | Low |
| Route through Engine::SubmitTask | 2-3 days | Medium |
| Hardware testing | 1-2 days | High (needs hardware) |
| Cleanup & documentation | 1 day | Low |
| **Total** | **5-8 days** | **Medium-High** |

---

## 8. Recommendation

**DEFER XpuStream consolidation with same re-entry criteria as David.**

- Same pattern, same risks, same blockers
- M1-M4 cleanup provides foundation for future unification
- No active pain from dual-path architecture
- Document and revisit when conditions change
