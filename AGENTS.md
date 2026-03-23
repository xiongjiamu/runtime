# AGENTS.md

This file provides guidelines for agentic coding agents working in this repository.

## Build Commands

### Full Build
```bash
bash build.sh
```

### Build with specific options
```bash
# Debug build
bash build.sh --build-type=Debug

# Enable AddressSanitizer
bash build.sh --asan

# Build host only
bash build.sh --build_host_only

# Specify third-party library path
bash build.sh --cann_3rd_lib_path=third_party
```

### Test Commands

#### Run all unit tests
```bash
bash tests/build_ut.sh --ut
```

#### Run specific unit test suite
```bash
# ACL tests
bash tests/build_ut.sh --ut=acl --target=ascendcl_utest

# Runtime tests
bash tests/build_ut.sh --ut=runtime --target=runtime_utest

# Platform tests
bash tests/build_ut.sh --ut=platform

# Queue schedule tests
bash tests/build_ut.sh --ut=queue_schedule
```

#### Run single test with coverage
```bash
bash tests/build_ut.sh --ut=acl --target=ascendcl_utest -c --cann_3rd_lib_path={path}
```

#### Run specific test binary directly
```bash
# Build first
bash tests/build_ut.sh --ut=acl --target=ascendcl_utest

# Run specific test case
./build/tests/ut/acl/ascendcl_utest --gtest_filter=TestName.TestCase

# Run all tests in a test suite
./build/tests/ut/acl/ascendcl_utest --gtest_filter=TestName.*

# List all tests
./build/tests/ut/acl/ascendcl_utest --gtest_list_tests
```

#### Clean build artifacts
```bash
rm -rf build/ build_ut/ output/
```

## Code Style Guidelines

### Formatting
- Use clang-format with Google style: `clang-format -i -style=Google <file>`
- Column limit: 120 characters
- Indentation: 4 spaces (no tabs)
- Pointer alignment: Left (`int* ptr` not `int *ptr`)

### Naming Conventions
- **Classes**: PascalCase (`StringUtils`, `Api`, `QueueManager`)
- **Functions**: camelCase for member functions (`GetXpuDevCount`, `Split`)
- **Public APIs**: rt/rl prefix + PascalCase (`rtGetXpuDevCount`, `aclrtSetDevice`)
- **Variables**: camelCase (`apiInstance`, `devCount`, `threadNum`)
- **Constants**: UPPER_SNAKE_CASE (`ACL_RT_SUCCESS`, `ERR_MODULE_RTS`, `MAX_SIZE`)
- **Files**: lowercase with underscores (`string_utils.h`, `error_code.cc`)

### File Organization
- License header at top of every file (Huawei copyright)
- System includes first, then local includes
- Use include guards: `#ifndef FILENAME_H` / `#define FILENAME_H` / `#endif // FILENAME_H`
- Namespace convention: `namespace cce { namespace runtime { ... } }`

### Error Handling
- Return `rtError_t` for API functions
- Use error checking macros: `NULL_RETURN_ERROR_WITH_EXT_ERRCODE`, `ERROR_RETURN_WITH_EXT_ERRCODE`
- Use `COND_RETURN_WITH_EXT_ERRCODE` for conditional error returns
- Check return values and propagate errors appropriately
- Log errors using the logging framework (RT_LOG, RT_LOG_ERROR, RT_LOG_INFO)

### C++ Best Practices
- Use RAII for resource management
- Prefer const references for read-only parameters
- Use `nullptr` instead of `NULL`
- Use `auto` only when type is obvious
- Keep functions focused and small (< 100 lines preferred)

### Comments
- Add brief Javadoc-style comments for public APIs
- Use `//` for single-line comments
- Keep comments concise and meaningful

### Testing
- Write unit tests for new functionality using googletest
- Place tests in `tests/ut/` directory matching source structure
- Use descriptive test names
- Mock external dependencies appropriately

## Project Structure

- `src/` - Main source code
  - `runtime/` - Runtime core implementation
  - `acl/` - ACL API layer
  - `dfx/` - Debug and profiling features
  - `platform/` - Platform-specific code
  - `queue_schedule/` - Queue scheduling module
  - `aicpu_sched/` - AICPU scheduling
- `include/` - Public headers
- `tests/` - Unit tests
- `cmake/` - Build configuration
- `example/` - Sample code

## Common Patterns

### API Function Pattern
```cpp
rtError_t rtFunctionName(param1, param2) {
    Api* const apiInstance = Api::Instance();
    NULL_RETURN_ERROR_WITH_EXT_ERRCODE(apiInstance);
    const rtError_t error = apiInstance->FunctionName(param1, param2);
    ERROR_RETURN_WITH_EXT_ERRCODE(error);
    return ACL_RT_SUCCESS;
}
```

### Singleton Pattern
```cpp
static Api* Instance() {
    static Api instance;
    return &instance;
}
```

## Notes

- This is a CANN runtime project for Ascend NPU
- Follow existing code patterns in similar modules
- Check for existing implementations before adding new code
- Ensure compatibility with supported CANN versions
