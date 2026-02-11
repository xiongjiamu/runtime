# Milestone 3 Tier 1: Feature-Driven Factory Implementation

## Date: 2026-02-06

## Overview

Replaced 3 hardcoded platform identity checks with feature capability queries, making the queue strategy factory feature-driven. **ZERO BEHAVIORAL CHANGE** — feature flags produce identical runtime behavior to the checks they replace.

## What Was Changed

### 1. Feature Flag Definitions (feature_type.h)

Three new entries added to `RtOptionalFeatureType` enum with comments:

| Flag | Comment | Enum ID |
|------|---------|---------|
| `RT_FEATURE_STREAM_RING_BUFFER_QUEUE` | Use position-based ring buffer queue strategy for public task queue (David/Xpu platforms) | 213 |
| `RT_FEATURE_STREAM_LOCAL_FAIL_MODE` | Set stream fail mode locally without submitting maintenance task to TS | 214 |
| `RT_FEATURE_STREAM_ALWAYS_TASK_RES` | Always create TaskResManage regardless of fast-launch stream flag | 215 |

Note: Existing enum entries (lines 17-212) have no comments. Comments on new flags were added by explicit decision to improve self-documentation for future developers.

### 2. Feature-Driven Queue Strategy Factory

**Factory overload** (`task_queue_strategy_factory.hpp`):
Added `CreateQueueStrategy(bool useRingBuffer)` overload alongside the existing `CreateQueueStrategy(QueueStrategyType type)` overload. The bool parameter avoids coupling the factory header to device.hpp — the caller computes the boolean from `device_->IsSupportFeature()` and passes it.

**Call site replacements**:
| File | Before | After |
|------|--------|-------|
| stream.cc:588 | `CreateQueueStrategy(QueueStrategyType::STANDARD)` | `CreateQueueStrategy(device_->IsSupportFeature(RT_FEATURE_STREAM_RING_BUFFER_QUEUE))` |
| stream_david.cc:363 | `CreateQueueStrategy(QueueStrategyType::RING_BUFFER)` | `CreateQueueStrategy(device_->IsSupportFeature(RT_FEATURE_STREAM_RING_BUFFER_QUEUE))` |
| stream_xpu.cc:78 | `CreateQueueStrategy(QueueStrategyType::RING_BUFFER)` | `CreateQueueStrategy(Device_()->IsSupportFeature(RT_FEATURE_STREAM_RING_BUFFER_QUEUE))` |

### 3. Platform Identity Check Replacements

**P1 — CreateStreamTaskRes** (stream.cc:298):
```
Before: !device_->IsStarsPlatform()
After:  !device_->IsSupportFeature(RT_FEATURE_STREAM_ALWAYS_TASK_RES)
```

**P11 — SetFailMode** (stream.cc:3608):
```
Before: device_->IsStarsPlatform()
After:  device_->IsSupportFeature(RT_FEATURE_STREAM_LOCAL_FAIL_MODE)
```

### 4. Platform Flag Registration (10 files)

| Platform | isStars | Library | RING_BUFFER | LOCAL_FAIL | ALWAYS_RES |
|----------|---------|---------|-------------|------------|------------|
| 950 | true | v200 (DavidStream) | YES | YES | YES |
| mc62cm12a | true | v200 (StreamWithDqs) | YES | YES | YES |
| 910_96 | true | v200 (DavidStream) | YES | YES | YES |
| xpu | N/A | v200 (XpuStream) | YES | NO | NO |
| 910_B_93 | true | v100 (Stream) | NO | YES | YES |
| mini_v3 | true | v100 (Stream) | NO | YES | YES |
| tiny | true | v100 (Stream) | NO | YES | YES |
| kirinx90 | true | v100 (Stream) | NO | YES | YES |
| kirin9030 | true | v100 (Stream) | NO | YES | YES |
| as31xm1 | true | v100 (Stream) | NO | YES | YES |
| cloud/dc/mini/nano/adc/610_lite | false | v100 (Stream) | NO | NO | NO |

---

## Key Findings and Justifications

### Finding 1: isStars flag is misleading
The `IsStarsPlatform()` check returns true for BOTH Stars (910_B_93, 910_96) AND David (950, mc62cm12a) platforms. The flag name "isStars" means "uses HWTS/Stars-style SQ architecture" which is shared by David 950 chips. This is why LOCAL_FAIL_MODE and ALWAYS_TASK_RES are registered on ALL isStars=true platforms.

### Finding 2: RING_BUFFER maps to library version, not isStars
The ring buffer queue strategy is used by DavidStream (v200) and XpuStream, NOT by all isStars=true platforms. Stars-only platforms (910_B_93, mini_v3, tiny, kirinx90, kirin9030, as31xm1) use base Stream (v100) with STANDARD strategy. Verified via `REGISTER_PLATFORM_LIB_INFO` in each dev_info_reg.cc.

### Finding 3: Head/tail pointer ownership prevents full centralization
The strategy Initialize() call wires different head/tail pointers per stream class:
- Stream → `taskHead_`, `taskTail_` (base class private members)
- DavidStream → `publicQueueHead_`, `publicQueueTail_` (DavidStream private members)
- XpuStream → `publicQueueHead_`, `publicQueueTail_` (XpuStream protected members)

Centralizing the Initialize call into the base class would require moving publicQueueHead_/publicQueueTail_ into Stream, which is a larger architectural change. Deferred — the current approach makes the factory feature-driven for strategy TYPE selection while keeping head/tail wiring in each subclass.

### Finding 4: XPU device accessor differs
XpuStream uses `Device_()` (capital D, method call returning Device*) instead of `device_` (direct member pointer). The IsSupportFeature call in XPU code must use `Device_()->IsSupportFeature()`.

### Finding 5: P1 only affects base Stream
DavidStream and XpuStream override `CreateStreamTaskRes()` with their own implementations that have no `IsStarsPlatform()` check. The P1 replacement only affects the base `Stream::CreateStreamTaskRes()` called by V100 platforms.

### Finding 6: RingBuffer buffer_[*head_] without modulo is NOT a bug

During comprehensive code review, `buffer_[*head_]` at lines 90 and 159 of `ringbuffer_task_queue_strategy.hpp` was flagged as missing modulo — potential out-of-bounds access. Investigation confirmed this is **correct behavior**, matching the original DavidStream code exactly.

**Evidence**: The original DavidStream code (extracted into RingBuffer strategy) accesses the buffer as:
```cpp
const uint32_t fixTaskPos = taskPublicBuff_[publicQueueHead_];
```
No modulo on the index. This works because head/tail indices are **always kept in range [0, size_)** by applying modulo when the index is **advanced**, not when it is read:
- `PopHead` (line 132): `*head_ = (*head_ + 1U) % size_`
- `PopFront` (line 161): `*head_ = (*head_ + 1U) % size_`
- `Enqueue` (line 63): `newTail = (*tail_ + 1U) % size_`

The `Enqueue` method does use `buffer_[*tail_ % size_]` for the write — this matches the original DavidStream code (`taskPublicBuff_[publicQueueTail_ % taskPublicBuffSize_]`), where the original author was being defensive. The inconsistency between read (no modulo) and write (with modulo) is **cosmetic, not a bug** — both indices are always in range.

**Conclusion**: The strategy preserves exact behavioral equivalence with the original DavidStream code, including this access pattern.

---

## Design Decisions

1. **Bool overload, not device pointer**: The factory's new overload takes a `bool` instead of a `Device*` pointer. This avoids coupling `task_queue_strategy_factory.hpp` to `device.hpp` and keeps the factory header lightweight for unit tests.

2. **Existing QueueStrategyType overload preserved**: 31 unit tests at `rt_utest_task_queue_strategy.cc` use `CreateQueueStrategy(QueueStrategyType::STANDARD/RING_BUFFER)` directly. They don't have a Device object and shouldn't need one.

3. **One flag per behavior**: Each flag represents exactly one capability — queue algorithm, fail mode path, resource allocation policy. This enables future platforms to adopt capabilities independently.

4. **Comments on new flags**: Existing enum entries have no comments. New flags have inline comments to improve self-documentation. This establishes a convention for future additions.

---

## Bilateral Verification

Every platform was verified to produce identical behavior under the feature flag as under the old `IsStarsPlatform()` check:

- **P1 (CreateStreamTaskRes)**: For isStars=true platforms, `ALWAYS_TASK_RES` flag → `IsSupportFeature()` returns true → same as `IsStarsPlatform()`. For non-Stars platforms (no flag) → returns false → same. XPU overrides CreateStreamTaskRes entirely → not affected.

- **P11 (SetFailMode)**: For isStars=true platforms, `LOCAL_FAIL_MODE` flag → true → same. For XPU (no isStars, no flag) → false → same. For non-Stars (no flag) → false → same.

- **Factory**: For v200 platforms (950, mc62cm12a, 910_96), `RING_BUFFER_QUEUE` flag → true → RingBuffer strategy → same as hardcoded RING_BUFFER. For v100 platforms (no flag) → false → Standard strategy → same as hardcoded STANDARD. For XPU (flag set) → true → RingBuffer → same.

---

## Test Results

**Build**: Clean compilation, zero warnings from our changes.

**Strategy tests**: 31/31 pass (uses QueueStrategyType overload — not affected by feature flag changes).

**Full regression**: 2,066 tests passed across 22 binaries, 0 new failures.

Pre-existing failures (not caused by our changes):
- `runtime_utest`: TIMEOUT at StreamTest.stream_tearDown_fail
- `runtime_utest_api_others`: 343 pass + 1 FLAKY (ApiEventNotifyTest.rtsEventTest)
- `runtime_utest_camodel`: TIMEOUT at startup
- `runtime_utest_task_david`: CRASH (segfault at binary load)
- `runtime_utest_xpu`: CRASH (binary load failure)
- `runtime_utest_api_910B`: TIMEOUT at startup

---

## Files Changed

### Production (15 files):
- `src/runtime/feature/inc/common/feature_type.h` — +6 lines (3 flags + 3 comments)
- `src/runtime/feature/src/stream/task_queue_strategy_factory.hpp` — +7 lines (bool overload)
- `src/runtime/feature/src/stream/stream.cc` — 3 lines changed (P1, factory, P11)
- `src/runtime/feature/src/stream/stream_david.cc` — 1 line changed (factory)
- `src/runtime/feature/src/stream/stream_xpu.cc` — 1 line changed (factory)
- `src/runtime/feature/platform/950/dev_info_reg.cc` — +3 flags
- `src/runtime/feature/platform/mc62cm12a/dev_info_reg.cc` — +3 flags
- `src/runtime/feature/platform/910_96/dev_info_reg.cc` — +3 flags
- `src/runtime/feature/platform/xpu/dev_info_reg.cc` — +1 flag
- `src/runtime/feature/platform/910_B_93/dev_info_reg.cc` — +2 flags
- `src/runtime/feature/platform/mini_v3/dev_info_reg.cc` — +2 flags
- `src/runtime/feature/platform/tiny/dev_info_reg.cc` — +2 flags
- `src/runtime/feature/platform/kirinx90/dev_info_reg.cc` — +2 flags
- `src/runtime/feature/platform/kirin9030/dev_info_reg.cc` — +2 flags
- `src/runtime/feature/platform/as31xm1/dev_info_reg.cc` — +2 flags

### Net change: +42 lines production code across 15 files
