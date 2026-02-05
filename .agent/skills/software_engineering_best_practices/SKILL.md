---
name: Software Engineering Best Practices
description: Comprehensive guidelines for high-quality C++ systems programming, covering modern C++, code health, testing, and concurrency.
---

# Software Engineering Best Practices

This skill encapsulates industry-standard best practices for C++ systems programming, derived from Google Engineering Practices, C++ Core Guidelines, and Karpathy's Principles, tailored for the CANN Runtime codebase.

## 1. Core Philosophy (The Karpathy Rules)
*   **Think Before Coding**:
    *   **State Assumptions**: If uncertain, ask. Don't guess.
    *   **Surface Tradeoffs**: Don't pick an interpretation silently.
*   **Simplicity First**:
    *   **Minimum Code**: No features beyond what was asked. No speculative "flexibility".
    *   **The Test**: If 200 lines can be 50, rewrite it. If a senior engineer would call it over-engineered, simplify.
*   **Surgical Changes**:
    *   **Touch Only What's Broken**: Don't format or "improve" adjacent code unless requested.
    *   **Clean Up Your Mess**: Remove imports/variables you made unused.
    *   **Traceability**: Every changed line should trace directly to the user's request.
*   **Goal-Driven Execution**:
    *   **Verify**: Define clear success criteria (e.g., "Step 1 -> Verify X"). Loop until verified.

## 2. Modern C++ & Code Health
*   **RAII (Resource Acquisition Is Initialization)**: Never manage resources (memory, file handles, locks) manually. Use objects (`std::unique_ptr`, `std::vector`, `std::lock_guard`) that manage them automatically.
*   **Smart Pointers**:
    *   `std::unique_ptr`: The default for ownership. Zero overhead.
    *   `std::shared_ptr`: Use *only* when ownership is truly shared.
    *   `std::weak_ptr`: Use to break cycles in shared ownership.
    *   **Anti-Pattern**: Avoid `new` and `delete` in user code.
*   **Type Safety**:
    *   Use `enum class` over `enum`.
    *   Use `nullptr` over `NULL` or `0`.
    *   Use `const` and `constexpr` heavily. "If it's true, say it."
    *   Use project typedefs: `char_t`, `float32_t`, `float64_t`, `rtError_t`.
*   **Formatting**: `.clang-format` is law (Google style, 120 columns, 4-space indent). Do not argue with the formatter.

## 3. Concurrency & Parallelism
*   **No Raw Primitives**: Do not use `pthread_*` or raw `std::thread`/`std::mutex`.
    *   **Action**: Always use `src/mmpa/` wrappers (e.g., `mmMutex`, `mmThread`, `mmGetTid()`). The mmpa module provides cross-platform abstraction for Linux, Windows, and Android.
*   **Locking Strategy**:
    *   Minimize critical sections.
    *   Always acquire locks in a consistent global order to prevent deadlocks.
    *   Prefer message passing or lock-free queues over complex locking schemes where possible.
*   **Thread Safety**: Assume every class is *not* thread-safe unless documented otherwise. `const` members should be thread-safe.

## 4. Testing Principles
*   **Public API Testing**: Test behavior through the public interface, not private implementation details.
    *   *Why?* Tests coupled to internals break during refactoring (see `CANN Refactoring Strategy`).
*   **Test Isolation**: Unit tests must not depend on external state (files, network, other tests).
    *   Reset global singletons (`Stream`, `Context`, `Device` managers) in `TearDown()`.
*   **Coverage**: Aim for high branch coverage, but prioritize *state coverage* (testing complex state transitions) over trivial getter/setter validation.
*   **Framework**: GoogleTest 1.14+ with Mockcpp. See `CANN Testing & Mocking Strategy` for build commands and module targets.

## 5. Design & Architecture
*   **SOLID Principles**:
    *   **S**ingle Responsibility: One class, one reason to change.
    *   **O**pen/Closed: Open for extension, closed for modification (Strategy Pattern).
    *   **L**iskov Substitution: Inheritance implies "is-a". Don't break base class contracts.
    *   **I**nterface Segregation: Clients shouldn't depend on methods they don't use.
    *   **D**ependency Inversion: Depend on abstractions, not concretions.
*   **Composition over Inheritance**: Prefer holding a pointer to an interface over inheriting from an implementation.
*   **Facade Pattern**: The ACL API uses this — `acl_rt.so` is a thin facade over `acl_rt_impl.so`. Keep facades thin.

## 6. Performance & Optimization (Critical for CANN)
*   **Cache Locality**:
    *   **Data Structures**: Prefer contiguous memory (`std::vector`) over node-based containers (`std::list`, `std::map`) to minimize cache misses.
    *   **Access Patterns**: Iterate sequentially through memory. Avoid random access in hot loops.
*   **Memory Management**:
    *   **Stack vs Heap**: Prefer stack allocation. It's free. Heap allocation (`new`, `malloc`) is slow and causes fragmentation.
    *   **Object Pools**: For high-frequency small objects (like `Events` or `Tasks`), use object pool strategies instead of constant allocation/deallocation.
    *   **Zero-Copy**: High-frequency objects should be allocated directly into their final memory location, avoiding `memcpy`.
*   **Branch Prediction**:
    *   **Likely/Unlikely**: Use C++20 `[[likely]]` / `[[unlikely]]` attributes for critical paths where the branch probability is skewed (e.g., error checks).
    *   **Branchless Logic**: Prefer arithmetic/bitwise operations over branches in tight loops if possible.
*   **Inlining**:
    *   Header-only implementations for small, hot functions allow the compiler to inline them, removing function call overhead.
*   **Concurrency Costs**:
    *   **False Sharing**: Align atomic variables to cache lines (typically 64 bytes) to prevent threads from fighting over the same cache line.

## 7. CANN-Specific Conventions
*   **Symbol Visibility**: Default to `-fvisibility=hidden`. Export via `ACL_FUNC_VISIBILITY`.
*   **ABI**: `_GLIBCXX_USE_CXX11_ABI=0` for binary compatibility.
*   **Protobuf**: Namespace aliased to `ascend_private` to avoid symbol conflicts.
*   **Instrumentation**: Preserve `ACL_PROFILING_REG()` and `ACL_ADD_APPLY_*_COUNT()` on API entry points.
*   **Error Codes**: Return `aclError` / `rtError_t`. Never throw exceptions in the runtime path.
*   **Logging**: Use `ACL_LOG_ERROR/WARN/INFO()` macros. Thread ID tracked via `mmGetTid()`.

## 8. Code Review Checklist (Self-Check)
Before submitting a CL:
*   [ ] Did I remove all debug prints?
*   [ ] Did I add a test that fails without this change?
*   [ ] Are my variable names descriptive (no `x`, `tmp`, `data`)?
*   [ ] Is the formatting correct (clang-format)?
*   [ ] Did I check for undefined behavior (uninitialized variables, race conditions)?
*   [ ] Did I preserve `ACL_PROFILING_REG` and statistics tracking?
*   [ ] Did I use mmpa abstractions instead of raw OS primitives?
*   [ ] Did I update stubs if I added new external function calls?
*   [ ] Did I run the full UT suite (`bash tests/build_ut.sh -u`)?
