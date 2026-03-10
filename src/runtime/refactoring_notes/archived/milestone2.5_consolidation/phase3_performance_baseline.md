# M2.5 Phase 3: Performance Baseline

**Date:** 2026-02-05  
**Author:** claude_coder (OpenClaw)

---

## Purpose

Establish kernel launch latency benchmarks before M3 to detect any performance regressions from the unified pipeline.

---

## Metrics Required

### Primary Metrics

| Metric | Description | Target |
|--------|-------------|--------|
| **Kernel launch latency (p50)** | Median time from API call to task queued | < baseline |
| **Kernel launch latency (p99)** | 99th percentile | < baseline + 10% |
| **Pipeline overhead** | Time in TaskSubmitPipeline vs direct DavidSendTask | < 500ns |

### Secondary Metrics

| Metric | Description | Notes |
|--------|-------------|-------|
| Memcpy async latency | Time to queue memcpy | Less critical than kernel |
| Event record latency | Time to queue event | Less critical |
| Stream sync latency | End-to-end sync time | Dominated by HW execution |

---

## Measurement Approach

### Option A: High-Resolution Timer (Recommended)

```cpp
#include <chrono>

// Use steady_clock for monotonic measurements
auto start = std::chrono::steady_clock::now();
rtKernelLaunch(...);  // Or direct DavidSendTask
auto end = std::chrono::steady_clock::now();

auto latency_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
```

**Pros:** Portable, ~10ns resolution on modern Linux  
**Cons:** May not capture cache effects on first calls

### Option B: TSC (rdtsc)

```cpp
static inline uint64_t rdtsc() {
    uint32_t lo, hi;
    __asm__ volatile ("rdtsc" : "=a"(lo), "=d"(hi));
    return ((uint64_t)hi << 32) | lo;
}
```

**Pros:** ~1ns resolution, minimal overhead  
**Cons:** TSC frequency varies; need calibration

### Option C: perf_event

```cpp
#include <linux/perf_event.h>
// Use PERF_COUNT_HW_CPU_CYCLES for cycle-accurate timing
```

**Pros:** Hardware counters, no TSC calibration needed  
**Cons:** Requires elevated privileges

**Recommendation:** Use `steady_clock` for simplicity. Reserve rdtsc for detailed investigation if needed.

---

## Benchmark Design

### Benchmark 1: Kernel Launch Latency

```cpp
// Pseudo-code — actual implementation requires hardware
void BenchmarkKernelLaunchLatency() {
    constexpr int WARMUP = 100;
    constexpr int ITERATIONS = 10000;
    
    std::vector<int64_t> latencies;
    latencies.reserve(ITERATIONS);
    
    // Setup: create stream, allocate kernel args
    rtStream_t stream;
    rtStreamCreate(&stream, 0);
    
    // ... kernel setup ...
    
    // Warmup (populate caches, JIT, etc.)
    for (int i = 0; i < WARMUP; ++i) {
        rtKernelLaunch(func, gridDim, blockDim, args, argsSize, nullptr, stream);
        rtStreamSynchronize(stream);
    }
    
    // Measurement
    for (int i = 0; i < ITERATIONS; ++i) {
        auto start = std::chrono::steady_clock::now();
        rtKernelLaunch(func, gridDim, blockDim, args, argsSize, nullptr, stream);
        auto end = std::chrono::steady_clock::now();
        
        latencies.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count());
        
        // Sync periodically to avoid queue buildup
        if (i % 100 == 0) rtStreamSynchronize(stream);
    }
    
    // Compute statistics
    std::sort(latencies.begin(), latencies.end());
    int64_t p50 = latencies[ITERATIONS / 2];
    int64_t p99 = latencies[ITERATIONS * 99 / 100];
    int64_t mean = std::accumulate(latencies.begin(), latencies.end(), 0LL) / ITERATIONS;
    
    printf("Kernel Launch Latency:\n");
    printf("  Mean: %lld ns\n", mean);
    printf("  P50:  %lld ns\n", p50);
    printf("  P99:  %lld ns\n", p99);
}
```

### Benchmark 2: Pipeline Overhead (A/B Test)

```cpp
// Compare: direct DavidSendTask vs TaskSubmitPipeline
void BenchmarkPipelineOverhead() {
    // Path A: Direct DavidSendTask (current David hot path)
    // Measure: AllocTaskInfo + DavidSendTask
    
    // Path B: TaskSubmitPipeline (M3 target)
    // Measure: Pipeline::Submit (which internally calls DavidSendTask)
    
    // Overhead = Path B - Path A
    // Target: < 500ns (pipeline bookkeeping cost)
}
```

### Benchmark 3: Comparison Matrix

| Path | Current State | After M3 | Expected Delta |
|------|---------------|----------|----------------|
| Stars kernel | Pipeline | Pipeline | 0 (unchanged) |
| David kernel (hot) | DavidSendTask | DavidSubmitPipeline | < 500ns |
| David kernel (Context) | Pipeline | Pipeline | 0 (unchanged) |
| Stars memcpy | Pipeline | Pipeline | 0 (unchanged) |
| David memcpy | DavidSendTask | DavidSubmitPipeline | < 500ns |

---

## Execution Environment

### Requirements

- David NPU hardware (or accurate simulator)
- Controlled environment (no other workloads)
- Multiple runs to account for variance

### Test Matrix

| Platform | Device | Status |
|----------|--------|--------|
| David | Ascend 910B | Primary target |
| Stars | Ascend 310P | Secondary (control) |
| DC | Ascend 910A | Optional |

---

## Current Baseline (Pre-M3)

### Status: NOT YET MEASURED

**Reason:** Benchmarks require NPU hardware. This document defines what to measure; actual measurement deferred to hardware availability.

### Expected Baseline (from M1 Phase 2 analysis)

From `milestone1_stream_trimdown/01_sqe_builder_breakup/phase2_implementation.md`:

> Composition-by-value with forwarding inlines has zero overhead in optimized builds. Expect ~0-5ns additional latency from vtable dispatch in pipeline.

### M1 Measured Improvement

From `milestone1_stream_trimdown/README.md`:

> Performance: ~455-600ns improvement from eliminating redundant operations

This suggests the pipeline is already net-positive on performance.

---

## Action Items

| # | Task | Owner | Status |
|---|------|-------|--------|
| 1 | Design benchmark (this doc) | claude_coder | ✅ Complete |
| 2 | Implement benchmark harness | TBD | 🔜 Pending |
| 3 | Run on David hardware | TBD | 🔜 Pending |
| 4 | Establish baseline numbers | TBD | 🔜 Pending |
| 5 | Re-run after M3 | TBD | 🔜 Pending |

---

## Risk Assessment

### If benchmarks show regression:

1. **< 100ns regression:** Acceptable. Proceed with M3.
2. **100-500ns regression:** Investigate. Look for optimization opportunities in pipeline.
3. **> 500ns regression:** Pause M3. Profile and fix before proceeding.

### Likely causes of regression:

- Extra vtable dispatch (pipeline → builder → hardware)
- Lock acquisition in pipeline (already present in DavidSendTask, but different mutex)
- Additional validation/logging

### Mitigation strategies:

- Inline hot path functions
- Use `[[likely]]`/`[[unlikely]]` hints
- Profile-guided optimization
- Consider `DavidSubmitPipeline::FastPath()` for zero-overhead kernel launch

---

## Conclusion

**Benchmark design complete. Execution requires NPU hardware.**

The design is ready. When hardware is available:
1. Implement the benchmark harness
2. Measure baseline (current state with DavidSendTask)
3. Keep for M3 comparison

Without baseline numbers, we accept M3 risk that pipeline overhead is acceptable based on M1 analysis (which showed net improvement, not regression).
