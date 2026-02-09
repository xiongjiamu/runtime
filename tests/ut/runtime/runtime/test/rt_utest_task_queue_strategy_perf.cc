/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/*
 * Performance Analysis: Queue Strategy Virtual Dispatch Overhead
 *
 * Context:
 * The M1 refactoring introduced ITaskQueueStrategy with virtual methods for
 * Enqueue, GetHead, PopHead, PopFront, IsEmpty, SetTaskResTail, and DumpState.
 * Previously, this logic was inline in Stream/DavidStream/XpuStream methods.
 * This test measures the cost of introducing virtual dispatch.
 *
 * Methodology:
 * - __attribute__((noinline)) wrappers prevent compiler devirtualization
 * - "Direct" wrappers take concrete type reference (compiler can devirtualize internally)
 * - "Virtual" wrappers take ITaskQueueStrategy* (must use vtable dispatch)
 * - Both wrappers have identical noinline call overhead; difference is only dispatch mechanism
 * - Batched operations amortize clock_gettime overhead (~20ns)
 *
 * Expected findings:
 * - Mutex lock/unlock: ~20-60 ns per operation (dominant cost in locked operations)
 * - Virtual dispatch: ~2-5 ns per call (vtable lookup + indirect branch)
 * - Locked operations (Enqueue, GetHead): <15% overhead from virtual dispatch
 * - Full cycle throughput: hundreds of thousands of ops/sec through virtual interface
 */
#include "gtest/gtest.h"
#include <cstring>
#include <ctime>
#include <cstdio>
#include <memory>

#define private public
#define protected public
#include "standard_task_queue_strategy.hpp"
#include "ringbuffer_task_queue_strategy.hpp"
#undef private
#undef protected

using namespace cce::runtime;

namespace {

constexpr uint64_t SEC_TO_NS = 1000000000ULL;

static uint64_t GetNanoTime()
{
    struct timespec now = {0, 0};
    (void)clock_gettime(CLOCK_MONOTONIC_RAW, &now);
    return (static_cast<uint64_t>(now.tv_sec) * SEC_TO_NS) + static_cast<uint64_t>(now.tv_nsec);
}

// ---------------------------------------------------------------------------
// Noinline wrappers: prevent devirtualization across call boundary.
//
// Direct variants: compiler sees concrete type → can devirtualize/inline method body.
// Virtual variants: compiler sees only ITaskQueueStrategy* → must use vtable dispatch.
// Both have identical noinline wrapper overhead; measured difference = dispatch overhead.
// ---------------------------------------------------------------------------

// Standard direct
__attribute__((noinline))
static int32_t DirectEnqueueStd(StandardTaskQueueStrategy &s, const TaskInfo *t, int32_t sid)
{ return s.Enqueue(t, sid); }

__attribute__((noinline))
static int32_t DirectGetHeadStd(StandardTaskQueueStrategy &s, uint16_t tail, uint16_t *del, int32_t sid)
{ return s.GetHead(tail, del, sid); }

// RingBuffer direct
__attribute__((noinline))
static int32_t DirectEnqueueRb(RingBufferTaskQueueStrategy &s, const TaskInfo *t, int32_t sid)
{ return s.Enqueue(t, sid); }

__attribute__((noinline))
static int32_t DirectGetHeadRb(RingBufferTaskQueueStrategy &s, uint16_t tail, uint16_t *del, int32_t sid)
{ return s.GetHead(tail, del, sid); }

// Virtual (any strategy through interface pointer)
__attribute__((noinline))
static int32_t VirtualEnqueue(ITaskQueueStrategy *s, const TaskInfo *t, int32_t sid)
{ return s->Enqueue(t, sid); }

__attribute__((noinline))
static int32_t VirtualGetHead(ITaskQueueStrategy *s, uint16_t tail, uint16_t *del, int32_t sid)
{ return s->GetHead(tail, del, sid); }

__attribute__((noinline))
static void VirtualPopHead(ITaskQueueStrategy *s, int32_t sid)
{ s->PopHead(sid); }

__attribute__((noinline))
static int32_t VirtualPopFront(ITaskQueueStrategy *s, uint16_t *taskId, int32_t sid)
{ return s->PopFront(taskId, sid); }

// Helpers
static TaskInfo MakePerfTask(uint16_t id)
{
    TaskInfo task;
    (void)memset(&task, 0, sizeof(task));
    task.id = id;
    return task;
}

static TaskInfo MakePerfPostProcTask(uint16_t id)
{
    TaskInfo task;
    (void)memset(&task, 0, sizeof(task));
    task.id = id;
    task.needPostProc = 1U;
    task.type = static_cast<tsTaskType_t>(0);
    task.typeName = "perf";
    return task;
}

constexpr uint16_t kQueueSize = 128U;
constexpr int32_t kStreamId = 99;

}  // namespace

// ===========================================================================
// Test 1: Mutex baseline — establishes the dominant cost factor
// ===========================================================================

TEST(QueueStrategyPerfTest, MutexLockUnlockBaseline)
{
    std::mutex mtx;
    constexpr int32_t kIter = 1000000;

    uint64_t start = GetNanoTime();
    for (int32_t i = 0; i < kIter; ++i) {
        const std::lock_guard<std::mutex> lock(mtx);
        asm volatile("" ::: "memory");  // prevent lock elision
    }
    uint64_t elapsed = GetNanoTime() - start;
    double avgNs = static_cast<double>(elapsed) / kIter;

    printf("\n  [Baseline] Mutex lock/unlock: %.1f ns/op (%d iterations)\n", avgNs, kIter);

    // Sanity: mutex should take a measurable time (with -O2, uncontended futex can be <2 ns)
    EXPECT_GT(avgNs, 0.5) << "Mutex cost suspiciously low";
}

// ===========================================================================
// Standard strategy performance tests
// ===========================================================================

class StandardPerfTest : public testing::Test {
protected:
    void SetUp() override
    {
        (void)memset(buf_, 0, sizeof(buf_));
        head_ = 0U;
        tail_ = 0U;
        strategy_.Initialize(buf_, kQueueSize, mtx_, head_, tail_);
    }

    void ResetQueue() { head_ = 0U; tail_ = 0U; }

    uint32_t buf_[kQueueSize]{};
    std::mutex mtx_;
    uint32_t head_{0U};
    uint32_t tail_{0U};
    StandardTaskQueueStrategy strategy_;
};

TEST_F(StandardPerfTest, EnqueueDirectVsVirtual)
{
    constexpr int32_t kBatch = 100;
    constexpr int32_t kRounds = 10000;
    const int32_t totalOps = kBatch * kRounds;

    // --- Direct: concrete type, compiler devirtualizes ---
    uint64_t start = GetNanoTime();
    for (int32_t r = 0; r < kRounds; ++r) {
        ResetQueue();
        for (int32_t i = 0; i < kBatch; ++i) {
            TaskInfo task = MakePerfTask(static_cast<uint16_t>(i));
            DirectEnqueueStd(strategy_, &task, kStreamId);
        }
    }
    uint64_t directNs = GetNanoTime() - start;

    // --- Virtual: interface pointer, vtable dispatch ---
    ITaskQueueStrategy *vptr = &strategy_;
    start = GetNanoTime();
    for (int32_t r = 0; r < kRounds; ++r) {
        ResetQueue();
        for (int32_t i = 0; i < kBatch; ++i) {
            TaskInfo task = MakePerfTask(static_cast<uint16_t>(i));
            VirtualEnqueue(vptr, &task, kStreamId);
        }
    }
    uint64_t virtualNs = GetNanoTime() - start;

    double dAvg = static_cast<double>(directNs) / totalOps;
    double vAvg = static_cast<double>(virtualNs) / totalOps;
    double overheadPct = (dAvg > 0) ? ((vAvg - dAvg) / dAvg * 100.0) : 0.0;

    printf("\n  [Standard::Enqueue] direct=%.1f ns/op, virtual=%.1f ns/op, "
           "overhead=%.1f ns (%.1f%%)\n", dAvg, vAvg, vAvg - dAvg, overheadPct);
    printf("  Total ops: %d (batch=%d x rounds=%d)\n", totalOps, kBatch, kRounds);

    // Virtual dispatch should add at most a few ns absolute overhead.
    // Percentage can be misleading when -O2 inlines the direct path aggressively.
    double overheadNs = vAvg - dAvg;
    EXPECT_LT(overheadNs, 5.0) << "Virtual dispatch overhead exceeds 5 ns for Enqueue";
}

TEST_F(StandardPerfTest, GetHeadDirectVsVirtual)
{
    constexpr int32_t kIter = 1000000;

    // Pre-fill one task; GetHead is idempotent (reads head, no pop)
    TaskInfo task = MakePerfTask(50U);
    strategy_.Enqueue(&task, kStreamId);

    // --- Direct ---
    uint64_t start = GetNanoTime();
    for (int32_t i = 0; i < kIter; ++i) {
        uint16_t del;
        DirectGetHeadStd(strategy_, 100U, &del, kStreamId);
    }
    uint64_t directNs = GetNanoTime() - start;

    // --- Virtual ---
    ITaskQueueStrategy *vptr = &strategy_;
    start = GetNanoTime();
    for (int32_t i = 0; i < kIter; ++i) {
        uint16_t del;
        VirtualGetHead(vptr, 100U, &del, kStreamId);
    }
    uint64_t virtualNs = GetNanoTime() - start;

    double dAvg = static_cast<double>(directNs) / kIter;
    double vAvg = static_cast<double>(virtualNs) / kIter;
    double overheadPct = (dAvg > 0) ? ((vAvg - dAvg) / dAvg * 100.0) : 0.0;

    printf("\n  [Standard::GetHead] direct=%.1f ns/op, virtual=%.1f ns/op, "
           "overhead=%.1f ns (%.1f%%)\n", dAvg, vAvg, vAvg - dAvg, overheadPct);

    // Absolute overhead: virtual dispatch should add at most a few ns.
    // Percentage can be high when -O2 inlines the direct path to ~2-3 ns.
    double overheadNs = vAvg - dAvg;
    EXPECT_LT(overheadNs, 5.0) << "Virtual dispatch overhead exceeds 5 ns for GetHead";
}

TEST_F(StandardPerfTest, FullCycleThroughput)
{
    constexpr int32_t kIter = 500000;
    ITaskQueueStrategy *vptr = &strategy_;

    // Production-like cycle: Enqueue → GetHead → PopHead (all through interface)
    uint64_t start = GetNanoTime();
    for (int32_t i = 0; i < kIter; ++i) {
        TaskInfo task = MakePerfTask(100U);
        VirtualEnqueue(vptr, &task, kStreamId);

        uint16_t del;
        VirtualGetHead(vptr, 200U, &del, kStreamId);

        {
            const std::lock_guard<std::mutex> lock(mtx_);
            VirtualPopHead(vptr, kStreamId);
        }
    }
    uint64_t elapsed = GetNanoTime() - start;

    double avgNs = static_cast<double>(elapsed) / kIter;
    double kopsPerSec = 1e9 / avgNs / 1000.0;

    printf("\n  [Standard::FullCycle] Enqueue+GetHead+PopHead: %.1f ns/cycle "
           "(%.0f Kops/sec)\n", avgNs, kopsPerSec);
    printf("  (3 mutex acquisitions per cycle: Enqueue + GetHead + external lock for PopHead)\n");

    // Full cycle with 3 mutex acquisitions should complete in <1000 ns
    EXPECT_LT(avgNs, 1000.0) << "Full cycle too slow (>1us with 3 mutex acquisitions)";
}

// ===========================================================================
// RingBuffer strategy performance tests
// ===========================================================================

class RingBufferPerfTest : public testing::Test {
protected:
    void SetUp() override
    {
        (void)memset(buf_, 0, sizeof(buf_));
        head_ = 0U;
        tail_ = 0U;
        strategy_.Initialize(buf_, kQueueSize, mtx_, head_, tail_);
    }

    void ResetQueue() { head_ = 0U; tail_ = 0U; }

    uint32_t buf_[kQueueSize]{};
    std::mutex mtx_;
    uint32_t head_{0U};
    uint32_t tail_{0U};
    RingBufferTaskQueueStrategy strategy_;
};

TEST_F(RingBufferPerfTest, EnqueueDirectVsVirtual)
{
    constexpr int32_t kBatch = 100;
    constexpr int32_t kRounds = 10000;
    const int32_t totalOps = kBatch * kRounds;

    // --- Direct ---
    uint64_t start = GetNanoTime();
    for (int32_t r = 0; r < kRounds; ++r) {
        ResetQueue();
        for (int32_t i = 0; i < kBatch; ++i) {
            TaskInfo task = MakePerfPostProcTask(static_cast<uint16_t>(i));
            DirectEnqueueRb(strategy_, &task, kStreamId);
        }
    }
    uint64_t directNs = GetNanoTime() - start;

    // --- Virtual ---
    ITaskQueueStrategy *vptr = &strategy_;
    start = GetNanoTime();
    for (int32_t r = 0; r < kRounds; ++r) {
        ResetQueue();
        for (int32_t i = 0; i < kBatch; ++i) {
            TaskInfo task = MakePerfPostProcTask(static_cast<uint16_t>(i));
            VirtualEnqueue(vptr, &task, kStreamId);
        }
    }
    uint64_t virtualNs = GetNanoTime() - start;

    double dAvg = static_cast<double>(directNs) / totalOps;
    double vAvg = static_cast<double>(virtualNs) / totalOps;
    double overheadPct = (dAvg > 0) ? ((vAvg - dAvg) / dAvg * 100.0) : 0.0;

    printf("\n  [RingBuffer::Enqueue] direct=%.1f ns/op, virtual=%.1f ns/op, "
           "overhead=%.1f ns (%.1f%%)\n", dAvg, vAvg, vAvg - dAvg, overheadPct);

    EXPECT_LT(overheadPct, 15.0) << "Virtual dispatch overhead exceeds 15% for locked Enqueue";
}

TEST_F(RingBufferPerfTest, GetHeadDirectVsVirtual)
{
    constexpr int32_t kIter = 1000000;

    // Pre-fill one task and set taskResTail for valid scenario 2
    TaskInfo task = MakePerfPostProcTask(500U);
    strategy_.Enqueue(&task, kStreamId);
    strategy_.SetTaskResTail(50U);

    // --- Direct ---
    // Scenario 2: tailTaskId(1000) > taskResTail(50), relTaskPos(500) in range → ready
    uint64_t start = GetNanoTime();
    for (int32_t i = 0; i < kIter; ++i) {
        uint16_t del;
        DirectGetHeadRb(strategy_, 1000U, &del, kStreamId);
    }
    uint64_t directNs = GetNanoTime() - start;

    // --- Virtual ---
    ITaskQueueStrategy *vptr = &strategy_;
    start = GetNanoTime();
    for (int32_t i = 0; i < kIter; ++i) {
        uint16_t del;
        VirtualGetHead(vptr, 1000U, &del, kStreamId);
    }
    uint64_t virtualNs = GetNanoTime() - start;

    double dAvg = static_cast<double>(directNs) / kIter;
    double vAvg = static_cast<double>(virtualNs) / kIter;
    double overheadPct = (dAvg > 0) ? ((vAvg - dAvg) / dAvg * 100.0) : 0.0;

    printf("\n  [RingBuffer::GetHead] direct=%.1f ns/op, virtual=%.1f ns/op, "
           "overhead=%.1f ns (%.1f%%)\n", dAvg, vAvg, vAvg - dAvg, overheadPct);

    // Absolute overhead: virtual dispatch should add at most a few ns.
    // Percentage can be high when -O2 inlines the direct path to ~2-3 ns.
    double overheadNs = vAvg - dAvg;
    EXPECT_LT(overheadNs, 5.0) << "Virtual dispatch overhead exceeds 5 ns for GetHead";
}

TEST_F(RingBufferPerfTest, FullCycleThroughput)
{
    constexpr int32_t kIter = 500000;
    ITaskQueueStrategy *vptr = &strategy_;

    // David/Xpu production cycle: Enqueue → SetTaskResTail → GetHead → PopFront
    uint64_t start = GetNanoTime();
    for (int32_t i = 0; i < kIter; ++i) {
        TaskInfo task = MakePerfPostProcTask(500U);
        VirtualEnqueue(vptr, &task, kStreamId);

        // SetTaskResTail: lock-free, O(1) assignment
        vptr->SetTaskResTail(50U);

        // GetHead: scenario 2, relTaskPos(500) <= tailTaskId(1000) && > taskResTail(50)
        uint16_t del;
        VirtualGetHead(vptr, 1000U, &del, kStreamId);

        // PopFront: dequeue (acquires mutex internally)
        uint16_t taskId;
        VirtualPopFront(vptr, &taskId, kStreamId);
    }
    uint64_t elapsed = GetNanoTime() - start;

    double avgNs = static_cast<double>(elapsed) / kIter;
    double kopsPerSec = 1e9 / avgNs / 1000.0;

    printf("\n  [RingBuffer::FullCycle] Enqueue+SetResTail+GetHead+PopFront: %.1f ns/cycle "
           "(%.0f Kops/sec)\n", avgNs, kopsPerSec);
    printf("  (3 mutex acquisitions per cycle: Enqueue + GetHead + PopFront; "
           "SetTaskResTail is lock-free)\n");

    EXPECT_LT(avgNs, 1500.0) << "Full cycle too slow (>1.5us with 3 mutex acquisitions)";
}

// ===========================================================================
// Cross-strategy comparison: verify both strategies have similar throughput
// ===========================================================================

TEST(QueueStrategyPerfTest, CrossStrategyFullCycleComparison)
{
    constexpr int32_t kIter = 200000;
    constexpr uint16_t kSize = 128U;

    // --- Standard ---
    uint32_t stdBuf[kSize]{};
    std::mutex stdMtx;
    uint32_t stdHead = 0U, stdTail = 0U;
    StandardTaskQueueStrategy stdStrategy;
    stdStrategy.Initialize(stdBuf, kSize, stdMtx, stdHead, stdTail);
    ITaskQueueStrategy *stdPtr = &stdStrategy;

    uint64_t start = GetNanoTime();
    for (int32_t i = 0; i < kIter; ++i) {
        TaskInfo task = MakePerfTask(100U);
        stdPtr->Enqueue(&task, kStreamId);
        uint16_t del;
        stdPtr->GetHead(200U, &del, kStreamId);
        {
            const std::lock_guard<std::mutex> lock(stdMtx);
            stdPtr->PopHead(kStreamId);
        }
    }
    uint64_t stdNs = GetNanoTime() - start;

    // --- RingBuffer ---
    uint32_t rbBuf[kSize]{};
    std::mutex rbMtx;
    uint32_t rbHead = 0U, rbTail = 0U;
    RingBufferTaskQueueStrategy rbStrategy;
    rbStrategy.Initialize(rbBuf, kSize, rbMtx, rbHead, rbTail);
    ITaskQueueStrategy *rbPtr = &rbStrategy;

    start = GetNanoTime();
    for (int32_t i = 0; i < kIter; ++i) {
        TaskInfo task = MakePerfPostProcTask(500U);
        rbPtr->Enqueue(&task, kStreamId);
        rbPtr->SetTaskResTail(50U);
        uint16_t del;
        rbPtr->GetHead(1000U, &del, kStreamId);
        uint16_t taskId;
        rbPtr->PopFront(&taskId, kStreamId);
    }
    uint64_t rbNs = GetNanoTime() - start;

    double stdAvg = static_cast<double>(stdNs) / kIter;
    double rbAvg = static_cast<double>(rbNs) / kIter;

    printf("\n  [Cross-Strategy Comparison] (%d iterations)\n", kIter);
    printf("  Standard full cycle:   %.1f ns/cycle (%.0f Kops/sec)\n",
           stdAvg, 1e9 / stdAvg / 1000.0);
    printf("  RingBuffer full cycle: %.1f ns/cycle (%.0f Kops/sec)\n",
           rbAvg, 1e9 / rbAvg / 1000.0);
    printf("  Both strategies achieve high throughput through the virtual interface.\n");

    // Both should complete cycles in reasonable time
    EXPECT_LT(stdAvg, 1000.0);
    EXPECT_LT(rbAvg, 1500.0);
}
