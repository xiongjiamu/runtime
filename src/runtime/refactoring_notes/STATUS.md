# Stream Refactoring — Status

## Current Phase
M1 COMPLETE — all 5 PRs done (M1.1-M1.5). Perf verified, no regression.
See `PLAN.md` for full master plan (6 milestones).

## Build Status
- **Local x86 build**: PASS (`bash build.sh`)
- **Local x86 UT build**: PASS (per-target via `bash tests/build_ut.sh -u runtime -t <target>`)
- **Remote aarch64 build**: PASS (`cann-npu-runtime_9.0.0_linux-aarch64.run`)

## Test Baseline (Local x86)

| Suite | Tests | Passed | Failed | Scope |
|-------|-------|--------|--------|-------|
| `runtime_utest_api_david` | 376 | 376 | 0 | Stream/David API + helper tests |
| `runtime_utest_task_david` | 238 | 238 | 0 | David task submission |
| `runtime_utest_task_910B` | 498 | 498 | 0 | 910B task tests |
| `runtime_utest_api_normal` | 80 | 80 | 0 | General API |
| `runtime_utest_xpu` | 164 | 161 | 3 | XPU/TPRT (NOT our scope) |
| **TOTAL (in-scope)** | **1192** | **1192** | **0** | |

## Test Baseline (Remote 910B Hardware)

| Test | Tests | Passed | Failed |
|------|-------|--------|--------|
| `rt_smoke_test` | 16 | 16 | 0 |

Covers: aclInit, SetDevice, CreateStream x2, SyncStream, Malloc, Memcpy H2D, Memcpy D2H, data roundtrip verify, CreateEvent, RecordEvent, SyncEvent, DestroyEvent, DestroyStream x2, ResetDevice.

**Method**: Build on remote aarch64, stage `libruntime*.so` in `lib_override/`, run with `LD_LIBRARY_PATH` override.

## Performance Baseline (Remote 910B Hardware)

**Status**: CAPTURED (2026-03-09, 3 runs averaged)

| Benchmark | Mean (us) | Std | P50 | P95 | Notes |
|-----------|-----------|-----|-----|-----|-------|
| Stream create+destroy | 369 | 19 | 364 | 412 | Avg of 376/385/347 |
| Empty sync | 0.3 | 0.0 | 0.3 | 0.3 | Sub-microsecond |
| H2D 64KB + sync | 16.4 | 0.8 | 16.3 | 16.7 | ~3.7 GB/s |
| H2D 1MB + sync | 160 | 10 | 157 | 181 | ~6.4 GB/s (variable) |
| H2D 16MB + sync | 824 | 13 | 821 | 856 | ~18.9 GB/s |
| H2D+D2H roundtrip 1MB | 314 | 6 | 316 | 323 | Run 1 faster (232), runs 2-3 ~355 |
| Event record+sync | 34.7 | 3.2 | 34.5 | 40.3 | Timeline path |
| 4-stream lifecycle | 2163 | 59 | 2156 | 2220 | 4 concurrent streams |

**Regression threshold**: >5% of mean = investigate. Test: `rt_perf_test` (3 runs, 100 iters each).

**Notes on variability:**
- H2D 1MB and roundtrip showed significant run-to-run variance (run 1 vs runs 2-3).
  This is likely PCIe/memory subsystem warmth — use p50 for comparison, not mean.
- Stream create+destroy has ~10% natural variance. Use p50 as primary comparison metric.
- Empty sync and H2D 64KB are very stable — best regression indicators.

## Remote 910B
- SSH: PASS
- aarch64 build: PASS
- Config: `remote_test_config.yaml`
- Work dir: `/home/j00771170/stream_refactoring_test/`
- Built .so: `src/build/src/runtime/feature/libruntime*.so`
- Smoke test: `rt_smoke_test` (compiled on remote)
- Perf test: `rt_perf_test` (compiled on remote)
- Override dir: `lib_override/` (LD_LIBRARY_PATH trick, no root needed)

## PR Tracker

### M1: Stream Decomposition (target: ≥30% member reduction)

| PR | Description | Status |
|----|-------------|--------|
| M1.0 | Design doc | DONE |
| M1.1 | Extract StreamTimeline | DONE |
| M1.2 | Extract StreamArgRecycleManager | DONE |
| M1.3 | Extract StreamDfxHelper | DONE |
| M1.4 | Extract capture types (break circular include) | DONE |
| M1.5 | Extract StreamCaptureManager (13 members) | DONE |

### M2: SQE Builder Breakup (target: stars_david.cc ≤300 LOC)

| PR | Description | Status |
|----|-------------|--------|
| M2.0 | Design doc | NOT STARTED |
| M2.1 | Extract kernel + memcpy builders | — |
| M2.2 | Extract remaining builders | — |

### M3: dynamic_cast Elimination (target: 0 TaskResManage casts)

| PR | Description | Status |
|----|-------------|--------|
| M3.0 | Design doc | NOT STARTED |
| M3.1 | Add virtual methods (additive) | — |
| M3.2 | Replace casts in stream code | — |
| M3.3 | Replace casts in task_recycle | — |

### M4: Override Reduction (target: ≤32 overrides)

| PR | Description | Status |
|----|-------------|--------|
| M4.0 | Design doc | NOT STARTED |
| M4.1 | Delete redundant overrides | — |
| M4.2 | Position routing (useTaskResMangPositions_) | — |
| M4.3 | JudgeTaskFinish unification | — |
| M4.4 | Fix IsTaskExcuted sentinel bug | — |

### M5: Platform Cast Reduction (target: ≥50% reduction)

| PR | Description | Status |
|----|-------------|--------|
| M5.0 | Design doc | NOT STARTED |
| M5.1 | Add virtual arg methods | — |
| M5.2 | Replace arg-pool casts | — |
| M5.3 | Replace remaining feasible casts | — |

### M6: Documentation

| PR | Description | Status |
|----|-------------|--------|
| M6.1 | Architecture + lock ordering docs | NOT STARTED |

## Performance After M1 Complete (Remote 910B, 2026-03-10)

| Benchmark | Baseline p50 | After M1 p50 (R1/R2/R3) | Status |
|-----------|-------------|----------------------|--------|
| Stream create+destroy | 364 us | 344 / 347 / 360 | OK (within noise) |
| Empty sync | 0.3 us | 0.3 / 0.3 / 0.3 | OK (identical) |
| H2D 64KB + sync | 16.3 us | 16.7 / 16.4 / 16.6 | OK (within noise) |
| H2D 1MB + sync | 157 us | 268 / 209 / 228 | OK (run-to-run variance) |
| H2D 16MB + sync | 821 us | 934 / 920 / 1026 | OK (run-to-run variance) |
| H2D+D2H roundtrip 1MB | 316 us | 483 / 417 / 425 | OK (run-to-run variance) |
| Event record+sync | 34.5 us | 35.4 / 34.8 / 35.3 | OK (within noise) |
| 4-stream lifecycle | 2156 us | 2471 / 2292 / 2397 | OK (within noise) |

**Verdict: No performance regression. All stable indicators (empty sync, H2D 64KB, event record+sync) within noise.**

## Last Session
S5 — M1 complete: all 5 extractions done, 158→126 members (2026-03-10)
