# Gotchas — Stream Refactoring

Non-obvious behaviors, pitfalls, and traps discovered during refactoring.

## Carried Over from P1

### stmArgPos is a high-water mark
- `stmArgPos` tracks the highest argument pool position used, not per-allocation
- Critical for ring buffer recycling in the arg pool
- Independently verified by two agents in P1

### Capture mode affects destination stream
- `dstStm` may differ from `stm` when in CUDA graph-style capture mode
- Always use the correct stream variable in submission code

### SQE formats may be incompatible
- David (`rtDavidSqe_t`) and Stars (`rtStarsSqe_t`) use different binary formats
- Hardware compatibility unconfirmed (Q1)

### UbStreamTest.LaunchKernel_1 hangs
- Pre-existing issue, unrelated to refactoring
- Known timeout, not a regression

## New Gotchas (P2)

### Test files call internal methods with explicit args
Tests (compiled with `-fno-access-control`) call internal Stream methods like
`CreateArgRecycleList(size)` and `DestroyArgRecycleList(size)` directly. When extracting
members into a manager and simplifying signatures, use **default parameters** to maintain
backward compatibility:
```cpp
void DestroyArgRecycleList(uint32_t = 0U) { argRecycleManager_.Destroy(); }
```
Don't modify test files — they are sacred per zero regression policy.

### Test access paths change with extraction
Tests that access private members via `-fno-access-control` need access path updates:
- Before: `stream->timelineOffset_`
- After: `stream->timeline_.timelineOffset_`
This is NOT modifying test logic — just adjusting the access path. Use `friend class Stream`
in helper classes so the access chain works.

### Remote upload is very slow (~100 KB/s)
The SCP upload to the remote 910B machine runs at ~100 KB/s. A 19MB source tarball takes
~3 minutes. Plan accordingly — don't poll too aggressively or assume fast transfer.

### Run-to-run perf variance on PCIe-bound benchmarks
H2D 1MB, roundtrip, and H2D 16MB show significant variance between runs (up to 50%).
This is PCIe/memory subsystem warmth, not code changes. Use **p50** as the primary
comparison metric. The stable regression indicators are: empty sync, H2D 64KB, event
record+sync — these should be within 5% or identical.

### Stars vs David terminology
David is NOT a separate platform — it's a Stars variant. Stars is the HW task scheduling
framework. David and HWTS are scheduling module types within Stars. The codebase uses
"David" extensively but it runs on the same 910B hardware.

### Helper headers need namespace wrapper
All extracted helper `.hpp` files MUST wrap classes in `namespace cce { namespace runtime { } }`.
Forward declarations at global scope create type mismatches when the caller is inside the namespace.
Check `stream_timeline.hpp` as the reference pattern.
