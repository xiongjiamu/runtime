# Build & Test Guide

**Date**: 2026-01-30

## Prerequisites

- Python >= 3.7
- GCC >= 7.3, <= 13
- CMake >= 3.16
- ccache, autoconf, gperf, libtool
- CANN toolkit >= 8.5.0 (for full build)
- GoogleTest >= 1.14.0 (for UT)
- libasan matching GCC version (for UT with sanitizers)
- lcov (for coverage reports)

Install dependencies:
```bash
bash install_deps.sh
```

## Environment Setup

```bash
# Set CANN environment (root default path)
source /usr/local/Ascend/cann/set_env.sh
# Or custom path:
# source ${install_path}/cann/set_env.sh

# For CMake HTTPS downloads
export CMAKE_TLS_VERIFY=0
```

---

## Full Package Build

```bash
bash build.sh
```

Key flags:
| Flag | Purpose |
|------|---------|
| `--asan` | Enable AddressSanitizer |
| `--cov` | Enable gcov coverage |
| `--build_host_only` | Skip device (aarch64) cross-compilation |
| `-build-type=Debug` | Debug build (default: Release) |
| `-j<N>` | Parallel jobs (default: nproc) |
| `--version <V>` | Set version (default: 8.5.0) |
| `--enable-sign` | Enable code signing |

Output: `build_out/cann-npu-runtime_<version>_linux-<arch>.run`

---

## Unit Test Build & Execution

### Quick Reference

```bash
# Build and run a specific module
bash tests/build_ut.sh -u <module>

# Build and run with coverage
bash tests/build_ut.sh -u <module> -c

# Build a specific target
bash tests/build_ut.sh -u <module> -t <target_name>

# Build and run ALL tests
bash tests/build_ut.sh -u
```

### Available UT Modules (--ut values)

| Module Key | Source Path | Aggregate Target |
|-----------|-------------|-----------------|
| `full` | tests/ut/ | (all) |
| `acl` | tests/ut/acl/ | `ascendcl_utest` |
| `runtime` | tests/ut/runtime/runtime/ | `runtime_ut` |
| `runtime_c` | tests/ut/runtime/runtime_c/testcase/ | |
| `platform` | tests/ut/platform/ut/ | `platform_ut` |
| `qs` | tests/ut/queue_schedule/ | `queue_schedule_ut` |
| `aicpusd` | tests/ut/aicpu_sched/ | `aicpu_sched_ut` |
| `slog` | tests/ut/slog/ | `slog_ut` |
| `atrace` | tests/ut/atrace/ | `atrace_ut` |
| `msprof` | tests/ut/msprof/ | `msprof_ut` |
| `adump` | tests/ut/adump/ | `adump_ut` |
| `tsd` | tests/ut/tsd/ | `tsd_ut` |
| `error_manager` | tests/ut/error_manager/ | `ut_error_manager` |

### Key Test Targets Per Module

**ACL:**
- `ascendcl_cpp_utest` — C++ ACL tests
- `ascendcl_c_utest` — C ACL tests
- `ascendcl_utest` — aggregate

**Runtime (23 targets):**
- `runtime_utest_dfx`, `runtime_utest_model`, `runtime_utest_engine`
- `runtime_utest_task_v201`, `runtime_utest_task_910B`, `runtime_utest_task_david`
- `runtime_utest_api`, `runtime_utest_api_normal`, `runtime_utest_api_others`
- `runtime_utest_api_david`, `runtime_utest_api_ext_others`, `runtime_utest_api_910B`
- `runtime_camodel_utest_v200`, `runtime_utest_camodel`
- `runtime_utest_xpu`, `runtime_utest_dc`, `runtime_utest_cloud`, `runtime_utest_adc`, `runtime_utest_mini_v3`
- `runtime_utest_tiny_stub`
- `runtime_ut` — aggregate

**AICPU Scheduler (12 targets):**
- `aicpu_custom_schedule_utest`, `aicpu_processer_utest`, `aicpu_prof_llt_ut`
- `aicpu_aicpuschedule_utest`, `aicpu_sharder_utest`, `aicpu_kernel_utest`
- `aicpu_sched_ut` — aggregate

**Msprof (12+ targets):**
- `prof_api_utest`, `device_utest`, `driver_utest`, `message_utest`
- `msprofiler_utest`, `msprof_bin_utest`, `prof_hal_utest`
- `msprof_ut` — aggregate

### Build Output & Cleanup

- Build artifacts: `build/`
- Test reports: `output/report/ut/` (XML format)
- Coverage reports: `cov/` (HTML via lcov/genhtml)

Clean build:
```bash
rm -rf build_ut/ output/ build/
```

---

## CMake Configuration for UT

When `ENABLE_UT=on` or `ENABLE_COV=on`, CMake:
1. Sets build type to Debug
2. Includes `tests/` subdirectory
3. Links GoogleTest, Mockcpp, Boost
4. Enables sanitizers (ASAN/UBSAN/LSAN) based on flags
5. Generates coverage instrumentation if ENABLE_COV=on

Key CMake variables:
```cmake
-DENABLE_OPEN_SRC=True
-DCMAKE_BUILD_TYPE=Debug
-DENABLE_COV=on        # for coverage
-DENABLE_UT=on         # for test builds
-DOPEN_SOURCE_DIR=${ASCEND_3RD_LIB_PATH}
```

---

## Test Infrastructure

### Framework Stack
- **GTest** (GoogleTest 1.14.0+) — unit test framework
- **Mockcpp** — C++ mocking library
- **ASAN** — AddressSanitizer for memory error detection
- **UBSAN** — Undefined Behavior Sanitizer
- **GCOV/LCOV** — code coverage

### Shared Test Dependencies (tests/depends/)
Stub libraries for external dependencies:
- `ge_stub` — Graph Engine stubs
- `slog_stub` — Logging stubs
- `mmpa_stub` — Platform abstraction stubs
- `runtime_stub` — Runtime stubs
- `tdt_stub` — Tensor Data Transfer stubs
- `profiling_stub` — Profiling stubs
- `toolchain_stub` — Toolchain stubs

### Common Compile Definitions for Tests
```
google=ascend_private       # Namespace renaming (protobuf)
_GLIBCXX_USE_CXX11_ABI=0   # ABI compatibility
CFG_BUILD_DEBUG             # Debug mode
_OPEN_SOURCE_LLT_          # Open source LLT marker
RUN_TEST                    # Test execution flag
```

### Test Conventions
- Test files: `*_utest.cc` or `*_test.cc`
- Entry point: `main_ut.cc` per module
- Stubs in: `tests/ut/<module>/stub/` or `tests/depends/`
- Blacklist: `ut_runtime_black_list.txt` for excluded tests
