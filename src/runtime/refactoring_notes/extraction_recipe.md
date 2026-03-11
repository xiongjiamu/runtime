# Extraction Recipe — Stream Member Extraction

Proven pattern for extracting member clusters from Stream god-class into helper classes.
Verified zero-cost on remote hardware (compose-by-value, inline forwarding at -O2).

## Steps

### 1. Create helper files
- `src/stream/stream_<helper>.hpp` — class with moved members, `friend class Stream`
- `src/stream/stream_<helper>.cc` — method implementations

### 2. Update Stream
- `stream.hpp`: `#include` new header, replace N members with 1 helper instance
- Add inline forwarding wrappers where callers use Stream's public API
- Keep virtual methods on Stream if overridden by DavidStream

### 3. Update subclasses
- `stream_david.cc`: change direct member access → helper API calls
- `stream_david.hpp`: if methods reference moved members

### 4. Update CMake (5 files)
```
src/runtime/feature/runtime.cmake
src/runtime/feature/tiny.cmake
tests/ut/runtime/runtime/CMakeLists.txt
tests/ut/runtime/runtime/test/platform/910B/CMakeLists.txt
tests/ut/runtime/runtime/test/platform/910_95/CMakeLists.txt
```
Add `stream_<helper>.cc` after last added helper.

### 5. Handle backward compatibility
- **Method signatures**: Use default params if tests call with old signature
  - Example: `void DestroyArgRecycleList(uint32_t = 0U)`
- **Member access**: Tests with `-fno-access-control` access private members
  - Use `friend class Stream` on helper class
  - Update access path in test: `stream->member_` → `stream->helper_.member_`

### 6. Write dedicated unit tests
- Create `tests/ut/runtime/runtime/test/rt_utest_stream_<helper>.cc`
- Cover: construction defaults, all getters/setters, state transitions, edge cases
- Cover Stream forwarding (instantiate real Stream via mock Device)
- Copy test file to `platform/910B/` and `platform/910_95/`
- Add to ALL 3 CMakeLists (common, 910B, 910_95)

### 7. Verify
1. `bash build.sh` — x86 build PASS
2. Run all in-scope UT targets — zero failures
3. `/remote-test build-test` — 16/16 smoke on hardware
4. `/remote-test perf` — compare against baseline in STATUS.md

## Completed Extractions (M1)

| Helper | Members | Files Created | PR | Dedicated UT |
|--------|---------|--------------|-----|-------------|
| `StreamTimeline` | 4 (mutex, offset set, addr, base) | `stream_timeline.hpp/cc` | M1.1 | DONE (10 tests) |
| `StreamArgRecycleManager` | 5 (list, size, head, tail, mutex) | `stream_arg_recycle_manager.hpp/cc` | M1.2 | DONE (10 tests) |
| `StreamDfxHelper` | 10 (prof addrs, debug flags, tag map, sync mdl) | `stream_dfx_helper.hpp/cc` | M1.3 | DONE (19 tests) |
| `StreamCaptureManager` | 13 (capture state, task groups, locks) | `stream_capture_manager.hpp` (header-only) + `stream_capture_types.hpp` | M1.4+M1.5 | Indirect (rt_utest_capture_mode) |

## Remaining Extractions

None planned for current codebase. Future candidates if Stream grows again:
- SQ/CQ management cluster (`StreamSqCqManage` already partially extracted)
- State callback management (`StreamStateCallbackManager` already exists)
