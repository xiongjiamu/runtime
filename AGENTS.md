# AGENTS.md

This guide helps agentic coding assistants work with the CANN Runtime codebase.

## Build Commands

### Full Build
```bash
bash build.sh
```
Builds the entire runtime package. Output: `build_out/cann-npu-runtime_<version>_linux-<arch>.run`

### Build Options
- `--build-type=Debug|Release` - Build type (default: Release)
- `--build_host_only` - Build host target only
- `--cov` - Enable coverage
- `--asan` - Enable AddressSanitizer
- `-j<N>` - Thread count (default: CPU core count)
- `--cann_3rd_lib_path=<PATH>` - Third-party library path

### Unit Tests
```bash
# Build and run specific UT
bash tests/build_ut.sh --ut=acl --target=ascendcl_utest

# Build and run with coverage
bash tests/build_ut.sh --ut=runtime --target=runtime_utest -c

# Available UT modules: acl, runtime, runtime_c, platform, qs, aicpusd, slog, atrace, msprof, adump, tsd, error_manager, mmpa
```

### Clean Build Artifacts
```bash
rm -rf build/ build_ut/ output/
```

## Code Style Guidelines

### Formatting
- **Tool**: clang-format (Google-based style)
- **Command**: `clang-format -i -style=Google <file>`
- **Config**: `.clang-format` in project root
- **Column limit**: 120 characters
- **Indentation**: 4 spaces, no tabs
- **Brace placement**: Opening brace on same line for most constructs, new line for functions

### File Headers
All source files must include the copyright header:
```cpp
/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software; you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
```

### C++ Standard
- **C++17** required
- Use `auto` where type is obvious from context
- Prefer `nullptr` over `NULL`

### Naming Conventions
- **Classes**: PascalCase (e.g., `StringUtils`, `CannInfoUtils`)
- **Structs**: lower_case_with_underscores or PascalCase depending on context (e.g., `acltdtDataItem`, `CannInfo`)
- **Functions**: PascalCase for public APIs (e.g., `GetAttributeList`), camelCase for internal
- **Variables**: camelCase (e.g., `initFlag_`, `attrArray_`)
- **Constants**: UPPER_SNAKE_CASE (e.g., `MAX_CANN_ATTR_SIZE`)
- **Member variables**: Trailing underscore (e.g., `mutex_`, `initFlag_`)
- **Namespaces**: lowercase (e.g., `namespace acl`, `namespace file_utils`)

### Namespaces
- Use nested namespaces: `namespace acl { namespace submodule { ... } }`
- Close namespaces with comments: `} // namespace submodule` and `} // namespace acl`
- No `using namespace` directives in headers
- Prefer explicit namespace qualification in implementation files

### Includes
- Order: project headers first, then system headers
- No automatic include sorting (SortIncludes: false)
- Use `#include "relative/path.h"` for project files
- Use `#include <system_header.h>` for standard library

### Error Handling
- **Return type**: `aclError` for all public APIs
- **Success**: `ACL_SUCCESS`
- **Error codes**: `ACL_ERROR_*` constants
- **Logging**: Use `ACL_LOG_INFO`, `ACL_LOG_WARN`, `ACL_LOG_INNER_ERROR`, `ACL_LOG_ERROR`
- **Pattern**: Check return values, log errors, propagate failure
```cpp
aclError ret = SomeFunction();
if (ret != ACL_SUCCESS) {
    ACL_LOG_INNER_ERROR("Function failed, ret = %d", static_cast<int32_t>(ret));
    return ret;
}
```

### Thread Safety
- Use `std::mutex` with `std::lock_guard` for RAII-style locking
- Document thread safety assumptions in comments
- Use static mutex guards for initialization checks

### Constants and Magic Numbers
- Use `constexpr` for compile-time constants
- Avoid magic numbers; define named constants
- Use `size_t` for sizes and indices

### String Handling
- Use `std::string` for string operations
- Prefer `std::string_view` for read-only string parameters where possible
- Use `char_t*` for C API compatibility (defined in project headers)

### Memory Management
- Prefer smart pointers (`std::unique_ptr`, `std::shared_ptr`) over raw pointers
- Use RAII for resource management
- Document ownership semantics in comments

### Build System Notes
- CMake 3.14+ required
- Third-party dependencies auto-downloaded from network
- For offline builds: `python download_3rd_party.py` then `bash build.sh --cann_3rd_lib_path=third_party`
