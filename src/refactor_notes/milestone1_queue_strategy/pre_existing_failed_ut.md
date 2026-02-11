# Pre-Existing Failed/Hanging Unit Tests

## Purpose

This document records all pre-existing test failures, hangs, and segfaults discovered during the baseline check **BEFORE** any refactoring begins. These issues are NOT caused by our changes and should NOT be fixed as part of this milestone.

**Date**: 2026-02-05
**Repo**: `/home/administrator/runtime_02052026`
**Baseline Commit**: `7c23f03` (master, pre-refactoring)

## Test Execution Parameters

- **Build**: `cmake --build . --target <target> -j8` (per-target builds, full `bash tests/build_ut.sh -u` fails due to pre-existing build errors in slog/msprof modules)
- **Timeout per test binary**: 120 seconds
- **LD_PRELOAD**: Unset (build_ut.sh injects ASan preload that causes failures in some C binaries)

## Build Failures (Pre-Existing)

These UT modules fail to build and are unrelated to our refactoring:

| Module | Target | Error | Notes |
|--------|--------|-------|-------|
| slog | `slog_ut` | `boost/typeof/typeof.hpp: No such file or directory` | mockcpp boost include path not configured for UT targets |
| msprof | `msprof_ut` | `'string' is not a member of 'std'` in drv_stub.cpp | Missing `#include <string>` |
| atrace | `atrace_ut` | Same boost error as slog | Same root cause |
| adump | `adump_base_utest` | Build error | Dependency issue |

## Baseline Run Results

### Summary

| Category | Count |
|----------|-------|
| Total test binaries built | 40 |
| Runtime UT binaries | 22 |
| Runtime binaries that PASS cleanly | 14 |
| Runtime binaries that are FLAKY | 3 |
| Runtime binaries that TIMEOUT (>120s) | 2 |
| Runtime binaries that CRASH (segfault) | 2 |
| Runtime binaries with test failures | 1 |
| Non-runtime UT binaries built | 21 |
| Non-runtime binaries with ASan/launch errors | 4 |
| Total individual tests passed (all modules) | 3,470+ |

### Runtime UT Results (Primary Baseline)

These are the tests that matter for our refactoring:

| Binary | Status | Passed | Failed | Total | Notes |
|--------|--------|--------|--------|-------|-------|
| `runtime_camodel_utest_v200` | PASS | 1 | 0 | 1 | |
| `runtime_utest` | **TIMEOUT** | 9* | 0 | 873 | Hangs during `StreamTest.stream_tearDown_fail` |
| `runtime_utest_api` | PASS | 346 | 0 | 346 | |
| `runtime_utest_api_ext_others` | PASS | 47 | 0 | 47 | |
| `runtime_utest_api_normal` | **FLAKY TIMEOUT** | 76-80 | 0 | 80 | Sometimes hangs at `EngineTestWithDisableThread`; sometimes passes 80/80 |
| `runtime_utest_api_others` | **FLAKY** | 343-344 | 0-1 | 344 | `ApiEventNotifyTest.rtsEventTest` fails ~2/3 runs |
| `runtime_utest_camodel` | **FAIL** | 83 | 1 | 84 | Failed: `DeviceTest.Eventid_FreeEventIdFromDrv` |
| `runtime_utest_dfx` | PASS | 31 | 0 | 31 | |
| `runtime_utest_engine` | PASS | 101 | 0 | 101 | |
| `runtime_utest_model` | PASS | 66 | 0 | 66 | |
| `runtime_utest_task_normal` | PASS | 119 | 0 | 119 | |
| `runtime_utest_task_v201` | PASS | 42 | 0 | 42 | |
| `runtime_utest_tiny_stub` | PASS | 20 | 0 | 20 | |
| `runtime_utest_api_david` | PASS | 329 | 0 | 329 | |
| `runtime_utest_task_david` | **CRASH** | 131* | 0 | 211 | Segfault during `DavidStreamTest.ResClear_02` |
| `runtime_utest_xpu` | PASS | 140 | 0 | 140 | |
| `runtime_utest_adc` | PASS | 8 | 0 | 8 | |
| `runtime_utest_cloud` | PASS | 3 | 0 | 3 | |
| `runtime_utest_dc` | PASS | 15 | 0 | 15 | |
| `runtime_utest_mini_v3` | PASS | 5 | 0 | 5 | |
| `runtime_utest_api_910B` | **TIMEOUT** | 0* | 0 | 1205 | Hangs at startup, 0 output |
| `runtime_utest_task_910B` | PASS | 479 | 0 | 479 | |

\* Tests that passed before timeout/crash

### Non-Runtime UT Results

| Binary | Status | Passed | Notes |
|--------|--------|--------|-------|
| `ascendcl_c_utest` | LAUNCH_FAIL | 0 | ASan LD_PRELOAD conflict |
| `ascendcl_cpp_utest` | LAUNCH_FAIL | 0 | ASan LD_PRELOAD conflict |
| `c_base_utest` | **CRASH** | 8* | Segfault in `UtestVectorTest.NewVector_mmMalloc_Abnormal` (95 total) |
| `c_feature_linux_utest` | LAUNCH_FAIL | 0 | ASan LD_PRELOAD conflict |
| `c_feature_liteos_utest` | LAUNCH_FAIL | 0 | ASan LD_PRELOAD conflict |
| `platform_utest` | PASS | 15 | |
| `platform_stub_ut` | PASS | 5 | |
| `queue_schedule_ut` | PASS | 675 | |
| `tsd_client_utest` | **CRASH** | 54* | Segfault after 54 tests |
| `aicpu_custom_schedule_utest` | **CRASH** | 34* | Segfault |
| `aicpu_custom_schedule_utest_dc` | PASS | 8 | |
| `aicpu_custom_schedule_utest_open` | PASS | 3 | |
| `aicpu_kernel_utest` | PASS | 4 | |
| `aicpu_processer_utest` | PASS | 86 | |
| `aicpu_prof_llt_ut` | PASS | 39 | |
| `aicpu_aicpuschedule_utest` | **CRASH** | 61* | Segfault |
| `aicpu_aicpuschedule_utest_host_cpu` | PASS | 8 | |
| `aicpu_aicpuschedule_utest_open` | PASS | 3 | |
| `aicpu_thread_datadump_utest` | **CRASH** | 1* | Segfault |
| `aicpu_sharder_utest` | PASS | 77 | |
| `toolchain_log_slogd_ut` | PASS | 0 | Stub binary, 0 tests |

### Detailed Failure Analysis

#### 1. `runtime_utest` — TIMEOUT at 120s

- **873 total tests**, only 9 pass before timeout
- **Hang point**: `StreamTest.stream_tearDown_fail` — test starts but never completes
- **Root cause**: CloudV2StarsEngineTest teardown issue (documented in .claude/CLAUDE)
- **Impact on refactoring**: None — stream teardown is not part of queue strategy

#### 2. `runtime_utest_api_normal` — TIMEOUT at 120s

- **80 total tests**, 76 pass before timeout
- **Hang point**: `EngineTestWithDisableThread.test_not_same_taskid_branch_starsengine`
- **Root cause**: Thread synchronization issue in engine test
- **Impact on refactoring**: None — engine threading not part of queue strategy

#### 3. `runtime_utest_task_david` — SEGFAULT (exit=139)

- **211 total tests**, 131 pass before crash
- **Crash point**: `DavidStreamTest.ResClear_02`
- **Last log**: `TaskReclaimByStream: GetDrvSqHead failed, retCode=0x7020010`
- **Impact on refactoring**: **RELEVANT** — this binary tests David stream queue behavior. The crash is in ResClear, not in queue enqueue/dequeue, but this binary contains tests we need for regression checking.

#### 4. `runtime_utest_camodel` — 1 test failure

- **84 total tests**, 83 pass, 1 fails
- **Failed test**: `DeviceTest.Eventid_FreeEventIdFromDrv`
- **Impact on refactoring**: None — device event ID management unrelated to queue strategy

#### 5. `runtime_utest_api_others` — FLAKY (1 test)

- **344 total tests**, 343-344 pass depending on run
- **Flaky test**: `ApiEventNotifyTest.rtsEventTest` — fails ~2/3 runs
- **Impact on refactoring**: None — event notification API unrelated to queue strategy
- **Regression check**: Accept 343 or 344 passed; only investigate if other tests fail

#### 6. `runtime_utest_engine` — FLAKY CRASH (exit=139)

- **101 total tests**, passes most runs but intermittently crashes or times out
- **Crash point**: `EngineTest.engine_report_last_error1` (crash during test, not teardown)
- **Frequency**: ~1 in 3 runs
- **Impact on refactoring**: Low — engine tests don't exercise queue strategy. If this binary crashes during regression, re-run to confirm.

#### 7. `c_base_utest` — SEGFAULT (exit=139)

- **95 total tests**, 8 pass before crash
- **Crash point**: `UtestVectorTest.NewVector_mmMalloc_Abnormal`
- **Impact on refactoring**: None — C runtime base library, unrelated

## Key Runtime Baseline Numbers for Regression Checking

During refactoring, the following binaries MUST maintain identical results:

| Binary | Expected Result |
|--------|----------------|
| `runtime_utest_api` | 346 passed, 0 failed |
| `runtime_utest_api_ext_others` | 47 passed, 0 failed |
| `runtime_utest_api_others` | 343-344 passed, 0-1 failed (FLAKY: `ApiEventNotifyTest.rtsEventTest` fails ~2/3 runs) |
| `runtime_utest_dfx` | 31 passed, 0 failed |
| `runtime_utest_engine` | 101 passed, 0 failed (FLAKY: may crash ~1/3 runs, re-run to confirm) |
| `runtime_utest_model` | 66 passed, 0 failed |
| `runtime_utest_task_normal` | 119 passed, 0 failed |
| `runtime_utest_task_v201` | 42 passed, 0 failed |
| `runtime_utest_tiny_stub` | 20 passed, 0 failed |
| `runtime_utest_api_david` | 329 passed, 0 failed |
| `runtime_utest_xpu` | 140 passed, 0 failed |
| `runtime_utest_adc` | 8 passed, 0 failed |
| `runtime_utest_cloud` | 3 passed, 0 failed |
| `runtime_utest_dc` | 15 passed, 0 failed |
| `runtime_utest_mini_v3` | 5 passed, 0 failed |
| `runtime_camodel_utest_v200` | 1 passed, 0 failed |
| `runtime_utest_task_910B` | 479 passed, 0 failed |
| **Subtotal** | **2,096 passed, 0 failed** |

Plus for binaries with pre-existing issues:
- `runtime_utest_api_others`: 343-344 pass (FLAKY: `ApiEventNotifyTest.rtsEventTest` fails ~2/3 runs)
- `runtime_utest_engine`: 101 pass when stable (FLAKY: crashes ~1/3 runs, re-run to confirm)
- `runtime_utest_api_normal`: 76-80 pass (FLAKY TIMEOUT: sometimes hangs, sometimes passes all 80)
- `runtime_utest`: At least 9 tests pass before timeout (hangs at startup)
- `runtime_utest_api_910B`: TIMEOUT at startup (0/1205 pass, hangs with no output)
- `runtime_utest_task_david`: At least 131 tests pass before crash (same crash point)
- `runtime_utest_camodel`: 83 pass, 1 fail (same failed test)

## Verification Command

```bash
# Quick regression check (clean binaries only, ~30s):
cd /home/administrator/runtime_02052026/build
for bin in runtime_utest_api runtime_utest_api_ext_others runtime_utest_api_others \
           runtime_utest_dfx runtime_utest_engine runtime_utest_model \
           runtime_utest_task_normal runtime_utest_task_v201 runtime_utest_tiny_stub \
           runtime_utest_api_david runtime_utest_xpu runtime_utest_adc \
           runtime_utest_cloud runtime_utest_dc runtime_utest_mini_v3 \
           runtime_camodel_utest_v200 runtime_utest_task_910B; do
    FULL=$(find tests/ut -name "$bin" -type f -executable)
    timeout 120 "$FULL" 2>&1 | tail -3
done

# Expected: 2,096 passed, 0 failed across 17 binaries
# Note: runtime_utest_engine is flaky (~1/3 crash), re-run if it fails
# Note: runtime_utest_api_others is flaky (1 test fails ~2/3 runs)
```
