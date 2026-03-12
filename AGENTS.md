# AGENTS.md

This file contains guidelines for agentic coding assistants working in this repository.

## Build Commands

### Main Build
```bash
bash build.sh                                    # Build runtime package
bash build.sh --cann_3rd_lib_path=third_party   # With custom deps path
bash build.sh --cov                              # With coverage
bash build.sh --asan                             # With AddressSanitizer
bash build.sh --build_host_only                  # Host only
bash build.sh -build-type=Debug                  # Debug build
```

### Test Commands
```bash
bash tests/build_ut.sh --ut=full                                          # All tests
bash tests/build_ut.sh --ut=acl --target=ascendcl_utest                    # ACL tests
bash tests/build_ut.sh --ut=runtime --target=runtime_utest_task_910B      # Runtime tests
bash tests/build_ut.sh --ut=acl --target=ascendcl_utest -c                # With coverage
./build/tests/ut/acl/ascendcl_utest --gtest_filter=TestSuite.TestCase     # Single test
rm -rf build_ut/ output/ build/                                            # Clean
```

### Code Formatting
```bash
clang-format -i -style=Google <file>
```

## Code Style Guidelines

### General
- **Language**: C++17, **Indentation**: 4 spaces, **Column limit**: 120
- **Extensions**: `.cpp`/`.cc` for source, `.h` for headers
- All files must include copyright header at top
- Public headers in `include/external/`, internal in `src/` or `src/inc/`

### Naming Conventions
- **Classes**: PascalCase (`class StreamManager`)
- **Functions**: PascalCase for public APIs, camelCase for internal (`aclrtCreateStream`, `getDeviceInfo`)
- **Variables**: camelCase (`deviceId`, `streamPtr`)
- **Constants**: UPPER_SNAKE_CASE (`constexpr int32_t MAX_SIZE = 100;`)
- **Macros**: UPPER_SNAKE_CASE (`#define ACL_LOG_INFO(...)`)
- **Files**: lowercase_with_underscores (`device.cpp`, `acl_rt_impl.h`)

### Formatting (clang-format)
- Style: Google-based with function braces on new line
- Pointer alignment: Left (`int* ptr` not `int *ptr`)
- Namespace braces: Same line (`namespace acl {`)
- Sort includes: false (maintain manual order)

### Includes
- System first: `#include <cstdint>`
- External libraries: `#include <nlohmann/json.hpp>`
- Internal: `#include "acl_rt_impl.h"`
- Group logically with blank lines between groups

### Types and Constants
- Use `nullptr`, `constexpr`, `uint32_t`/`int32_t` from `<cstdint>`, `size_t`, `bool`
- Prefer explicit types over `auto` for function signatures

### Error Handling
- Return `aclError` for ACL APIs, use `ACL_SUCCESS`, `ACL_ERROR_*`
- Check returns: `if (rtErr != RT_ERROR_NONE) { ... }`
- Use `ACL_GET_ERRCODE_RTS(rtErr)` for conversion
- Log with context: `ACL_LOG_CALL_ERROR("operation failed, result = %d", err);`
- Use `ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(ptr);` for null checks

### Logging
- Use `: ACL_LOG_INFO`, `ACL_LOG_WARN`, `ACL_LOG_ERROR`, `ACL_LOG_CALL_ERROR`
- Include parameters, log entry/exit for important functions
- Use `ACL_PROFILING_REG` for performance tracking

### Memory & Threading
- Use RAII, document ownership, check allocation failures
- Use `std::mutex`, `std::lock_guard`/`std::unique_lock`, document thread safety

### API Design
- ACL public APIs use `aclrt` prefix
- Use opaque pointers for handles (`aclrtStream`, `aclrtEvent`)
- Provide `Impl` suffix for implementation functions

### Testing
- Use Google Test, name files `<module>_test.cpp` in `tests/ut/<module>/`
- Use descriptive names: `TEST_F(DeviceTest, SetDeviceSuccess)`

### CMake
- Use `target_include_directories`, `target_link_libraries`
- Set `-fvisibility=hidden` for internal symbols
- Use `PRIVATE`/`PUBLIC`/`INTERFACE` for dependencies

## Common Patterns

### Function Implementation
```cpp
aclError FunctionNameImpl(paramType param)
{
    ACL_PROFILING_REG(acl::AclProfType::FunctionName);
    ACL_LOG_INFO("start to execute FunctionName, param = %d", param);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(ptr);

    const rtError_t rtErr = rtFunction(param);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("operation failed, result = %d", rtErr);
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    ACL_LOG_INFO("successfully execute FunctionName");
    return ACL_SUCCESS;
}
```

### Constants
```cpp
namespace {
    constexpr int32_t MAX_SIZE = 100;
    constexpr uint32_t FLAG_MASK = 0xFFU;
}
```

## Project Structure

```
src/acl/          # ACL API (aclrt/, aclrt_impl/, common/)
src/runtime/       # Core runtime
src/dfx/          # Debug/monitoring (error_manager/, log/, msprof/, adump/)
src/platform/     # Platform abstraction
include/external/  # Public headers
tests/ut/         # Unit tests
```

## Notes

- CANN (Compute Architecture for Neural Networks) runtime component
- Provides NPU runtime APIs and debugging features
- Follows Huawei internal coding standards
- All files must include copyright header
- Use existing logging/error handling macros, check all runtime call returns
