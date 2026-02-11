---
name: CUDA Runtime Reference
description: Reference guide for CUDA Runtime architecture, design patterns, and programming models to inform CANN development.
---

# CUDA Runtime Reference for CANN Developers

This skill provides a high-level overview of the CUDA Runtime architecture to serve as a reference for designing and refactoring the CANN Runtime.

## 1. Architecture Overview
*   **Split-Level API**:
    *   **Driver API (`libcuda.so`)**: Low-level, handle-based, manual context management. Similar to CANN's HAL layer and `src/runtime/` internals.
    *   **Runtime API (`libcudart.so`)**: High-level, implicit context management, automated initialization. Similar to CANN's `src/acl/aclrt/` (wrapper) + `src/acl/aclrt_impl/` (implementation).
*   **Lazy Initialization**: CUDA contexts are often initialized lazily on the first call to a runtime function.
    *   *Lesson*: Avoid eager initialization of heavy resources in constructors.

### CANN Equivalents
| CUDA | CANN | Location |
|------|------|----------|
| `libcuda.so` (Driver API) | HAL / Runtime internals | `src/runtime/` |
| `libcudart.so` (Runtime API) | `libacl_rt.so` + `libacl_rt_impl.so` | `src/acl/aclrt/` + `src/acl/aclrt_impl/` |
| `nvml` (Management) | Platform Info Manager | `src/platform/` |
| `nvprof` / `nsight` | msprof | `src/dfx/msprof/` |
| cuda-memcheck | adump + ASAN | `src/dfx/adump/` |

## 2. Asynchrony Model (Streams & Events)
*   **Streams as Queues**: A `cudaStream_t` is an in-order queue of commands (Kernels, Memcopies, Events).
    *   **Independent Streams**: Commands in different streams can run concurrently (Subject to hardware resources).
    *   **The Default Stream (Stream 0)**: Historically synchronous with all other streams (Legacy). Modern "Per-Thread Default Stream" allows concurrency.
    *   **CANN**: Stream management in `src/acl/aclrt_impl/stream.cpp`, core engine in `src/runtime/rts_engine/`.
*   **Events as Barriers**: `cudaEvent_t` serves two roles:
    *   **Synchronization**: `cudaStreamWaitEvent(stream, event)` creates a dependency. The `stream` will pause execution until `event` is recorded. This happens *on the device* without blocking the host.
    *   **Timing**: Measuring elapsed time between two recorded events.
    *   **CANN**: Event management in `src/acl/aclrt_impl/event.cpp`.

## 3. Memory Model
*   **Unified Virtual Addressing (UVA)**: Modern CUDA maps host and device memory into a single address space, allowing `cudaMemcpy` to infer direction from pointers.
*   **Pinned Memory (Page-Locked)**: Required for asynchronous DMA transfers.
    *   **CANN**: Memory management in `src/acl/aclrt_impl/memory.cpp`. Use MMPA wrappers (`src/mmpa/`) for host-side allocation. Internal headers: `src/inc/runtime/mem.h` (50KB).
*   **Allocator**: CANN provides `src/acl/aclrt_impl/allocator.cpp` for custom allocation strategies.

## 4. Execution Hierarchy (Mapping to CANN)
| CUDA Concept | Description | CANN Analogy | CANN Location |
| :--- | :--- | :--- | :--- |
| **Grid** | Collection of Thread Blocks for a kernel launch | Task / Kernel Launch | `src/acl/aclrt_impl/kernel.cpp` |
| **Thread Block** | Group of threads sharing Shared Mem | Block / Tile | Runtime engine |
| **Warp** | 32 threads executing in lock-step (SIMT) | Cube Core Vector Unit | Hardware |
| **Context** | Virtual address space & resource container | Context (`rtCtx`) | `src/acl/aclrt_impl/context.cpp` |
| **Module** | Dynamic library of kernels (`.ptx` / `.cubin`) | Binary / Program | `src/acl/aclrt_impl/model_ri.cpp` |
| **Device** | Physical GPU | Ascend NPU device | `src/acl/aclrt_impl/device.cpp` |

## 5. Design Patterns for Runtime Implementation
*   **Command Buffer Pattern**: Internally, streams are often command buffers.
    *   *Application*: When refactoring `TaskQueue` in CANN, think of it as a command buffer, not just a linked list.
    *   *CANN*: Task scheduling in `src/runtime/rts_engine/`.
*   **Graph Execution (`cudaGraph`)**:
    *   **Idea**: Record a sequence of operations into a graph, instantiate it, and launch it repeatedly.
    *   **Benefit**: Removes driver overhead for static workflows.
    *   **CANN Relevance**: Reference for "Static Graph" execution or "Task Replay" optimizations.
*   *Note*: Callbacks run on the *host*. They block the stream's processing on the CPU side or require a dedicated driver thread. CANN callback implementation: `src/acl/aclrt_impl/callback.cpp`.

## 6. Common Pitfalls (CUDA vs CANN)
*   **The Default Stream Trap**: In legacy CUDA, `Stream 0` synchronizes with *everything*. In CANN, be careful about implicit synchronization assumptions.
*   **Event Recording Race**: `cudaEventRecord` is asynchronous. Querying it immediately without `cudaEventSynchronize` or `cudaStreamWaitEvent` is a race condition.
*   **Pinned Memory**: Using `malloc`'d memory for async `cudaMemcpy` will silently demote it to synchronous copy. Always use `cudaHostAlloc` (or mmpa equivalent).
*   **Initialization Order**: Both CUDA and CANN have singletons. In CANN, `PlatformInfoManager::GeInstance()` must be initialized before platform-dependent operations.
