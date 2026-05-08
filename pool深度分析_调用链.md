# Pool 目录关键文件深度调用链分析

## 概述

本文档深度分析 `src/runtime/core/src/pool/` 目录下三个关键文件的错误处理调用链，重点关注：
1. 参数来源（用户 vs 内部）
2. 内存分配失败原因
3. 错误上报合理性
4. 防御性编程场景

---

## 一、task_allocator.cc（3处 EE1003 参数范围检查）

### 1.1 错误点概览

| 位置 | 错误类型 | 错误码 | 检查内容 |
|------|---------|--------|---------|
| Line 115-117 | 参数非法 | EE1003 | `streamId >= RT_MAX_STREAM_ID` |
| Line 169-172 | 参数非法+期望值 | EE1003 | `taskId >= MAX_UINT16_NUM || taskId < 0` |
| Line 174-176 | 参数非法 | EE1003 | `streamId >= RT_MAX_STREAM_ID` |

---

### 1.2 调用链分析

#### **错误点1：Line 115-117（AllocId 函数）**

```cpp
COND_PROC_RETURN_AND_MSG_OUTER(static_cast<uint32_t>(streamId) >= RT_MAX_STREAM_ID,
    RT_INVALID_ID, ErrorCode::EE1003, errCode = RT_ERROR_STREAM_INVALID,
    "Alloc id failed, stream id is invalid, stream_id=%d", streamId);
```

**调用链上游**：
```
用户API入口:
rtStreamCreate(&stream, flags)
  → ApiImpl::StreamCreate()
    → Device::CreateStream()
      → Stream构造
        → 分配内部streamId（Driver驱动分配）

内部调用:
TaskFactory::Alloc(Stream *stream, ...)
  → TaskAllocator::AllocId(const Stream *stm, ...)
    → streamId = stm->Id_()  【内部参数，不是用户直接传入】
```

**参数来源分析**：
- `Stream *stm`：来自内部 `TaskFactory::Alloc` 的参数
- `streamId`：通过 `stm->Id_()` 获取，是 Runtime 内部分配的 ID
- **streamId 不是用户直接传入的参数**

**错误性质判断**：
- ❌ **不是用户参数错误**：streamId 是 Runtime 内部分配，用户无法控制
- ✅ **是防御性编程检查**：理论上 streamId 应该在合法范围内
- ✅ **应该仅打印日志**：这是内部资源管理错误，不应上报 EE1003（用户错误码）

**整改建议**：
```cpp
// 当前代码（错误）
COND_PROC_RETURN_AND_MSG_OUTER(static_cast<uint32_t>(streamId) >= RT_MAX_STREAM_ID,
    RT_INVALID_ID, ErrorCode::EE1003, errCode = RT_ERROR_STREAM_INVALID,
    "Alloc id failed, stream id is invalid, stream_id=%d", streamId);

// 整改建议（正确）
COND_RETURN_ERROR_MSG_INNER(static_cast<uint32_t>(streamId) >= RT_MAX_STREAM_ID,
    RT_INVALID_ID, errCode = RT_ERROR_STREAM_INVALID,
    "Alloc id failed, stream id is invalid, stream_id=%d", streamId);
```

---

#### **错误点2：Line 169-172（GetItemById 函数 - taskId）**

```cpp
COND_PROC_RETURN_AND_MSG_OUTER_WITH_PARAM(
    ((taskId >= static_cast<int32_t>(MAX_UINT16_NUM)) || (taskId < 0)),
    nullptr, errCode = RT_ERROR_TASK_ID_INVALID, taskId,
    "[0, 65535]");
```

**调用链上游**：
```
用户API入口:
rtLaunchKernel(stream, ...) 或 rtModelExecute(...)
  → Task相关API
    → TaskFactory::GetTask(streamId, taskId)
      → TaskAllocator::GetItemById(streamId, taskId, errCode)
```

**参数来源分析**：
- `taskId`：内部分配的 task ID，用户不直接控制
- **但是 taskId 可能被用户通过序列号间接影响**

**错误性质判断**：
- ⚠️ **部分用户错误**：虽然 taskId 是内部分配，但用户可能通过不正确的序列号或 API 调用序列间接导致
- ✅ **当前上报 EE1003 合理**：提供 taskId 值和期望范围 `[0, 65535]`，帮助用户定位问题

**整改建议**：
- ✅ **保持当前上报**：使用 `EE1003` 上报，提供参数值和期望范围
- ✅ **符合整改规范**：参数非法+期望值场景

---

#### **错误点3：Line 174-176（GetItemById 函数 - streamId）**

```cpp
COND_PROC_RETURN_AND_MSG_OUTER(
    (static_cast<uint32_t>(streamId) >= RT_MAX_STREAM_ID),
    nullptr, ErrorCode::EE1003, errCode = RT_ERROR_STREAM_INVALID,
    "Get item by id failed, stream id is invalid, stream_id=%d", streamId);
```

**参数来源分析**：
- 与错误点1相同，`streamId` 是 Runtime 内部分配的 ID
- **不是用户直接传入的参数**

**错误性质判断**：
- ❌ **不是用户参数错误**：streamId 是 Runtime 内部管理
- ✅ **是防御性编程检查**：理论上不应出现非法 streamId

**整改建议**：
```cpp
// 当前代码（错误）
COND_PROC_RETURN_AND_MSG_OUTER(
    (static_cast<uint32_t>(streamId) >= RT_MAX_STREAM_ID),
    nullptr, ErrorCode::EE1003, errCode = RT_ERROR_STREAM_INVALID,
    "Get item by id failed, stream id is invalid, stream_id=%d", streamId);

// 整改建议（正确）
COND_RETURN_ERROR_MSG_INNER(
    (static_cast<uint32_t>(streamId) >= RT_MAX_STREAM_ID),
    nullptr, errCode = RT_ERROR_STREAM_INVALID,
    "Get item by id failed, stream id is invalid, stream_id=%d", streamId);
```

---

### 1.3 整改总结

| 错误点 | 当前错误码 | 参数来源 | 正确错误码 | 整改理由 |
|--------|-----------|---------|-----------|---------|
| Line 115-117 | EE1003 | 内部（非用户） | **仅日志不上报** | 防御性编程，内部资源管理错误 |
| Line 169-172 | EE1003 | 内部（用户可能间接影响） | **EE1003** ✅ | 参数非法+期望值，帮助用户定位 |
| Line 174-176 | EE1003 | 内部（非用户） | **仅日志不上报** | 防御性编程，内部资源管理错误 |

---

## 二、spm_pool.cc（4处 内存/空指针错误）

### 2.1 错误点概览

| 位置 | 错误类型 | 错误码 | 检查内容 |
|------|---------|--------|---------|
| Line 45-46 | 内存分配失败 | EE1013 | `spmBases_ == nullptr` (new失败) |
| Line 59-60 | 内存分配失败 | EE1013 | `spmAllocator_ == nullptr` (new失败) |
| Line 68 | 空指针 | 无错误码 | `spmAllocator_ == nullptr` |
| Line 79-80 | 参数非法 | EE1001 | `id < 0` (FreeSPM地址非法) |

---

### 2.2 调用链分析

#### **错误点1：Line 45-46（SpmPool::Init - spmBases_ new失败）**

```cpp
spmBases_ = new (std::nothrow) uint64_t[spmPageNum_];
COND_RETURN_AND_MSG_OUTER(spmBases_ == nullptr, RT_ERROR_MEMORY_ALLOCATION,
    ErrorCode::EE1013, std::to_string(sizeof(uint64_t) * spmPageNum_).c_str());
```

**调用链上游**：
```
用户API入口:
rtMalloc(devPtr, size, RT_MEMORY_SPM, moduleId)
  → ApiImpl::DevMalloc()
    → ApiImpl::ManagedMemAlloc()
      → 判断: (flag == RT_MEMORY_SPM) && (size <= 512)
        → Device::AllocSPM(ptr, size)
          → SpmPool::AllocSPM(dptr, size)
            → SpmPool::Init() 【首次调用时初始化】
              → new uint64_t[spmPageNum_] 失败
```

**参数来源分析**：
- `spmPageNum_`：Runtime 内部常量 `16U`
- `new uint64_t[spmPageNum_]`：Host 内存分配失败

**错误性质判断**：
- ✅ **是用户资源不足错误**：Host 内存（OS系统资源）不足导致 new 失败
- ✅ **应上报 EE1013**：内存分配失败，属于用户错误（用户可调整资源使用）
- ✅ **符合整改规范**：new/malloc 失败统一使用 EE1013

**整改建议**：
- ✅ **保持当前上报**：使用 `EE1013` 上报，提供分配大小
- ✅ **符合整改规范**

---

#### **错误点2：Line 59-60（SpmPool::Init - spmAllocator_ new失败）**

```cpp
spmAllocator_ = new (std::nothrow) BufferAllocator(...);
COND_RETURN_AND_MSG_OUTER(spmAllocator_ == nullptr, RT_ERROR_MEMORY_ALLOCATION,
    ErrorCode::EE1013, std::to_string(sizeof(BufferAllocator)).c_str());
```

**参数来源分析**：
- 同错误点1，属于 Host 内存分配失败

**错误性质判断**：
- ✅ **是用户资源不足错误**：Host 内存不足
- ✅ **应上报 EE1013**：符合整改规范

**整改建议**：
- ✅ **保持当前上报**

---

#### **错误点3：Line 68（AllocSPM - spmAllocator_ 空指针）**

```cpp
NULL_PTR_RETURN_MSG_OUTER(spmAllocator_, RT_ERROR_POOL_RESOURCE);
```

**调用链上游**：
```
用户API:
rtMalloc(devPtr, size, RT_MEMORY_SPM, moduleId)
  → SpmPool::AllocSPM(dptr, size)
    → 检查: spmAllocator_ == nullptr
```

**参数来源分析**：
- `spmAllocator_`：在 `SpmPool::Init()` 中创建
- 如果 `spmAllocator_ == nullptr`，说明初始化失败

**错误性质判断**：
- ✅ **是内部初始化失败**：防御性编程检查，理论上不应出现
- ✅ **应仅打印日志**：这是内部资源管理错误，不应上报用户错误码

**整改建议**：
```cpp
// 当前代码（错误）
NULL_PTR_RETURN_MSG_OUTER(spmAllocator_, RT_ERROR_POOL_RESOURCE);

// 整改建议（正确）
COND_RETURN_ERROR_MSG_INNER(spmAllocator_ == nullptr, RT_ERROR_POOL_RESOURCE,
    "spmAllocator is null, SPM pool not initialized");
```

---

#### **错误点4：Line 79-80（FreeSPM - 地址非法）**

```cpp
const int32_t id = spmAllocator_->GetIdByItem(dptr);
COND_RETURN_AND_MSG_OUTER(id < 0, RT_ERROR_POOL_RESOURCE, ErrorCode::EE1001,
    "Invalid SPM address. The address is not allocated from SPM pool.");
```

**调用链上游**：
```
用户API:
rtFree(devPtr) 或 rtMemFreeManaged(ptr)
  → 判断: IsSPM(ptr)
    → Device::FreeSPM(ptr)
      → SpmPool::FreeSPM(dptr)
        → 检查: 地址是否来自 SPM pool
```

**参数来源分析**：
- `dptr`：用户传入的指针地址
- **用户可能传入错误的地址**

**错误性质判断**：
- ✅ **是用户参数错误**：用户传入的地址不是从 SPM pool 分配的
- ✅ **应上报用户错误码**：使用 EE1001（参数非法兜底）或 EE1003（参数非法+期望值）

**整改建议**：
```cpp
// 当前代码（合理）
COND_RETURN_AND_MSG_OUTER(id < 0, RT_ERROR_POOL_RESOURCE, ErrorCode::EE1001,
    "Invalid SPM address. The address is not allocated from SPM pool.");

// 或使用 EE1003（参数非法+期望值）
COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER_WITH_PARAM(id < 0, RT_ERROR_POOL_RESOURCE,
    "ptr", "address allocated from SPM pool");
```

---

### 2.3 整改总结

| 错误点 | 当前错误码 | 参数来源 | 正确错误码 | 整改理由 |
|--------|-----------|---------|-----------|---------|
| Line 45-46 | EE1013 | 用户资源不足（Host内存） | **EE1013** ✅ | new失败，用户错误 |
| Line 59-60 | EE1013 | 用户资源不足（Host内存） | **EE1013** ✅ | new失败，用户错误 |
| Line 68 | 无错误码 | 内部（初始化失败） | **仅日志不上报** | 防御性编程，内部错误 |
| Line 79-80 | EE1001 | 用户参数错误 | **EE1001 或 EE1003** ✅ | 用户传入非法地址 |

---

## 三、memory_pool_manager.cc（4处 内存管理错误）

### 3.1 错误点概览

| 位置 | 错误类型 | 错误码 | 检查内容 |
|------|---------|--------|---------|
| Line 47-48 | 内存分配失败 | EE1013 | `mPool == nullptr` (new失败) |
| Line 110-111 | 内存分配失败 | EE1013 | `pool == nullptr` (new失败) |

---

### 3.2 调用链分析

#### **错误点1：Line 47-48（MemoryPoolManager::Init - mPool new失败）**

```cpp
mPool = new (std::nothrow) MemoryPool(device_, true);
COND_GOTO_MSG_OUTER(mPool == nullptr, MEMORY_POOL_FREE, error,
    RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013, std::to_string(sizeof(MemoryPool)).c_str());
```

**调用链上游**：
```
内部初始化流程:
RawDevice::Init()
  → kernelMemPoolMng_ = new MemoryPoolManager(this)
    → kernelMemPoolMng_->Init()
      → for (i < numPools_) {
          mPool = new MemoryPool(device_, true)  【失败】
        }
```

**参数来源分析**：
- `device_`：Runtime 内部 Device 对象
- `numPools_`：初始化参数（默认值，非用户传入）
- `new MemoryPool`：Host 内存分配失败

**错误性质判断**：
- ⚠️ **部分用户错误**：Host 内存不足，用户可调整资源使用
- ⚠️ **部分内部错误**：MemoryPoolManager 在设备初始化时创建，不是用户直接触发

**综合判断**：
- ✅ **应上报 EE1013**：Host 内存不足属于用户资源错误
- ✅ **符合整改规范**：new/malloc 失败统一使用 EE1013

**整改建议**：
- ✅ **保持当前上报**：使用 EE1013

---

#### **错误点2：Line 110-111（MemoryPoolManager::AddMemoryPool - pool new失败）**

```cpp
MemoryPool *pool = new (std::nothrow) MemoryPool(device_, readOnly);
COND_RETURN_AND_MSG_OUTER(pool == nullptr, RT_ERROR_MEMORY_ALLOCATION, ErrorCode::EE1013,
    std::to_string(sizeof(MemoryPool)).c_str());
```

**调用链上游**：
```
内部调用:
rtBinaryLoad(program) 【加载算子二进制】
  → device->GetKernelMemoryPool()->Allocate(size, readonly)
    → MemoryPoolManager::Allocate(size, readOnly)
      → 现有pool不够，调用 AddMemoryPool(readOnly)
        → new MemoryPool(device_, readOnly)  【失败】
```

**参数来源分析**：
- `readOnly`：来自算子二进制文件属性
- `device_`：Runtime 内部对象
- **不是用户直接传入的参数**

**错误性质判断**：
- ⚠️ **内部资源管理错误**：算子加载时内存池扩展失败
- ⚠️ **但本质上还是 Host 内存不足**：用户可通过调整算子数量或设备内存来缓解

**综合判断**：
- ✅ **应上报 EE1013**：Host 内存不足属于用户资源错误
- ✅ **符合整改规范**

**整改建议**：
- ✅ **保持当前上报**

---

### 3.3 整改总结

| 错误点 | 当前错误码 | 参数来源 | 正确错误码 | 整改理由 |
|--------|-----------|---------|-----------|---------|
| Line 47-48 | EE1013 | Host内存不足（设备初始化） | **EE1013** ✅ | new失败，用户资源错误 |
| Line 110-111 | EE1013 | Host内存不足（算子加载） | **EE1013** ✅ | new失败，用户资源错误 |

---

## 四、关键发现与整改建议

### 4.1 参数来源分类

| 文件 | 错误点 | 参数来源 | 正确处理 |
|------|--------|---------|---------|
| task_allocator.cc | Line 115 | 内部streamId | **仅日志不上报** |
| task_allocator.cc | Line 169 | taskId（用户间接影响） | **EE1003** ✅ |
| task_allocator.cc | Line 174 | 内部streamId | **仅日志不上报** |
| spm_pool.cc | Line 45-46 | Host内存不足 | **EE1013** ✅ |
| spm_pool.cc | Line 59-60 | Host内存不足 | **EE1013** ✅ |
| spm_pool.cc | Line 68 | 初始化失败 | **仅日志不上报** |
| spm_pool.cc | Line 79-80 | 用户地址非法 | **EE1001/EE1003** ✅ |
| memory_pool_manager.cc | Line 47-48 | Host内存不足 | **EE1013** ✅ |
| memory_pool_manager.cc | Line 110-111 | Host内存不足 | **EE1013** ✅ |

---

### 4.2 核心整改原则

#### **（1）参数非法检查 - 区分用户 vs 内部**

- ✅ **用户直接传入参数** → 上报 EE1003（参数非法+期望值）
- ❌ **Runtime 内部分配参数** → 仅打印日志，不上报（防御性编程）
- ⚠️ **用户间接影响参数** → 可上报 EE1003，帮助定位

#### **（2）内存分配失败 - 统一使用 EE1013**

- ✅ **new/malloc 失败** → 上报 EE1013（Host内存不足）
- ✅ **属于用户资源错误**：用户可调整资源使用
- ✅ **符合整改规范**：统一使用 EE1013

#### **（3）防御性编程 - 仅日志不上报**

- ✅ **内部资源管理错误** → 仅打印 `RT_LOG_ERROR`，不上报结构化错误
- ✅ **理论上不应出现的场景** → 防御性检查，仅日志
- ✅ **避免用户误导**：不要用用户错误码上报内部错误

---

### 4.3 整改优先级

| 优先级 | 文件 | 错误点 | 整改内容 |
|--------|------|--------|---------|
| **P0（必须整改）** | task_allocator.cc | Line 115, 174 | 改为仅日志不上报（内部参数） |
| **P0（必须整改）** | spm_pool.cc | Line 68 | 改为仅日志不上报（内部初始化失败） |
| **P1（保持当前）** | task_allocator.cc | Line 169 | 保持 EE1003 ✅ |
| **P1（保持当前）** | spm_pool.cc | Line 45-46, 59-60, 79-80 | 保持 EE1013/EE1001 ✅ |
| **P1（保持当前）** | memory_pool_manager.cc | Line 47-48, 110-111 | 保持 EE1013 ✅ |

---

## 五、详细整改方案

### 5.1 task_allocator.cc 整改

#### **错误点1：Line 115-117**

**当前代码**：
```cpp
COND_PROC_RETURN_AND_MSG_OUTER(static_cast<uint32_t>(streamId) >= RT_MAX_STREAM_ID,
    RT_INVALID_ID, ErrorCode::EE1003, errCode = RT_ERROR_STREAM_INVALID,
    "Alloc id failed, stream id is invalid, stream_id=%d", streamId);
```

**整改后**：
```cpp
COND_RETURN_ERROR_MSG_INNER(static_cast<uint32_t>(streamId) >= RT_MAX_STREAM_ID,
    RT_INVALID_ID, errCode = RT_ERROR_STREAM_INVALID,
    "Alloc id failed, stream id is invalid, stream_id=%d", streamId);
```

---

#### **错误点3：Line 174-176**

**当前代码**：
```cpp
COND_PROC_RETURN_AND_MSG_OUTER(
    (static_cast<uint32_t>(streamId) >= RT_MAX_STREAM_ID),
    nullptr, ErrorCode::EE1003, errCode = RT_ERROR_STREAM_INVALID,
    "Get item by id failed, stream id is invalid, stream_id=%d", streamId);
```

**整改后**：
```cpp
COND_RETURN_ERROR_MSG_INNER(
    (static_cast<uint32_t>(streamId) >= RT_MAX_STREAM_ID),
    nullptr, errCode = RT_ERROR_STREAM_INVALID,
    "Get item by id failed, stream id is invalid, stream_id=%d", streamId);
```

---

### 5.2 spm_pool.cc 整改

#### **错误点3：Line 68**

**当前代码**：
```cpp
NULL_PTR_RETURN_MSG_OUTER(spmAllocator_, RT_ERROR_POOL_RESOURCE);
```

**整改后**：
```cpp
COND_RETURN_ERROR_MSG_INNER(spmAllocator_ == nullptr, RT_ERROR_POOL_RESOURCE,
    "spmAllocator is null, SPM pool not initialized");
```

---

## 六、整改验收标准

### 6.1 用户错误上报验收

- ✅ **所有用户直接传入参数错误** → 使用 EE1001-EE1020
- ✅ **参数非法+期望值** → 使用 EE1003
- ✅ **内存分配失败** → 使用 EE1013
- ✅ **错误信息包含期望值范围** → 帮助用户自闭环

### 6.2 内部错误处理验收

- ✅ **所有内部分配参数检查** → 仅日志不上报
- ✅ **防御性编程场景** → 仅日志不上报
- ✅ **使用 `COND_RETURN_ERROR_MSG_INNER`** → 内部错误宏

### 6.3 业务逻辑不变

- ✅ **不修改返回值**：保持原有 RT_ERROR 码
- ✅ **不修改业务逻辑**：仅整改错误上报方式
- ✅ **不修改日志级别**：ERROR 保持 ERROR

---

## 七、总结

### 7.1 整改影响统计

| 文件 | 总错误点 | 需整改 | 保持当前 | 整改率 |
|------|---------|--------|---------|--------|
| task_allocator.cc | 3 | 2 | 1 | 66.7% |
| spm_pool.cc | 4 | 1 | 3 | 25.0% |
| memory_pool_manager.cc | 2 | 0 | 2 | 0% |
| **总计** | **9** | **3** | **6** | **33.3%** |

### 7.2 核心整改价值

- ✅ **区分用户错误与内部错误**：避免用户误导
- ✅ **防御性编程不上报**：减少无意义错误上报
- ✅ **用户错误提供期望值**：帮助用户快速定位
- ✅ **符合整改规范**：遵循 runtime-errmsg-rectification 规则

### 7.3 关键结论

**参数来源分析是整改核心**：
- **用户直接传入** → 上报用户错误码
- **Runtime 内部分配** → 仅日志不上报
- **用户间接影响** → 可上报，帮助定位

**内存分配失败统一处理**：
- **new/malloc 失败** → EE1013（用户资源不足）
- **内部初始化失败** → 仅日志不上报

**整改后提升**：
- ✅ 用户错误提示更精准
- ✅ 内部错误处理更规范
- ✅ 防御性编程不干扰用户
- ✅ 符合 Runtime 错误整改规范

---

**生成时间**: 2025-05-08  
**分析范围**: pool 目录 3 个关键文件  
**总错误点**: 9 处  
**需整改**: 3 处（P0优先级）