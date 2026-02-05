---
name: CANN Runtime Refactoring Strategy
description: Guidelines for high-quality refactoring in the CANN Runtime, emphasizing composition, platform isolation, and OS abstraction. Updated with lessons from Phases 1-4B.
---

# Refactoring Protocol

When refactoring core Runtime components (like `Stream`, `Event`, `Device`), strictly follow these protocols:

## 1. Architectural Patterns
*   **Composition over Inheritance**: Do not subclass core entities for platform differences. Use the **Strategy Pattern**.
    *   *Example*: `Stream` should hold `std::unique_ptr<IStrategy>`, not be a base class for `StarsStream`.
    *   *Proven*: Phase 3A-3B extracted 4 composed sub-objects from Stream (StreamTimeline, StreamArgRecycleManager, StreamDfxHelper, StreamCaptureManager) using composition by value.
*   **Platform Isolation**: All platform-specific logic (Stars, David, etc.) MUST be isolated in `src/runtime/feature/src/.../modules/`.
    *   **Rule**: The core class (e.g., `Stream`) must NOT contain `if (IsStarsPlatform)` checks.
*   **Header-Only Optimization**: For high-frequency, lightweight adapters (like Queue Strategies), prefer header-only implementations (`.hpp`) to enable compiler inlining and reduce build dependencies.
    *   *See also*: `Software Engineering Best Practices` -> **Performance & Optimization**.
    *   *Proven*: Inline forwarding wrappers on Stream for composed sub-objects — zero performance overhead.
*   **Facade Pattern**: Public API wrappers (`src/acl/aclrt/`) must remain thin. Implementation logic belongs in `src/acl/aclrt_impl/`. Do not add business logic to the facade layer.

## 2. Coding Standards (Critical)
*   **OS Abstraction**: **NEVER** use raw `std::thread`, `std::mutex`, or `pthread` in new code.
    *   **Action**: Always use `src/mmpa` wrappers (e.g., `mmMutex`, `mmThread`). The mmpa module provides cross-platform abstraction for threads, files, time, atomics, dynamic linking, memory, messaging, and environment.
    *   **Reality Check**: Existing Stream code uses `std::mutex`, `std::timed_mutex`, `std::lock_guard` extensively (7+ mutexes). When refactoring existing code, match the existing pattern. When writing new components, prefer mmpa.
*   **No God Classes**: If a class manages multiple distinct responsibilities (e.g., Queue Service + Kernel Launch + Arg Serialization), break it into distinct strategy interfaces.
    *   *Learned*: Stream was a 105-member, 4,686-LOC god class. Reduced to ~74 members via 4 composed sub-objects. But some clusters (sync, task management) are too tightly coupled to extract — see Section 8.
*   **Symbol Visibility**: Use `-fvisibility=hidden` by default. Export only via `ACL_FUNC_VISIBILITY` macro. Link with `-Wl,-Bsymbolic` and `--exclude-libs,ALL`.
*   **ABI Compatibility**: Maintain `_GLIBCXX_USE_CXX11_ABI=0`. Protobuf symbols use `ascend_private` namespace alias to avoid conflicts.
*   **Type Conventions**: Use the project typedefs: `char_t`, `float32_t`, `float64_t`, `rtError_t`. Use `enum class`, `nullptr`, `const`/`constexpr`.
*   **Error Handling**: Return `aclError` or `rtError_t` status codes. Use `ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT()` for validation. Use `ACL_LOG_ERROR/WARN/INFO()` for logging.

## 3. Module Boundaries

When refactoring, respect the dependency graph:
```
acl_rt (thin wrapper)
  └─> acl_rt_impl (implementation)
      ├─> runtime (core engine)
      ├─> mmpa (platform abstraction)
      ├─> platform (SoC info)
      ├─> error_manager
      ├─> msprof (profiling, headers only)
      └─> c_sec, json, unified_dlog
```

Do NOT introduce circular dependencies. Do NOT have lower layers depend on higher layers.
*Learned*: When extracting `StreamCaptureManager`, a circular include between Stream and the manager was resolved by extracting shared types (`StreamTaskGroupStatus`, `TaskGroup`) into `stream_capture_types.hpp`.

## 4. Verification & Testing
*   **Behavioral Testing**: When fixing UTs, do NOT try to inspect private legacy members (e.g., `davinciTaskTail_`). Refactor the test to verify public behavior/state.
    *   *Tip*: Use `std::shared_ptr` to expose test seams without breaking encapsulation if necessary.
    *   *Reality*: Many existing tests use `-fno-access-control` to access private members directly. When moving members to sub-objects, update the access path (e.g., `stream->member_` → `stream->helper_.member_`).
*   **Stub Management**: If you introduce new kernel calls, you **must** update `stub/` or `src/runtime/kernel/` to prevent `undefined symbol: hal_xxx`. Test stubs live in `tests/ut/<module>/stub/` and shared stubs in `tests/depends/`.
*   **Golden Path**: Always verify using the build commands:
    ```bash
    # Build + run affected module
    bash tests/build_ut.sh -u <module> -t <target>
    # Verify no regressions
    bash tests/build_ut.sh -u
    ```
*   **Full Suite Verification**: Run the full unit test suite (`bash tests/build_ut.sh -u`) to confirm no regressions in related modules.
*   **Coverage**: Use `-c` flag to generate coverage reports. Check `cov/` directory for HTML output.

## 5. Initialization Safety
*   **Order Matters**: When extracting logic, preserve exact side-effect ordering.
    *   *Risk*: Registration of resources before error checking causes segfaults (Lesson from Stream Consolidation).
*   **Singleton Access**: `PlatformInfoManager::GeInstance()` is a singleton — respect initialization order and thread-safety.

## 6. Documentation Protocol

### Planning with Files (Critical for Complex Tasks)
For any task involving multiple files or steps, create 3 planning files in `src/refactor_notes/` BEFORE writing code:

1. **`<task>_plan.md`** — Execution plan with specific files, methods, ordering, and acceptance criteria.
2. **`<task>_findings.md`** — Discoveries during analysis. Updated continuously as you learn things.
3. **`<task>_progress.md`** — Step checklist. Mark done as you go. Shows what's left.

**Why this works**: Plans written to files survive context compaction. Plans held in memory don't. Re-reading the plan before each step prevents drift — the top cause of botched complex refactorings.

**Discipline**: Before each step → re-read plan + progress. After each step → update progress. Unexpected discovery → update findings immediately.

**Pre-Commit / Pre-Phase Review (Mandatory)**:
Before every commit, phase, or subphase:
1. Re-read plan files — verify all steps complete, nothing missed
2. Compare actual changes against the plan — document any deviations and why
3. Update the plan with everything learned during execution (new dependencies found, risks materialized, patterns discovered)
4. Check if new findings invalidate or change the plan for subsequent phases
5. Ensure the NEXT phase/subphase plan has sufficient detail: specific files, specific methods, caller counts, line estimates, risks, and acceptance criteria
6. If the next plan says something vague like "extract X" without listing every file and caller — stop and flesh it out before proceeding

A detailed plan written before execution is the single biggest predictor of success. Vague plans produce vague results.

*Evidence*: Phases 3A-3B succeeded precisely because detailed plans were written to files first (`phase3_stream_slimdown_plan.md`, `phase3b_dfx_capture_plan.md`). The plan was referenced throughout execution.

### General Documentation Rules
*   **Centralized Notes**: All refactoring notes, architectural decisions, and investigation logs MUST be stored in `src/refactor_notes/`.
    *   **Naming**: Use descriptive snake_case names (e.g., `src/refactor_notes/stream_consolidation.md`).
    *   **Traceability**: Documentation is as important as code; do not leave key decisions in chat logs only.
    *   **Session State**: Update `src/refactor_notes/session_state.md` at the end of each session.
    *   **Post-Commit Skill Review**: After every commit, check whether lessons learned or new patterns should be added to `.claude/CLAUDE`, `.agent/skills/`, or `src/refactor_notes/`. If a commit taught you something, capture it immediately — don't defer.
    *   **Retrospective**: Read `src/refactor_notes/retrospective.md` for full history of all completed phases and lessons learned.
    *   **Dev Log**: Maintain `src/refactor_notes/captains_log.md` as a chronological captain's log of what happened, when, and why. Update at end of each session or after each major milestone. Include: decisions made, problems encountered, fixes applied, performance considerations.
    *   **Performance Impact Analysis**: Maintain `src/refactor_notes/performance_impact_analysis.md`. Every phase must have its performance impact documented before committing (see Section 9).

## 7. Resource Management Patterns
*   **Unified Allocation Facade**: When multiple allocation strategies exist (e.g., Heap vs. RingBuffer), unify them under a single Facade method in the owning class.
    *   *Do*: `Stream::AllocTask()` internally prioritizes Ring Buffer and falls back to Heap.
    *   *Do NOT*: Expose raw allocators like `taskFactory->Alloc()` to call sites.
*   **Zero-Copy Mandate**: High-frequency objects (like `TaskInfo`) must be allocated directly into their final memory location.
    *   *Action*: Replace stack-allocated structs with pointer-based allocations sourced from the Unified Facade.
    *   *Impact*: Eliminates multiple `memcpy` ops during task submission.
*   **Owner-Driven Recycling**: The entity that allocates resources (the Facade) is responsible for routing recycling logic.
    *   *Example*: `Stream::FreeTask(task)` checks `task->source` and routes to `RingBuffer::Rollback` or `Factory::Recycle`.

## 8. Stream God Class — Extraction Boundaries (Learned)

### Successfully Extracted (Phase 3A-3B)
| Sub-Object | Members Moved | Methods Moved | Risk | Blast Radius |
|-----------|--------------|--------------|------|-------------|
| StreamTimeline | 4 | 3 | Very Low | 2 callers |
| StreamArgRecycleManager | 5 | 5 | Low | 5 callers |
| StreamDfxHelper | 10 | 4 | Low | 5 callers |
| StreamCaptureManager | 14 | 7 | Low-Medium | 17 callers |

### Pattern for Safe Extraction
1. **Compose by value** — sub-object as direct member (not pointer)
2. **Inline forwarding wrappers** — zero caller changes needed
3. **Virtual methods stay on Stream** — DavidStream dispatch preserved
4. **Pass dependencies as parameters** — no back-pointers to Stream
5. **Extract data + self-contained methods only** — methods reading 15+ cross-cluster members stay on Stream

### DO NOT Extract
- **Synchronization** — 50+ callers, 11 virtual overrides, IS the core of Stream
- **SQ/CQ management** — 51+ callers, deeply coupled to sync/task
- **Task Management** — 51+ callers, 8 virtual overrides, DavidStream reimplements entirely
- **Abort/Error** — cross-cuts every mutex in the ordered lock chain
- **TaskRingBuffer** — 107 touchpoints, DavidStream shares buffer with own head/tail

### DavidStream Gotchas
- Overrides 39 virtual methods — verify every access point after any base member changes
- Uses `TaskResManageDavid` (position-based) vs base Stream's ID-based tracking
- Directly accesses protected `taskPublicBuff_` / `taskPublicBuffSize_` with its own head/tail
- Making `TaskResManage` polymorphic could eliminate ~15 overrides (Phase 4 candidate)

## 9. Performance Impact Evaluation (Mandatory)

Every refactoring change MUST include a performance impact assessment before committing. This is not optional — CANN Runtime is a hot-path library where every nanosecond counts.

### What to Evaluate
For each change, assess:
1. **Virtual dispatch overhead** — Adding `virtual` to a frequently-called method introduces vtable indirection (~2-5ns per call). Measure against the removed cost (e.g., `dynamic_cast` is ~10-20ns).
2. **Cache locality** — Moving data members to sub-objects can split hot cache lines. Verify frequently-accessed members stay co-located.
3. **Inline elimination** — Moving a function from header to .cc, or making it virtual, prevents the compiler from inlining it. This matters for functions called in tight loops.
4. **Memory layout** — Composition by pointer adds an indirection; composition by value keeps data contiguous. Prefer by-value for hot-path objects.
5. **Lock contention** — Changing mutex scope or adding locks on new sub-objects can introduce contention on parallel paths.

### How to Document
In the phase plan or findings file, add a section:
```markdown
## Performance Impact
| Change | Hot Path? | Before | After | Net Impact |
|--------|----------|--------|-------|------------|
| Add virtual GetTaskPosHead() | Yes (sync loop) | dynamic_cast ~15ns | vtable dispatch ~3ns | +12ns faster per call |
| Extract DfxHelper by value | No (DFX/debug only) | direct member access | member-of-member access | Zero (same cache line) |
```

### Rules
- **Never add virtual dispatch** on a method called inside a spin-wait or tight polling loop without documenting the tradeoff
- **dynamic_cast removal is almost always a net win** — virtual dispatch < dynamic_cast cost
- **Composition by value = zero overhead** if the compiler can see the layout (same translation unit or header-inline)
- **Measure, don't guess** — when in doubt, check the generated assembly or use perf counters
- If a refactoring makes the hot path slower with no compensating benefit, it should not be done

## 10. Instrumentation Awareness
*   Every major ACL API call registers profiling via `ACL_PROFILING_REG(...)`.
*   Statistics are tracked with `ACL_ADD_APPLY_TOTAL_COUNT()` and `ACL_ADD_APPLY_SUCCESS_COUNT()`.
*   When adding or refactoring API entry points, ensure profiling registration and statistics tracking are preserved.

## 10. Build System Pitfalls (Learned)
*   **910B has its own CMakeLists** — `tests/ut/runtime/runtime/test/platform/910B/CMakeLists.txt` has a separate `runtimeut_common_src_stream_list`. When adding stream source files, update BOTH the root and 910B lists.
*   **Build artifact corruption** — Static library archives (`.a`) can accumulate stale `.o` entries after incremental builds. If you get mysterious linker errors, clean and rebuild.
*   **MOCKER references in tests** — When renaming methods, search for `MOCKER_CPP(&ClassName::MethodName)` across ALL test files. These are string-like references that the compiler will catch, but there can be 40+ of them spread across many files.
