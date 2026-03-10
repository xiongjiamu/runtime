# Extraction Recipe — Stream Member Extraction

Proven pattern for extracting member clusters from Stream god-class into helper classes.
Verified zero-cost on 910B hardware (compose-by-value, inline forwarding at -O2).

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

### 4. Update CMake (4 files)
```
src/runtime/feature/runtime.cmake
src/runtime/feature/tiny.cmake
tests/ut/runtime/runtime/CMakeLists.txt
tests/ut/runtime/runtime/test/platform/910B/CMakeLists.txt
```
Add `stream_<helper>.cc` after `stream_timeline.cc` (or last added helper).

### 5. Handle backward compatibility
- **Method signatures**: Use default params if tests call with old signature
  - Example: `void DestroyArgRecycleList(uint32_t = 0U)`
- **Member access**: Tests with `-fno-access-control` access private members
  - Use `friend class Stream` on helper class
  - Update access path in test: `stream->member_` → `stream->helper_.member_`

### 6. Verify
1. `bash build.sh` — x86 build
2. `bash tests/build_ut.sh -u runtime -t runtime_utest_api_david` — 161/164
3. `bash tests/build_ut.sh -u runtime -t runtime_utest_task_david` — 161/164
4. `bash tests/build_ut.sh -u runtime -t runtime_utest_task_910B` — 161/164
5. `bash tests/build_ut.sh -u runtime -t runtime_utest_api_normal` — 161/164
6. `/remote-test build-test` — 16/16 smoke on 910B hardware
7. `/remote-test perf` — compare against baseline in STATUS.md

## Completed Extractions

| Helper | Members | Files Created | PR |
|--------|---------|--------------|-----|
| `StreamTimeline` | 4 (mutex, offset set, addr, base) | `stream_timeline.hpp/cc` | M1.1 |
| `StreamArgRecycleManager` | 5 (list, size, head, tail, mutex) | `stream_arg_recycle_manager.hpp/cc` | M1.2 |
| `StreamDfxHelper` | 10 (prof addrs, debug flags, tag map, sync mdl) | `stream_dfx_helper.hpp/cc` | M1.3 |

## Remaining Extractions

| Helper | Members | Notes |
|--------|---------|-------|
| `StreamDfxHelper` | 10 | DFX/diagnostic members — see design doc |
| `StreamCaptureManager` | 14 | Capture + TaskGroup — needs circular include break (M1.4 types, M1.5 wiring) |
