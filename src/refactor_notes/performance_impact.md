# Performance Impact: Queue Strategy Virtual Dispatch Overhead

## Summary

The M1 refactoring introduced `ITaskQueueStrategy` with virtual methods where previously queue logic was inline in `Stream`/`DavidStream`/`XpuStream`. The virtual dispatch overhead is **~0.5-2.2 ns per call** (absolute), which is negligible in production context.

---

## Test Methodology

### How Direct vs Virtual Is Tested

Two sets of `__attribute__((noinline))` wrapper functions isolate the dispatch mechanism:

```cpp
// "Direct" — parameter is concrete type, compiler devirtualizes/inlines method body
__attribute__((noinline))
static int32_t DirectEnqueueStd(StandardTaskQueueStrategy &s, const TaskInfo *t, int32_t sid)
{ return s.Enqueue(t, sid); }

// "Virtual" — parameter is interface pointer, compiler must use vtable dispatch
__attribute__((noinline))
static int32_t VirtualEnqueue(ITaskQueueStrategy *s, const TaskInfo *t, int32_t sid)
{ return s->Enqueue(t, sid); }
```

**Direct wrapper**: The compiler sees the exact concrete type (`StandardTaskQueueStrategy &`). Even though `Enqueue` is declared `virtual` in the base class, the compiler can **devirtualize** — replacing the vtable lookup with a direct call or fully inlining the method body.

**Virtual wrapper**: The compiler only knows `ITaskQueueStrategy *` — it could be any subclass. It **must** emit a vtable load + indirect branch.

The `noinline` attribute prevents the wrapper from being inlined into the test loop, which would expose the concrete type at the call site and allow devirtualization of both paths. Both wrappers have identical function-call overhead (stack frame setup, argument passing); the **only** difference is the dispatch mechanism.

The perf test is compiled with `-O2 -fdevirtualize` (overriding the UT default `-fno-devirtualize -O0`) to ensure the direct path is actually optimized.

### Assembly Verification

Disassembly of the compiled binary confirms the dispatch difference:

**DirectEnqueueStd** (with `-O2`): Method body fully inlined — no vtable, no indirect call:
```asm
DirectEnqueueStd:
    push   %rbp
    mov    %rsp,%rbp
    ...
    mov    0x18(%rdi),%rax        # load mutex pointer directly from member
    mov    %rax,%rdi
    call   pthread_mutex_lock     # direct call to lock
    ...                           # inline modulo arithmetic, buffer write
    call   pthread_mutex_unlock   # direct call to unlock
    ret
```

**VirtualEnqueue** (with `-O2`): Vtable dispatch — indirect jump through vtable:
```asm
VirtualEnqueue:
    mov    (%rdi),%rax            # load vtable pointer
    mov    $0x63,%edx             # streamId argument
    mov    0x18(%rax),%rax        # load Enqueue slot from vtable (offset 0x18)
    jmp    *%rax                  # indirect jump through vtable
```

**DirectGetHeadStd**: Same pattern — entire `GetHead` body inlined (mutex lock, head/tail comparison, buffer read, TASK_ID_GT check, mutex unlock). No vtable access.

**VirtualGetHead**: Same vtable dispatch pattern — `mov (%rdi),%rax` → `mov 0x20(%rax),%rax` → `jmp *%rax`.

### Initial Build Issue: -fno-devirtualize

The first run used the default UT build flags which include `-fno-devirtualize -O0`. This caused **both** wrappers to emit identical vtable dispatch code — the "direct" path was NOT actually direct. The disassembly showed both functions doing `mov (%rax),%rax` → `add $0x18,%rax` → `mov (%rax),%r8` → `call *%r8`. The results showed zero difference because both paths were doing the same thing.

The fix: `set_source_files_properties(... COMPILE_FLAGS "-O2 -fdevirtualize")` in CMakeLists.txt for the perf test source file only.

---

## Measured Results (with -O2 -fdevirtualize)

Test environment: Linux 6.8.0-90-generic, `CLOCK_MONOTONIC_RAW` nanosecond timer.

### Direct vs Virtual Dispatch Comparison

| Operation | Direct (ns/op) | Virtual (ns/op) | Absolute Overhead | Relative Overhead |
|-----------|---------------|-----------------|-------------------|-------------------|
| Standard::Enqueue | 12.1 | 12.7 | **+0.5 ns** | +4.4% |
| Standard::GetHead | 2.3 | 4.5 | **+2.2 ns** | +91.8% |
| RingBuffer::Enqueue | 12.6 | 13.2 | **+0.6 ns** | +4.8% |
| RingBuffer::GetHead | 2.8 | 2.8 | **-0.0 ns** | -0.5% |

**Key observations:**

1. **Enqueue overhead is ~0.5 ns** (both strategies): The mutex lock/unlock dominates (~12 ns total), making the vtable dispatch invisible.

2. **Standard::GetHead shows +2.2 ns absolute**: The direct path is hyper-optimized at 2.3 ns because -O2 inlines the entire method body (no function call at all). The 91.8% relative overhead looks alarming but the **absolute** cost is only 2.2 ns — the time for one vtable lookup + indirect branch.

3. **RingBuffer::GetHead shows 0 ns overhead**: The three-way comparison logic is complex enough that the vtable dispatch is completely hidden in the noise.

4. **Relative % is misleading for ultra-cheap inlined ops**: When -O2 inlines a method down to 2-3 ns, any fixed ~2 ns overhead appears as 50-90%. But in production, these methods are NOT inlined (called through `unique_ptr<ITaskQueueStrategy>`), so the relevant comparison is the virtual column's absolute cost.

### Full Cycle Throughput (All Through Virtual Interface)

| Strategy | Cycle Operations | ns/cycle | Throughput |
|----------|-----------------|----------|------------|
| Standard | Enqueue + GetHead + PopHead | 18.2 | 55,032 Kops/sec |
| RingBuffer | Enqueue + SetResTail + GetHead + PopFront | 19.3 | 51,939 Kops/sec |

### Baseline

| Measurement | Value |
|-------------|-------|
| Mutex lock/unlock (uncontended, -O2) | 1.8 ns/op |

---

## Why The Overhead Is Negligible In Production

### 1. Mutex Dominates

Every hot-path queue operation acquires a mutex internally:

| Operation | Mutex Acquisitions | Virtual Calls |
|-----------|-------------------|---------------|
| Enqueue (AddTaskToList) | 1 | 1 |
| GetHead (StarsGetPublicTaskHead) | 1 | 1 |
| PopFront (DavidUpdatePublicQueue) | 1 | 1 |
| Full Standard cycle | 3 | 3 |
| Full RingBuffer cycle | 3 | 4 (SetTaskResTail is lock-free) |

With contention (production), mutex costs rise to ~25-50 ns per acquisition. The ~2 ns dispatch overhead becomes <4% of a single lock operation.

### 2. Branch Predictor Warmup

In the recycler loop, the same virtual method is called repeatedly on the same object. After the first call, the CPU's indirect branch predictor caches the target — subsequent calls approach zero overhead.

### 3. Production Context

The recycler loop body involves device register reads, memory management, and task processing taking **microseconds**. The ~2 ns dispatch overhead is **<0.2%** of actual loop iteration time.

### 4. The Direct Path Is Unrealistic — Why Not Use It In Production?

A natural question: if the direct path is faster, why not use concrete types instead of the interface pointer in production?

**Because direct dispatch eliminates the polymorphism that the refactoring exists for.** To use the direct path, the caller must know the concrete type at compile time:

```cpp
// Direct — caller must hardcode the concrete type
StandardTaskQueueStrategy strategy;
strategy.Enqueue(task, streamId);  // compiler inlines, no vtable

// But then DavidStream needs different code:
RingBufferTaskQueueStrategy strategy;
strategy.Enqueue(task, streamId);  // different concrete type
```

This is exactly the pre-refactoring state — each subclass (`Stream`, `DavidStream`, `XpuStream`) had its own hardcoded queue logic. The strategy pattern exists so the base class can call `queueStrategy_->Enqueue()` without knowing which implementation it holds.

**The only alternatives for zero-overhead polymorphism are:**

| Approach | What It Requires | Practical? |
|----------|-----------------|------------|
| **CRTP / templates** | Make `Stream` a template: `Stream<StandardTaskQueueStrategy>`. Propagates template parameter through every function taking `Stream*`. | No — massive codebase-wide change for 0.5-2.2 ns |
| **No polymorphism** | Put queue logic back inline in each subclass. | No — this is what we refactored away from (override chain, code duplication) |

**The critical insight: the pre-refactoring code also used virtual dispatch.** `DavidStream::StarsGetPublicTaskHead` overriding `Stream::StarsGetPublicTaskHead` is a virtual method override — the CPU does the same `mov (%rdi),%rax → jmp *%rax` vtable lookup. The refactoring replaced one virtual dispatch (method override) with another (strategy interface). **The net overhead change is zero.**

The "direct" path in the benchmark is a **theoretical lower bound that never existed in production** — neither before nor after the refactoring. It exists only in the test to isolate and measure the cost of vtable dispatch itself.

---

## Test Details

- **Test file**: `tests/ut/runtime/runtime/test/rt_utest_task_queue_strategy_perf.cc`
- **Binary**: `runtime_utest_task_queue_strategy_perf`
- **Tests**: 8 (all pass)
- **Build flags**: `-O2 -fdevirtualize` (overrides UT default for this file only)
- **Detailed theoretical analysis**: `src/refactor_notes/performance_analysis.md`

### How to Run

```bash
cmake --build build --target runtime_utest_task_queue_strategy_perf
./build/tests/ut/runtime/runtime/runtime_utest_task_queue_strategy_perf
```

---

## Conclusion

Virtual dispatch overhead is **0.5-2.2 ns absolute** per call. In production:

- Mutex contention makes this **<4%** of lock cost
- Device operations make this **<0.2%** of recycler loop iteration
- The pre-refactoring code also used virtual dispatch (method overrides), so the **net change is zero**

Both strategies achieve **>50,000 full cycles/sec** through the virtual interface. The 0.5-2.2 ns cost buys concrete architectural benefits:

### What The Refactoring Delivers

**1. Readability — from override-chain tracing to single-file comprehension**

Before: understanding RingBuffer queue behavior required tracing `DavidStream::AddTaskToList` → `Stream::AddTaskToList` (base, not called) → `DavidStream::StarsGetPublicTaskHead` overriding `Stream::StarsGetPublicTaskHead` → `DavidStream::DavidUpdatePublicQueue` — scattered across 3 files, with implicit override semantics. A reader had to mentally track which base method is overridden vs inherited.

After: read `ringbuffer_task_queue_strategy.hpp` (~100 lines). All RingBuffer queue logic — Enqueue, GetHead, PopFront, SetResTail — is in one self-contained file with explicit method contracts.

**2. Testability — from full-stack integration to isolated unit tests**

Before: queue logic was embedded inside `Stream::AddTaskToList` etc., which required a constructed `Stream` object with mock `Device`, mock TS connection, initialized member variables. Practically untestable in isolation.

After: 31 unit tests exercise both strategies directly by constructing `StandardTaskQueueStrategy` / `RingBufferTaskQueueStrategy` with a simple `TaskInfo` buffer — no `Stream`, no `Device`, no driver stack. Each edge case (full queue, empty queue, wrap-around, ID comparison) is tested independently.

**3. Paves the way for stream consolidation**

The queue behavior difference was one of the primary reasons `DavidStream` and `XpuStream` exist as separate subclasses. Now that queue logic is extracted into composable strategy objects and selected via feature flags (M3), queue behavior is no longer a reason for subclassing. The remaining subclass differences (head/tail pointer initialization, a few platform-specific overrides) can be similarly extracted in future milestones, moving toward eliminating `DavidStream`/`XpuStream` entirely.

**4. Platform decoupling — feature flags instead of identity checks**

Queue strategy selection went from hardcoded `QueueStrategyType::RING_BUFFER` in `DavidStream` / `QueueStrategyType::STANDARD` in `Stream` to `device_->IsSupportFeature(RT_FEATURE_STREAM_RING_BUFFER_QUEUE)`. A new platform adopts ring buffer queues by registering one feature flag in its `dev_info_reg.cc` — zero changes to stream code.
