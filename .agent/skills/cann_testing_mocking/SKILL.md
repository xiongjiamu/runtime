---
name: CANN Testing & Mocking Strategy
description: Guidelines for writing robust, isolated unit tests using GoogleTest and Mockcpp, preventing common pitfalls like brittle mocks and linkage errors. Updated with practical lessons from refactoring.
---

# CANN Testing & Mocking Protocol

Testing in the CANN Runtime requires navigating a complex environment of drivers, hardware dependencies, and legacy code. Follow these guidelines to write stable tests.

## 1. Test Framework Stack
*   **Unit Tests**: `GTest` (GoogleTest 1.14+) is the standard.
*   **Mocking**: `mockcpp` is used for C++ mocking.
    *   *Warning*: `mockcpp` is sensitive to ABI changes. Avoid mocking complex STL types if possible.
*   **Sanitizers**: ASAN, UBSAN, and LSAN are available for memory/UB/leak detection.
*   **Coverage**: GCOV/LCOV for code coverage reports.

## 2. Build & Run Commands

```bash
# Build and run a specific module
bash tests/build_ut.sh -u <module>

# Build and run with coverage
bash tests/build_ut.sh -u <module> -c

# Build and run a specific target
bash tests/build_ut.sh -u <module> -t <target>

# Build and run ALL tests
bash tests/build_ut.sh -u

# Clean (use when incremental build has issues)
rm -rf build_ut/ output/ build/
```

### Module Keys and Targets

| Module Key | Test Directory | Aggregate Target | Example Targets |
|-----------|---------------|-----------------|-----------------|
| `acl` | tests/ut/acl/ | `ascendcl_utest` | `ascendcl_cpp_utest`, `ascendcl_c_utest` |
| `runtime` | tests/ut/runtime/runtime/ | `runtime_ut` | `runtime_utest_task_910B`, `runtime_utest_api`, `runtime_utest_model` |
| `platform` | tests/ut/platform/ut/ | `platform_ut` | `platform_utest`, `platform_stub_ut` |
| `qs` | tests/ut/queue_schedule/ | `queue_schedule_ut` | `queue_schedule_ut` |
| `aicpusd` | tests/ut/aicpu_sched/ | `aicpu_sched_ut` | `aicpu_aicpuschedule_utest`, `aicpu_kernel_utest` |
| `slog` | tests/ut/slog/ | `slog_ut` | `log_slogd_utest`, `log_common_utest` |
| `atrace` | tests/ut/atrace/ | `atrace_ut` | `awatchdog_utest` |
| `msprof` | tests/ut/msprof/ | `msprof_ut` | `prof_api_utest`, `device_utest`, `msprofiler_utest` |
| `adump` | tests/ut/adump/ | `adump_ut` | `adx_hdc_dump_utest`, `adx_soc_dump_utest` |
| `tsd` | tests/ut/tsd/ | `tsd_ut` | `tsd_client_utest` |
| `error_manager` | tests/ut/error_manager/ | `ut_error_manager` | `ut_error_manager` |

### Test Count Verification
When counting tests from XML reports, always use first-match-only per file:
```bash
# CORRECT:
for xml in output/report/ut/*.xml; do
  grep -m1 -o 'tests="[0-9]*"' "$xml" | grep -o '[0-9]*'
done | paste -sd+ | bc

# WRONG (double-counts nested <testsuite> elements):
grep -r 'tests=' output/report/ut/ | ...
```
Current baseline: **6,895 tests, 0 failures, 69 binaries**.

## 3. Mocking Best Practices (`mockcpp`)
*   **Lifecycle Management**:
    *   **Always** call `GlobalMockObject::verify()` in `TearDown()`.
    *   **Always** clear mocks in `TearDown()` or `SetUp()` to prevent state leakage between tests.
*   **What to Mock**:
    *   Mock **External Dependencies** (Driver, HAL, MMPA calls).
    *   **Do Not Mock** internal logic of the class under test (White-box testing is fragile).
*   **Example Pattern**:
    ```cpp
    void TearDown() {
        GlobalMockObject::verify(); // Critical: Verifies expectations
        MOCKER(hal_function).stubs().will(returnValue(0)); // Reset or clear
    }
    ```
*   **Renaming Methods**: When renaming production methods, search for `MOCKER_CPP(&ClassName::MethodName)` across ALL test files. A single method rename (e.g., `StarsWaitForTask` → `StarsWaitForCompletion`) can require updates in 40+ test locations spread across multiple platform-specific test files.

## 4. Dealing with Private Members
*   **Avoid** `#define private public`. It produces undefined behavior and breaks with different compiler versions/flags.
*   **Better Approach**:
    *   Refactor the code to be testable (Dependency Injection).
    *   Use a "Test Peer" or `friend` class only if absolutely necessary.
    *   Test public side-effects (State changes, Return values) instead of internal variables.
*   **Note**: Some test CMakeLists use `-fno-access-control` and `-fpermissive` — these are legacy patterns, avoid adding new tests that rely on them.
*   **When Refactoring**: If you move a private member to a composed sub-object, tests using `-fno-access-control` will need path updates (e.g., `stream->timelineOffset_` → `stream->timeline_.timelineOffset_`). Search for the member name in test files before moving it.

## 5. Stubbing & Linking (`stub/` directory)
*   **The "Undefined Symbol" Problem**:
    *   If you add a call to a new driver function, your UT will fail to link.
    *   **Fix**: Add a stub implementation in `tests/ut/<module>/stub/` or `tests/depends/`.
*   **Shared Stubs** (in `tests/depends/`):
    *   `ge_stub` — Graph Engine stubs
    *   `slog_stub` — Logging stubs
    *   `mmpa_stub` — MMPA platform abstraction stubs
    *   `runtime_stub` — Runtime stubs
    *   `tdt_stub` — Tensor Data Transfer stubs
    *   `profiling_stub` — Profiling stubs
    *   `toolchain_stub` — Toolchain stubs
*   **Stub Rules**:
    *   Stubs should be minimal.
    *   Prefer weak symbols or separable compilation to allow tests to override them if needed.

## 6. Test Isolation (Golden Rule)
*   **Single Process**: Most UTs run in a single process.
*   **Global State**: `Stream`, `Context`, and `Device` managers often have static global state.
    *   **Action**: Explicitly Reset/Finalize these managers in `TearDown()` to ensure a clean slate for the next test.
*   **Blacklists**: Runtime tests use `ut_runtime_black_list.txt` for excluding known-flaky tests.

## 7. Test File Organization

Standard test module layout:
```
tests/ut/<module>/
├── CMakeLists.txt         # Module-level build config
├── ut/                    # Unit tests
│   ├── CMakeLists.txt
│   ├── testcase/          # Test case files (.cc, .cpp)
│   ├── test/              # Test implementations
│   ├── stub/              # Module-specific stubs
│   ├── proto/             # Protobuf definitions (if needed)
│   └── main_ut.cc         # Test entry point
├── st/                    # System tests (often disabled)
├── depends/               # Module-local dependencies
└── stub/                  # Shared module stubs
```

### Platform-Specific Test Directories
Runtime tests are organized by platform under `tests/ut/runtime/runtime/test/platform/`:
- `910B/` — 910B (Stars) platform tests
- `910_95/` — 910_95 (David) platform tests
- `others/` — Other/common platform tests

**Critical**: 910B has its own `CMakeLists.txt` with a separate `runtimeut_common_src_stream_list`. When adding stream source files, update BOTH the root and 910B CMakeLists.

## 8. Common Compile Definitions for Tests
```cmake
google=ascend_private       # Protobuf namespace renaming
_GLIBCXX_USE_CXX11_ABI=0   # ABI compatibility
CFG_BUILD_DEBUG             # Debug mode marker
_OPEN_SOURCE_LLT_          # Open source LLT marker
RUN_TEST                    # Test execution flag
```

## 9. Adding a New Test

1. Create test file in `tests/ut/<module>/ut/testcase/` or similar
2. Add source to the appropriate CMakeLists.txt target
3. Add any needed stubs in `tests/ut/<module>/stub/` or `tests/depends/`
4. Build: `bash tests/build_ut.sh -u <module> -t <target>`
5. Verify: Check XML report in `output/report/ut/`
6. Full regression: `bash tests/build_ut.sh -u`

## 10. Known Pre-Existing Issues (Do Not Fix)
*   `runtime_utest` binary times out at 120s during teardown — CloudV2StarsEngineTest hangs
*   `runtime_utest_task_david` (910_95) hangs on process exit after all tests pass
*   `runtime_utest_task_v201` has ProfStop linker error
*   `acl_rt_impl` has JsonParser linker errors — different module's issue
*   Some binaries report 0 tests (driver_utest, toolchain_log_slogd_ut) — stubs, not real tests
*   ASAN teardown crashes in ~7 binaries (ABI mismatch in static destruction)
