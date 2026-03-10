# M2.5 Phase 2: DavidSendTask Deprecation Plan

**Date:** 2026-02-05  
**Author:** claude_coder (OpenClaw)

---

## Purpose

Document all DavidSendTask call sites in preparation for M3 elimination. Create a paper trail for the ~70 calls that will be redirected through the unified TaskSubmitPipeline.

---

## Decision: Documentation Over Compile-Time Warnings

The original plan was to add `[[deprecated]]` attributes. However:

1. **Build impact:** 70 call sites × multiple TUs = thousands of warnings, potentially breaking CI
2. **No new callers likely:** The codebase is stable; new David features use existing patterns
3. **M3 will delete, not deprecate:** We're not transitioning callers — we're deleting the routing overrides that create these calls

**Alternative approach:** Document all call sites now, delete routing overrides in M3, verify no orphaned calls remain.

---

## Call Site Inventory

**Total: 70 call sites across 16 files**

### By File (sorted by count)

| File | Calls | Category | M3 Disposition |
|------|-------|----------|----------------|
| `stream_c.cc` | 21 | Stream ops (CCU, CMO, debug, nop, etc.) | Redirect via ApiImpl → Pipeline |
| `model_c.cc` | 11 | Model execute, maintenance, AICPU | Redirect via ApiImpl → Pipeline |
| `cond_c.cc` | 5 | Conditional execution (switch, label) | Redirect via ApiImpl → Pipeline |
| `profiler_c.cc` | 4 | Profiling task submission | Redirect via ApiImpl → Pipeline |
| `memcpy_c.cc` | 4 | Async memcpy operations | Redirect via ApiImpl → Pipeline |
| `aix_c.cc` | 4 | **Kernel launch** (primary hot path) | Redirect via ApiImpl → Pipeline |
| `event_c.cc` | 4 | Event record/wait/sync/reset | Redirect via ApiImpl → Pipeline |
| `notify_c.cc` | 3 | Notify wait/record/reset | Redirect via ApiImpl → Pipeline |
| `dvpp_c.cc` | 3 | DVPP write/launch operations | Redirect via ApiImpl → Pipeline |
| `aicpu_c.cc` | 3 | AICPU kernel launch | Redirect via ApiImpl → Pipeline |
| `count_notify.cc` | 2 | Counting notify (David-only) | Keep as DavidSubmitPipeline path |
| `dqs_c.cc` | 2 | DQS operations | Redirect via ApiImpl → Pipeline |
| `david_submit_pipeline.cc` | 1 | Pipeline wrapper | **Expected** — this IS the pipeline |
| `stream_david.cc` | 1 | Internal stream op | May become dead after M3 |
| `fusion_c.cc` | 1 | Fusion kernel launch | Redirect via ApiImpl → Pipeline |
| `device_error_proc_c.cc` | 1 | Error recovery | May keep as special case |

---

### By Feature Category

#### Category A: Kernel Launch (Hot Path) — 8 calls
**Files:** `aix_c.cc` (4), `aicpu_c.cc` (3), `fusion_c.cc` (1)

These are the PRIMARY reason M3 exists. Today:
```
rtKernelLaunch() → ApiImplDavid::KernelLaunch() → aix_c.cc → DavidSendTask()
```

After M3:
```
rtKernelLaunch() → ApiImpl::KernelLaunch() → Context → Engine → DavidSubmitPipeline
```

**Risk:** Highest. This is the kernel launch hot path. Need latency benchmarks.

#### Category B: Memory Operations — 4 calls
**Files:** `memcpy_c.cc` (4)

Async memcpy currently routed through DavidSendTask. M3 redirects to pipeline.

**Risk:** Medium. High-frequency path but less latency-sensitive than kernel launch.

#### Category C: Synchronization — 7 calls
**Files:** `event_c.cc` (4), `notify_c.cc` (3)

Event and notify operations. M3 redirects to pipeline.

**Risk:** Low-Medium. Less frequent than launch/memcpy.

#### Category D: Stream Operations — 22 calls
**Files:** `stream_c.cc` (21), `stream_david.cc` (1)

CCU launch, CMO, debug register, nop, timeout set, write value, etc. Misc stream utilities.

**Risk:** Low. Infrequent operations.

#### Category E: Model Operations — 11 calls
**Files:** `model_c.cc` (11)

Model execute, maintenance tasks, AICPU dispatch.

**Risk:** Medium. Model execution is frequent but not as hot as raw kernel launch.

#### Category F: Control Flow — 5 calls
**Files:** `cond_c.cc` (5)

Stream switch, label, conditional execution.

**Risk:** Low. Relatively infrequent.

#### Category G: Specialized — 8 calls
**Files:** `profiler_c.cc` (4), `dvpp_c.cc` (3), `device_error_proc_c.cc` (1)

Profiling, DVPP, error recovery. Special-purpose paths.

**Risk:** Low. Infrequent, non-critical paths.

#### Category H: David-Only Features — 3 calls
**Files:** `count_notify.cc` (2), `dqs_c.cc` (1 of 2)

These may remain as David-specific paths through `DavidSubmitPipeline`.

**Risk:** None. Intentionally kept as David-specific.

#### Category I: Pipeline Internal — 1 call
**Files:** `david_submit_pipeline.cc` (1)

This is the pipeline calling DavidSendTask — expected and correct.

**Risk:** None. This is the M3 target implementation.

---

## M3 Execution Strategy

### Phase 3B: Build DavidSubmitPipeline

The pipeline already exists (`david_submit_pipeline.cc`) and calls `DavidSendTask()`. M3 Phase 3B extends it to construct David SQE internally, making `DavidSendTask()` a thin wrapper.

### Phase 3C: Delete ApiImplDavid Routing Overrides

When `ApiImplDavid::KernelLaunch()` is deleted, calls fall through to base `ApiImpl::KernelLaunch()` → Context → Engine → `DavidSubmitPipeline`. The 70 `_c.cc` call sites become unreachable.

### Phase 3D: Dead Code Removal

After M3 stabilizes, scan for orphaned calls. The 70 call sites should be:
- **Dead** — unreachable because ApiImplDavid routing is gone
- **Pipeline-internal** — `david_submit_pipeline.cc` still calls `DavidSendTask()` (or its internals)
- **David-only features** — `count_notify.cc`, some DQS ops

---

## Verification Checklist

After M3 Phase 3C, run:

```bash
# Should return only pipeline-internal and David-only calls
grep -rn "= DavidSendTask" --include="*.cc" | grep -v test
```

Expected remaining calls:
- `david_submit_pipeline.cc` — pipeline implementation (1)
- `count_notify.cc` — David-only feature (2)
- Possibly `dqs_c.cc` — David-only DQS (2)

All `_c.cc` files (aix_c.cc, memcpy_c.cc, event_c.cc, etc.) should have ZERO calls after M3.

---

## Summary

| Metric | Current | After M3 |
|--------|---------|----------|
| DavidSendTask call sites | 70 | ~5 (pipeline + David-only) |
| Routing `_c.cc` files with calls | 15 | 0 |
| ApiImplDavid overrides | 55+ | ~15 |
| Kernel launch paths | 2 (Stars + David bypass) | 1 (unified pipeline) |

**No compile-time deprecation needed.** M3 will make these calls unreachable by deleting the routing overrides that create them.
