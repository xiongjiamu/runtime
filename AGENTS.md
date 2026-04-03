# AGENTS.md - Repository Guidelines for Agentic Coding

## Build Commands

### Full Build
```bash
# Build the entire runtime package
bash build.sh

# Build with specific options
bash build.sh --asan          # Enable AddressSanitizer
bash build.sh --cov           # Enable coverage
bash build.sh -j16            # Use 16 threads
bash build.sh --build-type=Debug  # Debug build
```

### Unit Tests
```bash
# Build and run all unit tests
bash tests/build_ut.sh --ut=acl --target=ascendcl_utest

# Build with coverage
bash tests/build_ut.sh --ut=acl --target=ascendcl_utest -c --cann_3rd_lib_path=third_party

# Run specific test module
bash tests/build_ut.sh --ut=runtime --target=runtime_utest

# Available test modules:
# - acl: ACL API tests
# - runtime: Runtime core tests
# - runtime_c: Runtime C API tests
# - platform: Platform-specific tests
# - qs: Queue schedule tests
# - aicpusd: AICPU scheduler tests
# - log: Logging tests
# - atrace: Trace tests
# - msprof: Profiling tests
# - adump: Dump tests
# - tsd: TSD tests
# - error_manager: Error manager tests
# - mmpa: MMPA tests
```

### Run Single Test
```bash
# Build and run specific test
bash tests/build_ut.sh --ut=acl --target=ascendcl_utest

# The test executable will be in build/tests/ut/acl/
# Run directly:
./build/tests/ut/acl/ascendcl_utest --gtest_filter=TestName.TestFunction
```

### Clean Build
```bash
rm -rf build_ut/ output/ build/
```

## Code Style Guidelines

### Formatting
- **Tool**: clang-format
- **Style**: Google
- **Column Limit**: 120 characters
- **Indentation**: 4 spaces (no tabs)
- **Brace Wrapping**: After function, after control statements

### Formatting Command
```bash
# Format a file
clang-format -i -style=Google <file>

# Format entire project
find . -name "*.cc" -o -name "*.cpp" -o -name "*.h" | xargs clang-format -i -style=Google
```

### Key Formatting Rules
- Use 4-space indentation, never tabs
- Maximum line length: 120 characters
- Braces: `if (condition) {` on same line, closing brace on new line
- Function braces: On new line
- Namespace braces: On new line
- Pointer alignment: Left-aligned
- Include sorting: Disabled (maintain manual order)

## Import/Include Guidelines

### C++ Files
```cpp
// System headers first
#include <vector>
#include <string>
#include <unordered_map>

// Then project headers
#include "acl_rt_rt.h"
#include "runtime/stream.h"
#include "common/log_inner.h"
```

### C Files
```c
// System headers
#include <stdint.h>
#include <stdbool.h>

// Project headers
#include "runtime/rt.h"
#include "log_inner.h"
```

### Internal Includes
- Use `pkg_inc/` for cross-module internal includes
- Use relative paths for same-module includes
- Pattern: `#include "module/submodule/header.h"`

## Naming Conventions

### C++ Naming
- **Classes**: `CamelCase` (e.g., `Stream`, `ApiDecorator`, `MdlExecParam`)
- **Functions**: `PascalCase` for public, `camelCase` for private
- **Variables**: `camelCase` (e.g., `streamId`, `errorCode`)
- **Constants**: `kCamelCase` or `UPPER_SNAKE_CASE`
- **Macros**: `UPPER_SNAKE_CASE` (e.g., `ACL_LOG_ERROR`, `RT_ERROR_NONE`)
- **Member Variables**: `camelCase_` with trailing underscore (e.g., `streamId_`, `impl_`)
- **File Names**: `snake_case.cc` / `snake_case.h`

### C Naming
- **Functions**: `snake_case` (e.g., `rtStreamSynchronize`, `SendNullMdl`)
- **Variables**: `snake_case` (e.g., `stream_id`, `error_code`)
- **Types**: `snake_case_t` (e.g., `rtStream_t`, `rtError_t`)
- **Macros**: `UPPER_SNAKE_CASE` (e.g., `ACL_ERROR_RT_PARAM_INVALID`)
- **Structs**: `PascalCase` (e.g., `Stream`, `MdlExecParam`)

### Error Codes
- **ACL layer**: `ACL_ERROR_*` (e.g., `ACL_ERROR_INVALID_PARAM`)
- **Runtime layer**: `RT_ERROR_*`RT_ERROR_*` (e.g., `RT_ERROR_NONE`)
- **Driver layer**: `DRV_ERROR_*` (e.g., `DRV_ERROR_NONE`)

### Test Naming
- **Test Fixtures**: `PascalCase + Test` (e.g., `CloudV2ApiTest`, `ApiTest`)
- **Test Cases**: `TEST_F(ClassName, TestDescription)`
- **Test Parameters**: `snake_case` (e.g., `stream`, `timeout`)

## Type Guidelines

### C++ Types
- **Use standard types**: `int32_t`, `uint32_t`, `uint64_t` from `<cstdint>`
- **Booleans**: `bool` with `true`/`false`
- **Strings**: `std::string` for text, `const char*` for C API
- **Containers**: `std::vector`, `std::unordered_map`, `std::shared_ptr`
- **Smart pointers**: Prefer `std::unique_ptr` for ownership, `std::shared_ptr` for shared

### C Types
- **Integers**: `int32_t`, `uint32_t`, `uint64_t`
- **Booleans**: `bool` from `<stdbool.h>`
- **Strings**: `const char*`
- **Pointers**: Explicit `*` notation, avoid void* when possible

### Enums
```cpp
// C++: enum class for type safety
enum class rtError_t : int32_t {
    RT_ERROR_NONE = 0,
    RT_ERROR_INVALID_VALUE = 1,
    // ...
};

// C: enum with explicit values
typedef enum {
    RT_ERROR_NONE = 0,
    RT_ERROR_INVALID_VALUE = 1,
} rtError_t;
```

## Error Handling

### Return Value Pattern
```cpp
// Always check return values
rtError_t error = SomeFunction();
if (error != RT_ERROR_NONE) {
    RT_LOG_ERROR("Function failed, ret=%d", error);
    return error;
}
```

### Error Macros
```cpp
// Conditional return with error
COND_RETURN_ERROR(condition, error_code, "Error message");

// Conditional return without logging
COND_RETURN_WITH_NOLOG(condition, error_code);

// Error return with logging
ERROR_RETURN(error_code, "Error message with args: %d", arg);

// Return after logging
ERROR_RETURN_WITH_EXT_ERRCODE(error_code);

// Null check with error
NULL_RETURN_ERROR_WITH_EXT_ERRCODE(pointer);
```

### Error Logging
```cpp
// Runtime logging
RT_LOG_ERROR("Error message, ret=%d", error_code);
RT_LOG_WARNING("Warning message");
RT_LOG_INFO("Info message");
RT_LOG_DEBUG("Debug message");

// ACL logging
ACL_LOG_ERROR("Error message");
ACL_LOG_CALL_ERROR("Function call failed, ret=%d", ret);
ACL_LOG_INNER_ERROR("Internal error");
```

### Special Error Codes
Some error codes are treated as "success" in specific contexts:
- `ACL_ERROR_RT_END_OF_SEQUENCE`: Normal sequence end
- `ACL_ERROR_RT_MODEL_ABORT_NORMAL`: Normal model abort
- `ACL_ERROR_RT_AICORE_OVER_FLOW`: AI Core overflow (expected)
- `ACL_ERROR_RT_AIVEC_OVER_FLOW`: AI Vector overflow (expected)
- `ACL_ERROR_RT_OVER_FLOW`: General overflow (expected)
- `ACL_ERROR_RT_SOCKET_CLOSE`: Socket closed (expected)

## Architecture Patterns

### Layered Architecture
```
User Application
    ↓
ACL API (aclrt*)
    ↓
Runtime API (rt*)
    ↓
Driver API (hal*)
    ↓
Hardware
```

### Decorator Pattern
```cpp
// API decorators add error checking and logging
rtError_t ApiErrorDecorator::StreamSynchronize(Stream* stm, int32_t timeout) {
    // Parameter validation
    COND_RETURN_ERROR(timeout < -1, RT_ERROR_INVALID_VALUE, ...);
    
    // Logging
    RT_LOG_DEBUG("Stream synchronize entry, stream_id=%d", stm->Id_());
    
    // Call implementation
    rtError_t error = impl_->StreamSynchronize(stm, timeout);
    
    // Error handling
    ERROR_RETURN(error, "Stream synchronize failed");
    
    return error;
}
```

### Singleton Pattern
```cpp
// Get singleton instance
Api* apiInstance = Api::Instance();

// Check for null
NULL_RETURN_ERROR_WITH_EXT_ERRCODE(apiInstance);
```

## Testing Guidelines

### Test Structure
```cpp
#include <gtest/gtest.h>
#include "acl/acl_rt.h"

class CloudV2ApiTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Setup code
        aclError ret = aclInit(configPath);
        ASSERT_EQ(ret, ACL_SUCCESS);
    }
    
    void TearDown() override {
        // Cleanup code
        aclFinalize();
    }
};

TEST_F(CloudV2ApiTest, TestFunctionName) {
    // Arrange
    aclrtStream stream;
    aclError ret = aclrtCreateStream(&stream);
    ASSERT_EQ(ret, ACL_SUCCESS);
    
    // Act
    ret = aclrtSynchronizeStream(stream);
    
    // Assert
    EXPECT_EQ(ret, ACL_SUCCESS);
    
    // Cleanup
    ret = aclrtDestroyStream(stream);
    ASSERT_EQ(ret, ACL_SUCCESS);
}
```

### Test Assertions
- `ASSERT_*`: Fatal failure, stops test
- `EXPECT_*`: Non-fatal, continues test
- Use `ASSERT_*` for setup/cleanup
- Use `EXPECT_*` for test logic

### Mock Pattern
```cpp
// Use mockcpp for mocking
MOCK_METHOD1(aclStub, rtStreamSynchronize, rtError_t(rtStream_t stream));

// Set expectations
EXPECT_CALL(MockFunctionTest::aclStubInstance(), rtStreamSynchronize(_))
    .WillOnce(Return(RT_ERROR_NONE));

// Execute test
rtError_t ret = rtStreamSynchronize(stream);
EXPECT_EQ(ret, RT_ERROR_NONE);
```

## Memory Management

### C++ Memory
```cpp
// Use smart pointers
auto ptr = std::make_unique<MyClass>();
auto shared = std::make_shared<MyClass>();

// Avoid raw new/delete
// BAD: MyClass* ptr = new MyClass();
// GOOD: auto ptr = std::make_unique<MyClass>();
```

### C Memory
```cpp
// Use provided allocators
void* ptr = mmMalloc(size);
if (ptr == NULL) {
    return ACL_ERROR_RT_NO_MEMORY;
}

// Always free
mmFree(ptr);
```

## File Organization

### Directory Structure
```
src/
├── acl/              # ACL API implementation
│   ├── aclrt_c/     # C API
│   └── aclrt_impl/  # C++ API
├── runtime/          # Runtime core
│   ├── feature/     # Feature implementation
│   ├── platform/     # Platform-specific code
│   └── inc/         # Internal headers
├── aicpu_sched/      # AICPU scheduler
├── queue_schedule/   # Queue scheduler
├── dfx/             # Debugging features
│   ├── adump/       # Dump feature
│   ├── log/         # Logging
│   ├── msprof/      # Profiling
│   └── trace/       # Tracing
└── tsd/             # Tensor data transfer
```

### Header Organization
```cpp
// Copyright header (required)
// C++ standard library includes
// C standard library includes
// Project includes (grouped by module)
// Internal includes

namespace {
// Constants
// Enums
// Classes
// Functions
}  // namespace
```

## Concurrency

### Thread Safety
- Use atomic operations for shared state
- Use mutex for critical sections
- Document thread safety in comments
- Prefer lock-free patterns when possible

### Callbacks
```cpp
// Callback function signature
typedef void (*CallbackFunc)(void* userData);

// Register callback
rtError_t ret = aclrtSubscribeReport(threadId, stream);

// Process callbacks
rtError_t ret = rtProcessReport(timeout);
```

## Logging Best Practices

### Log Levels
- `RT_LOG_ERROR`: Errors that prevent operation
- `RT_LOG_WARNING`: Warnings that don't prevent operation
- `RT_LOG_INFO`: Important state changes
- `RT_LOG_DEBUG`: Detailed debug information

### Log Format
```cpp
// Include error codes and relevant parameters
RT_LOG_ERROR("Function failed, ret=%d, stream_id=%d", ret, streamId);

// Use descriptive messages
RT_LOG_INFO("Stream created, id=%d, flags=0x%x", streamId, flags);
```

## Performance Considerations

### Fast Sync Mode
- Use `ACL_STREAM_FAST_SYNC` flag for faster synchronization
- Trade-off: Higher CPU usage for faster response
- Active polling vs. passive waiting

### Memory Pools
- Use memory pools for frequent allocations
- Reuse buffers when possible
- Avoid allocations in hot paths

## Security Guidelines

### Input Validation
```cpp
// Always validate parameters
if (stream == NULL) {
    RT_LOG_ERROR("stream is NULL");
    return ACL_ERROR_RT_PARAM_INVALID;
}

if (timeout < -1) {
    RT_LOG_ERROR("Invalid timeout: %d", timeout);
    return ACL_ERROR_RT_PARAM_INVALID;
}
```

### Buffer Operations
- Always check buffer sizes
- Use secure copy functions (e.g., `memcpy_s`)
- Avoid buffer overflows

## Platform-Specific Code

### Conditional Compilation
```cpp
// Platform detection
#ifdef CFG_DEV_PLATFORM_PC
    // PC platform code
#else
    // NPU platform code
#endif

// Platform-specific directories
src/runtime/platform/910B/
src/runtime/platform/910_95/
src/runtime/platform/dc/
```

## Version Information

- Current version: 8.5.0
- Check `version.cmake` for version details
- Version affects API compatibility

## Additional Resources

- Documentation: `docs/` directory
- Examples: `example/` directory
- API Reference: `docs/api_docs/`
- README: `README.md`
- Contributing: `CONTRIBUTING.md`
