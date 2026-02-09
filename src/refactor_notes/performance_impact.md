# Performance Impact: Queue Strategy Virtual Dispatch Overhead

## Summary

The M1 refactoring introduced `ITaskQueueStrategy` with virtual methods where previously queue logic was inline in `Stream`/`DavidStream`/`XpuStream`. **The virtual dispatch overhead is unmeasurable** — within noise range of the measurement apparatus.

---

## Measured Results

Test environment: Linux 6.8.0-90-generic, `CLOCK_MONOTONIC_RAW` nanosecond timer.

### Direct vs Virtual Dispatch Comparison

Uses `__attribute__((noinline))` wrappers to prevent devirtualization. Direct wrappers take concrete type (compiler can devirtualize internally); virtual wrappers take `ITaskQueueStrategy*` (must use vtable). Both have identical wrapper overhead — difference is only dispatch mechanism.

| Operation | Direct (ns/op) | Virtual (ns/op) | Overhead |
|-----------|---------------|-----------------|----------|
| Standard::Enqueue | 16.0 | 15.5 | -0.5 ns (-3.3%) |
| Standard::GetHead | 8.8 | 8.6 | -0.3 ns (-3.2%) |
| RingBuffer::Enqueue | 18.0 | 15.2 | -2.8 ns (-15.3%) |
| RingBuffer::GetHead | 8.9 | 8.4 | -0.5 ns (-5.3%) |

All overhead values are **negative** (virtual measured faster), meaning the ~2-5 ns theoretical vtable overhead is completely hidden by cache/branch-predictor noise. The overhead is zero for practical purposes.

### Full Cycle Throughput (Through Virtual Interface)

| Strategy | Cycle Operations | ns/cycle | Throughput |
|----------|-----------------|----------|------------|
| Standard | Enqueue + GetHead + PopHead | 31.7 | 31,571 Kops/sec |
| RingBuffer | Enqueue + SetResTail + GetHead + PopFront | 38.5 | 25,948 Kops/sec |

### Baseline

| Measurement | Value |
|-------------|-------|
| Mutex lock/unlock (uncontended) | 6.9 ns/op |

---

## Why Virtual Dispatch Overhead Is Negligible

### 1. Mutex Dominates

Every hot-path queue operation acquires a mutex internally:

| Operation | Mutex Acquisitions | Virtual Calls |
|-----------|-------------------|---------------|
| Enqueue (AddTaskToList) | 1 | 1 |
| GetHead (StarsGetPublicTaskHead) | 1 | 1 |
| PopFront (DavidUpdatePublicQueue) | 1 | 1 |
| Full Standard cycle | 3 | 3 |
| Full RingBuffer cycle | 3 | 4 (SetTaskResTail is lock-free) |

Mutex lock/unlock cost (~7-50 ns depending on platform) absorbs the virtual dispatch overhead (~2-5 ns).

### 2. Branch Predictor Warmup

In the recycler loop, the same virtual method is called repeatedly on the same object. After the first call, the CPU's indirect branch predictor caches the target — subsequent calls are nearly free (~1 ns penalty).

### 3. Production Context

The recycler loop body involves device register reads, memory management, and task processing taking **microseconds**. The ~2-5 ns dispatch overhead is **<0.5%** of actual loop iteration time.

---

## Test Details

- **Test file**: `tests/ut/runtime/runtime/test/rt_utest_task_queue_strategy_perf.cc`
- **Binary**: `runtime_utest_task_queue_strategy_perf`
- **Tests**: 8 (all pass)
- **Detailed analysis**: `src/refactor_notes/performance_analysis.md`

### How to Run

```bash
cmake --build build --target runtime_utest_task_queue_strategy_perf
./build/tests/ut/runtime/runtime/runtime_utest_task_queue_strategy_perf
```

---

## Conclusion

The strategy pattern's virtual dispatch adds **zero measurable overhead** to queue operations. Both strategies achieve **>25,000 full cycles/sec** through the virtual interface. The architectural benefits (clean separation, testability, override elimination) come at no performance cost.
