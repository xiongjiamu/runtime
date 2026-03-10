# CANN Runtime Repository Overview

**Date**: 2026-01-30
**Version**: 8.5.0
**Branch**: master

## Project Identity

- **Name**: CANN Runtime (runtime-dev)
- **Origin**: Huawei Ascend NPU ecosystem
- **License**: CANN Open Software License Agreement Version 2.0
- **Language**: C++17 (with C modules in mmpa)
- **Build System**: CMake >= 3.14, GCC 7.3-13

## Purpose

Provides two major component groups for Ascend NPU:

1. **Runtime Components**: Device management, stream management, event management, memory management, task scheduling — the core execution engine for AI workloads on Ascend hardware.
2. **DFX (Diagnostics) Components**: Performance profiling (msprof), model/operator dump (adump), structured logging (slog), error management, and tracing (atrace).

---

## Architecture Overview

### Layer Diagram

```
 +----------------------------------------------------------+
 |  User Application                                        |
 +----------------------------------------------------------+
 |  ACL Public API  (src/acl/aclrt/)                        |  <-- libacl_rt.so (thin wrapper)
 +----------------------------------------------------------+
 |  ACL Implementation (src/acl/aclrt_impl/)                |  <-- libacl_rt_impl.so
 |  device.cpp | stream.cpp | event.cpp | memory.cpp        |
 |  context.cpp | kernel.cpp | callback.cpp | model.cpp     |
 +----------------------------------------------------------+
 |  Core Runtime Engine (src/runtime/)                      |  <-- libruntime.so
 |  rts_engine/ | rts_api/ | rt_api/ | feature/ | tprt/     |
 +----------------------------------------------------------+
 |  Platform Info (src/platform/)                           |  <-- libplatform.so
 |  DFX: msprof | adump | slog | atrace | error_manager    |
 +----------------------------------------------------------+
 |  MMPA - Multi-Platform Abstraction (src/mmpa/)           |  <-- libmmpa.so
 |  Thread | File | Time | Atom | Memory | DLfcn | Env      |
 +----------------------------------------------------------+
 |  OS / Driver / Hardware                                  |
 +----------------------------------------------------------+
```

### Module Dependency Graph

```
acl_rt  -->  acl_rt_impl  -->  runtime
                           -->  mmpa
                           -->  platform
                           -->  error_manager
                           -->  msprof (headers)
                           -->  json
                           -->  c_sec
                           -->  unified_dlog

runtime -->  mmpa (headers)
         -->  msprof (headers)
         -->  c_sec
         -->  protobuf (rts_engine)

platform -->  mmpa
          -->  json

error_manager -->  static_mmpa
               -->  unified_dlog
               -->  json

queue_schedule -->  mmpa
                -->  protobuf

aicpu_sched -->  mmpa
             -->  c_sec
```

---

## Source Directory Structure

```
src/
├── acl/                    # ACL API layer
│   ├── aclrt/              # Public wrapper (acl_rt.cpp)
│   ├── aclrt_impl/         # Implementation (device, stream, event, memory, context, kernel, callback)
│   ├── aclrt_c/            # C bindings
│   ├── acl_tdt_queue/      # Tensor data transfer queue
│   ├── acl_tdt_channel/    # Tensor data transfer channel
│   ├── common/             # Shared: logging, profiling, error codes, JSON
│   └── utils/              # String, hash, file utilities
├── runtime/                # Core runtime engine
│   ├── rts_engine/         # RTS engine with proto-defined ops
│   ├── rts_api/            # RTS API layer
│   ├── rt_api/             # Runtime API
│   ├── feature/            # Platform-specific feature modules
│   ├── tprt/               # Tensor Pipeline Runtime
│   ├── c/                  # C language bindings
│   ├── cmodel_driver/      # CModel driver support
│   └── kernel/             # Kernel implementations + stubs
├── mmpa/                   # Multi-platform abstraction (C)
│   ├── dll-mmpa/           # Dynamic mmpa
│   └── src/                # Linux/Windows/Android implementations
├── dfx/                    # Diagnostics, Fault-tolerance, eXperience
│   ├── msprof/             # Performance profiling
│   ├── adump/              # Data dump (HDC/SoC)
│   ├── log/                # Structured logging (slog, log daemon)
│   ├── trace/              # Tracing (atrace, awatchdog, cpu_detect)
│   └── error_manager/      # Error handling
├── platform/               # Platform info & config management
│   ├── platform_info.cpp   # Core platform manager (53KB)
│   └── platform_config/    # INI config files per SoC
├── aicpu_sched/            # AI CPU scheduling
│   ├── aicpu_schedule/     # Standard scheduling
│   ├── aicpu_kernel/       # Kernel operations
│   ├── aicpu_processer/    # Processor management
│   ├── aicpu_prof/         # Profiling
│   ├── aicpu_cust_schedule/# Custom scheduling
│   └── aicpu_sharder/      # Data sharding
├── queue_schedule/         # Queue scheduling service
│   ├── client/             # Client libraries
│   ├── server/             # Server with FSM
│   ├── dgwclient/          # Distributed gateway
│   ├── common/             # Utilities
│   └── proto/              # Protobuf definitions
├── tsd/                    # Tensor Service Daemon client
│   └── tsdclient/
└── inc/                    # Internal headers
    ├── runtime/            # Runtime API headers (base, dev, mem, kernel, stream, event)
    ├── external/           # External API headers
    └── tdt/                # Tensor data transfer headers
```

---

## Key Namespaces

| Namespace | Location | Purpose |
|-----------|----------|---------|
| `acl` | src/acl/ | ACL types, error codes, utilities |
| `fe` | src/platform/ | Frontend platform info (PlatformInfoManager singleton) |
| `aicpu` | src/aicpu_sched/ | AI CPU scheduling components |
| (no namespace / C) | src/mmpa/ | Platform abstraction in pure C |

---

## Coding Conventions Observed

### Error Handling
- Return `aclError` or `rtError_t` status codes
- Validation macros: `ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT()`
- Logging macros: `ACL_LOG_ERROR()`, `ACL_LOG_WARN()`, `ACL_LOG_INFO()`

### Type Definitions
```cpp
typedef char char_t;
typedef float float32_t;
typedef double float64_t;
typedef int32_t rtError_t;
```

### Symbol Visibility
- Default: `-fvisibility=hidden`
- Export macro: `ACL_FUNC_VISIBILITY`
- Link flags: `-Wl,-Bsymbolic`, `--exclude-libs,ALL`

### Instrumentation
- Every major API call registers profiling: `ACL_PROFILING_REG(...)`
- Statistics tracking: `ACL_ADD_APPLY_TOTAL_COUNT()`, `ACL_ADD_APPLY_SUCCESS_COUNT()`
- Thread-local logging with TID via `syscall(__NR_gettid)`

### Header Pattern
```cpp
/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * CANN Open Software License Agreement Version 2.0
 */
#include "acl/acl.h"
#include "runtime/rt.h"
#include "common/log_inner.h"
namespace acl {
// implementation
}
```

### Formatting
- `.clang-format`: Google style, 120 column limit, 4-space indent
- `clang-format` is enforced

---

## Key Design Patterns

1. **Facade**: `acl_rt` wraps `acl_rt_impl` — thin public API over implementation
2. **Strategy**: Platform-specific behavior via `std::unique_ptr<IStrategy>` rather than inheritance
3. **Singleton**: `PlatformInfoManager::GeInstance()` for platform capabilities
4. **Command Buffer**: Streams act as ordered command queues (similar to CUDA streams)
5. **Factory / Object Pool**: Task allocation via unified facade with ring buffer + heap fallback
6. **Stub Pattern**: External driver/HAL dependencies stubbed for UT isolation
