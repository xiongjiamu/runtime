# 符号接口详细设计文档

## 1. 模块概述

### 1.1 功能描述

符号接口模块提供对标 CUDA Runtime API 的符号管理功能，支持：
- 符号注册：通过 `rtRegisterVariable` 建立 host 符号指针与设备符号的映射关系
- 符号查询：通过 `aclrtGetSymbolAddress` 和 `aclrtGetSymbolSize` 获取符号设备地址和大小
- 符号拷贝：通过 `aclrtMemcpyFromSymbol/ToSymbol` 实现符号内存的同步/异步拷贝

### 1.2 模块架构

```
┌─────────────────────────────────────────────────────────────────────┐
│                          ACL 对外接口层                               │
│  aclrtGetSymbolAddress | aclrtGetSymbolSize | aclrtMemcpyFromSymbol │
│  aclrtMemcpyFromSymbolAsync | aclrtMemcpyToSymbol | ...             │
├─────────────────────────────────────────────────────────────────────┤
│                          ACL 实现层 (symbol.cpp)                      │
│  参数校验 | Profiling 注册 | rtSymbolLookup 调用 | rtMemcpy 调用      │
├─────────────────────────────────────────────────────────────────────┤
│                          RT API 层 (api_c_symbol.cc)                  │
│  rtRegisterVariable | rtSymbolLookup                                │
│  错误码转换 (GetRtExtErrCodeAndSetGlobalErr)                          │
├─────────────────────────────────────────────────────────────────────┤
│                          符号管理层 (SymbolTable)                      │
│  Register | Lookup | GetDeviceAddress | GetSize | RemoveByBinHandle │
├─────────────────────────────────────────────────────────────────────┤
│                          核心依赖层                                    │
│  Program::SymbolOffset | Program::baseAddrAlign_[deviceId]          │
│  rtMemcpy | rtMemcpyAsync                                            │
└─────────────────────────────────────────────────────────────────────┘
```

### 1.3 文件清单

| 文件路径 | 模块层级 | 功能说明 |
|---------|---------|---------|
| `include/external/acl/acl_rt.h` | ACL 对外层 | 6 个 ACL 接口声明 |
| `include/external/acl/error_codes/rt_error_codes.h` | ACL 对外层 | `ACL_ERROR_RT_INVALID_SYMBOL` 定义 |
| `src/acl/aclrt_impl/symbol.cpp` | ACL 实现层 | ACL impl 层实现 |
| `src/acl/aclrt_impl/acl_rt_wrapper.h` | ACL 实现层 | wrapper 注册 |
| `src/acl/common/prof_reporter.h` | ACL 实现层 | profiling 枚举 |
| `src/inc/runtime/rt_inner_symbols.h` | RT API 层 | pkg_inc 接口声明 |
| `src/runtime/api/api_c_symbol.cc` | RT API 层 | RT C 层实现 |
| `src/runtime/core/inc/symbol/symbol_table.hpp` | 符号管理层 | 符号表头文件 |
| `src/runtime/core/src/symbol/symbol_table.cpp` | 符号管理层 | 符号表实现 |
| `src/runtime/core/inc/common/internal_error_define.hpp` | 核心层 | `RT_ERROR_INVALID_SYMBOL` 定义 |
| `src/runtime/core/src/common/errcode_manage.cc` | 核心层 | 错误码映射 |

---

## 2. 数据结构设计

### 2.1 SymbolEntry 结构体

```cpp
// 文件: src/runtime/core/inc/symbol/symbol_table.hpp

struct SymbolEntry {
    void *binHandle;              // Program 指针（binary handle）
    const void *hostVar;          // Host 符号指针（查找键）
    const char *deviceVarName;    // 设备符号名称（编译器传入的静态字符串，无需动态拷贝）
    uint32_t deviceSymbolOffset;  // 设备符号偏移量（从 Program::SymbolOffset 获取）
    uint32_t deviceSymbolSize;    // 符号大小
    uint32_t flags;               // 符号属性标志
};
```

| 字段 | 类型 | 说明 | 来源 |
|-----|------|------|------|
| binHandle | void* | Program 指针 | rtRegisterVariable 参数 |
| hostVar | const void* | host 符号指针，作为查找键 | rtRegisterVariable 参数 |
| deviceVarName | const char* | 设备符号名称（静态字符串） | rtRegisterVariable 参数 |
| deviceSymbolOffset | uint32_t | 设备符号偏移量 | Program::SymbolOffset() |
| deviceSymbolSize | uint32_t | 符号大小 | rtRegisterVariable 参数 |
| flags | uint32_t | 符号属性标志 | rtRegisterVariable 参数 |

### 2.2 SymbolTable 类

```cpp
// 文件: src/runtime/core/inc/symbol/symbol_table.hpp

class SymbolTable : public NoCopy {
public:
    static SymbolTable *Instance();

    // 注册符号
    rtError_t Register(void *binHandle, const void *hostVar, const char *deviceVarName,
                       size_t size, uint32_t flags);

    // 查找符号
    rtError_t Lookup(const void *hostVar, SymbolEntry **entry);

    // 获取符号设备地址
    rtError_t GetDeviceAddress(const void *hostVar, uint32_t deviceId, void **devPtr);

    // 获取符号大小
    rtError_t GetSize(const void *hostVar, size_t *size);

    // 按 binHandle 移除符号
    void RemoveByBinHandle(void *binHandle);

private:
    SymbolTable() = default;
    ~SymbolTable() = default;

    std::map<const void *, SymbolEntry> symbolMap_;  // hostVar -> SymbolEntry
    std::mutex mutex_;                               // 并发保护
};
```

**设计要点**：
- 单例模式：全局唯一实例，避免全局变量直接暴露
- 禁止拷贝：继承 `NoCopy`，防止意外复制
- 线程安全：使用 `std::mutex` 保护 `symbolMap_` 的读写操作
- 键设计：使用 `hostVar` 作为查找键，O(log n) 查找效率

---

## 3. 接口设计

### 3.1 ACL 对外接口

#### 3.1.1 aclrtGetSymbolAddress

```cpp
// 文件: include/external/acl/acl_rt.h

/**
 * @ingroup AscendCL
 * @brief 获取设备符号地址
 * @param symbol [IN] host 符号指针（host侧影子变量指针）
 * @param devPtr [OUT] 设备符号地址指针
 * @retval ACL_SUCCESS 成功
 * @retval ACL_ERROR_RT_INVALID_SYMBOL 符号未找到
 * @retval ACL_ERROR_INVALID_PARAM 参数非法
 */
ACL_FUNC_VISIBILITY aclError aclrtGetSymbolAddress(const void *symbol, void **devPtr);
```

#### 3.1.2 aclrtGetSymbolSize

```cpp
// 文件: include/external/acl/acl_rt.h

/**
 * @ingroup AscendCL
 * @brief 获取设备符号大小
 * @param symbol [IN] host 符号指针
 * @param size [OUT] 符号大小
 * @retval ACL_SUCCESS 成功
 * @retval ACL_ERROR_RT_INVALID_SYMBOL 符号未找到
 * @retval ACL_ERROR_INVALID_PARAM 参数非法
 */
ACL_FUNC_VISIBILITY aclError aclrtGetSymbolSize(const void *symbol, size_t *size);
```

#### 3.1.3 aclrtMemcpyFromSymbol

```cpp
// 文件: include/external/acl/acl_rt.h

/**
 * @ingroup AscendCL
 * @brief 从设备符号拷贝数据到目标地址
 * @param dst [IN] 目标地址
 * @param dstMax [IN] 目标内存最大大小
 * @param symbol [IN] host 符号指针
 * @param count [IN] 拷贝字节数
 * @param offset [IN] 相对符号起始位置的偏移量
 * @param kind [IN] 拷贝类型，复用 aclrtMemcpyKind
 * @retval ACL_SUCCESS 成功
 * @retval ACL_ERROR_RT_INVALID_SYMBOL 符号未找到
 * @retval ACL_ERROR_INVALID_PARAM 参数非法
 */
ACL_FUNC_VISIBILITY aclError aclrtMemcpyFromSymbol(void *dst, size_t dstMax, const void *symbol,
                                                    size_t count, size_t offset, aclrtMemcpyKind kind);
```

**kind 参数限制**：仅支持 `ACL_MEMCPY_DEVICE_TO_HOST` 和 `ACL_MEMCPY_DEFAULT`，其他值返回 `ACL_ERROR_INVALID_PARAM`。

#### 3.1.4 aclrtMemcpyFromSymbolAsync

```cpp
// 文件: include/external/acl/acl_rt.h

/**
 * @ingroup AscendCL
 * @brief 异步从设备符号拷贝数据到目标地址
 * @param dst [IN] 目标地址
 * @param dstMax [IN] 目标内存最大大小
 * @param symbol [IN] host 符号指针
 * @param count [IN] 拷贝字节数
 * @param offset [IN] 相对符号起始位置的偏移量
 * @param kind [IN] 拷贝类型
 * @param stream [IN] 流
 * @retval ACL_SUCCESS 成功
 * @retval ACL_ERROR_RT_INVALID_SYMBOL 符号未找到
 * @retval ACL_ERROR_INVALID_PARAM 参数非法
 */
ACL_FUNC_VISIBILITY aclError aclrtMemcpyFromSymbolAsync(void *dst, size_t dstMax, const void *symbol,
                                                         size_t count, size_t offset, aclrtMemcpyKind kind,
                                                         aclrtStream stream);
```

#### 3.1.5 aclrtMemcpyToSymbol

```cpp
// 文件: include/external/acl/acl_rt.h

/**
 * @ingroup AscendCL
 * @brief 拷贝数据到设备符号
 * @param symbol [IN] host 符号指针
 * @param src [IN] 源地址
 * @param count [IN] 拷贝字节数
 * @param offset [IN] 相对符号起始位置的偏移量
 * @param kind [IN] 拷贝类型
 * @retval ACL_SUCCESS 成功
 * @retval ACL_ERROR_RT_INVALID_SYMBOL 符号未找到
 * @retval ACL_ERROR_INVALID_PARAM 参数非法
 */
ACL_FUNC_VISIBILITY aclError aclrtMemcpyToSymbol(const void *symbol, const void *src,
                                                  size_t count, size_t offset, aclrtMemcpyKind kind);
```

**kind 参数限制**：仅支持 `ACL_MEMCPY_HOST_TO_DEVICE` 和 `ACL_MEMCPY_DEFAULT`，其他值返回 `ACL_ERROR_INVALID_PARAM`。

#### 3.1.6 aclrtMemcpyToSymbolAsync

```cpp
// 文件: include/external/acl/acl_rt.h

/**
 * @ingroup AscendCL
 * @brief 异步拷贝数据到设备符号
 * @param symbol [IN] host 符号指针
 * @param src [IN] 源地址
 * @param count [IN] 拷贝字节数
 * @param offset [IN] 相对符号起始位置的偏移量
 * @param kind [IN] 拷贝类型
 * @param stream [IN] 流
 * @retval ACL_SUCCESS 成功
 * @retval ACL_ERROR_RT_INVALID_SYMBOL 符号未找到
 * @retval ACL_ERROR_INVALID_PARAM 参数非法
 */
ACL_FUNC_VISIBILITY aclError aclrtMemcpyToSymbolAsync(const void *symbol, const void *src,
                                                       size_t count, size_t offset, aclrtMemcpyKind kind,
                                                       aclrtStream stream);
```

### 3.2 RT pkg_inc 接口

#### 3.2.1 rtRegisterVariable

```cpp
// 文件: src/inc/runtime/rt_inner_symbols.h

/**
 * @ingroup runtime_symbols
 * @brief 注册变量符号映射关系
 * @param binHandle [IN] binary handle（Program 指针）
 * @param hostVar [IN] host 符号指针
 * @param deviceVarName [IN] 设备符号名称
 * @param size [IN] 符号大小
 * @param flags [IN] 符号属性标志 (bit0: ext; bit1: global)
 * @param reserve [IN] 保留参数
 * @note pkg_inc 接口，不对外暴露给 ACL 用户
 */
RTS_API void rtRegisterVariable(void *binHandle, const void *hostVar, const char *deviceVarName,
                                size_t size, uint32_t flags, void *reserve);
```

#### 3.2.2 rtSymbolLookup

```cpp
// 文件: src/inc/runtime/rt_inner_symbols.h

/**
 * @ingroup runtime_symbols
 * @brief 根据 host 符号指针查找符号信息
 * @param hostVar [IN] host 符号指针
 * @param devPtr [OUT] 设备符号地址
 * @param size [OUT] 符号大小
 * @retval ACL_RT_SUCCESS 成功
 * @retval ACL_ERROR_RT_INVALID_SYMBOL 符号未找到
 * @retval ACL_ERROR_RT_PARAM_INVALID 参数非法
 * @note 返回 ACL 外部错误码，已通过 GetRtExtErrCodeAndSetGlobalErr 转换
 */
RTS_API rtError_t rtSymbolLookup(const void *hostVar, void **devPtr, size_t *size);
```

---

## 4. 实现代码

### 4.1 SymbolTable 实现

```cpp
// 文件: src/runtime/core/src/symbol/symbol_table.cpp

#include "symbol/symbol_table.hpp"
#include "runtime.hpp"
#include "context/context.hpp"

namespace cce {
namespace runtime {

SymbolTable *SymbolTable::Instance()
{
    static SymbolTable instance;
    return &instance;
}

rtError_t SymbolTable::Register(void *binHandle, const void *hostVar, const char *deviceVarName,
                                 size_t size, uint32_t flags)
{
    NULL_PTR_RETURN_MSG_OUTER(binHandle, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(hostVar, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(deviceVarName, RT_ERROR_INVALID_VALUE);

    Program *prog = static_cast<Program *>(binHandle);
    uint32_t symbolLength = 0U;
    const uint32_t symbolOffset = prog->SymbolOffset(deviceVarName, symbolLength);
    COND_RETURN_ERROR_MSG_INNER(symbolOffset == UINT32_MAX, RT_ERROR_INVALID_SYMBOL,
        "Symbol [%s] not found in program", deviceVarName);

    SymbolEntry entry;
    entry.binHandle = binHandle;
    entry.hostVar = hostVar;
    entry.deviceVarName = std::string(deviceVarName);
    entry.deviceSymbolOffset = static_cast<uint64_t>(symbolOffset);
    entry.deviceSymbolSize = static_cast<uint64_t>(size);
    entry.flags = flags;

    const std::lock_guard<std::mutex> lock(mutex_);
    auto it = symbolMap_.find(hostVar);
    if (it != symbolMap_.end()) {
        RT_LOG(RT_LOG_WARNING, "Symbol hostVar=%p already registered, will update", hostVar);
        it->second = entry;
    } else {
        symbolMap_.emplace(hostVar, entry);
    }

    RT_LOG(RT_LOG_DEBUG, "Register symbol success, hostVar=%p, deviceVarName=%s, offset=%llu, size=%llu",
        hostVar, deviceVarName, entry.deviceSymbolOffset, entry.deviceSymbolSize);
    return RT_ERROR_NONE;
}

rtError_t SymbolTable::Lookup(const void *hostVar, SymbolEntry **entry)
{
    NULL_PTR_RETURN_MSG_OUTER(hostVar, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(entry, RT_ERROR_INVALID_VALUE);

    const std::lock_guard<std::mutex> lock(mutex_);
    auto it = symbolMap_.find(hostVar);
    COND_RETURN_ERROR_MSG_INNER(it == symbolMap_.end(), RT_ERROR_INVALID_SYMBOL,
        "Symbol hostVar=%p not found in symbol table", hostVar);

    *entry = &(it->second);
    return RT_ERROR_NONE;
}

rtError_t SymbolTable::GetDeviceAddress(const void *hostVar, uint32_t deviceId, void **devPtr)
{
    NULL_PTR_RETURN_MSG_OUTER(hostVar, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(devPtr, RT_ERROR_INVALID_VALUE);

    SymbolEntry *entry = nullptr;
    rtError_t error = Lookup(hostVar, &entry);
    COND_RETURN_WITH_NOLOG(error != RT_ERROR_NONE, error);

    Program *prog = static_cast<Program *>(entry->binHandle);
    // 触发 lazy load，确保二进制已加载到设备
    error = prog->CheckLoaded2Device();
    COND_RETURN_MSG_INNER(error != RT_ERROR_NONE, error,
        "Failed to load program to device for symbol lookup, hostVar=%p", hostVar);

    const void *baseAddr = prog->GetBinAlignBaseAddr(deviceId);
    NULL_PTR_RETURN_MSG_OUTER(baseAddr, RT_ERROR_PROGRAM_DATA);

    *devPtr = static_cast<void *>(const_cast<void *>(baseAddr) + entry->deviceSymbolOffset);
    RT_LOG(RT_LOG_DEBUG, "Get symbol device address, hostVar=%p, deviceId=%u, devPtr=%p",
        hostVar, deviceId, *devPtr);
    return RT_ERROR_NONE;
}

rtError_t SymbolTable::GetSize(const void *hostVar, size_t *size)
{
    NULL_PTR_RETURN_MSG_OUTER(hostVar, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(size, RT_ERROR_INVALID_VALUE);

    SymbolEntry *entry = nullptr;
    rtError_t error = Lookup(hostVar, &entry);
    COND_RETURN_WITH_NOLOG(error != RT_ERROR_NONE, error);

    *size = static_cast<size_t>(entry->deviceSymbolSize);
    return RT_ERROR_NONE;
}

void SymbolTable::RemoveByBinHandle(void *binHandle)
{
    if (binHandle == nullptr) {
        return;
    }

    const std::lock_guard<std::mutex> lock(mutex_);
    for (auto it = symbolMap_.begin(); it != symbolMap_.end(); ) {
        if (it->second.binHandle == binHandle) {
            RT_LOG(RT_LOG_DEBUG, "Remove symbol, hostVar=%p, deviceVarName=%s",
                it->first, it->second.deviceVarName.c_str());
            it = symbolMap_.erase(it);
        } else {
            ++it;
        }
    }
}

} // namespace runtime
} // namespace cce
```

### 4.2 RT API 实现

```cpp
// 文件: src/runtime/api/api_c_symbol.cc

#include "runtime/rt_inner_symbols.h"
#include "symbol/symbol_table.hpp"
#include "runtime.hpp"
#include "context/context.hpp"
#include "api_c.h"

using namespace cce::runtime;

void rtRegisterVariable(void *binHandle, const void *hostVar, const char *deviceVarName,
                        size_t size, uint32_t flags, void *reserve)
{
    (void)reserve;
    const rtError_t error = SymbolTable::Instance()->Register(binHandle, hostVar, deviceVarName, size, flags);
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "Register variable failed, hostVar=%p, deviceVarName=%s, error=%#x",
            hostVar, deviceVarName, static_cast<uint32_t>(error));
    }
}

rtError_t rtSymbolLookup(const void *hostVar, void **devPtr, size_t *size)
{
    NULL_PTR_RETURN_MSG_OUTER(hostVar, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(devPtr, RT_ERROR_INVALID_VALUE);
    NULL_PTR_RETURN_MSG_OUTER(size, RT_ERROR_INVALID_VALUE);

    Context *const curCtx = Runtime::Instance()->CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);
    NULL_PTR_RETURN_MSG_OUTER(curCtx->Device_(), RT_ERROR_DEVICE_NULL);
    const uint32_t deviceId = static_cast<uint32_t>(curCtx->Device_->Id_());

    rtError_t error = SymbolTable::Instance()->GetDeviceAddress(hostVar, deviceId, devPtr);
    if (error != RT_ERROR_NONE) {
        return GetRtExtErrCodeAndSetGlobalErr(error);
    }

    error = SymbolTable::Instance()->GetSize(hostVar, size);
    if (error != RT_ERROR_NONE) {
        return GetRtExtErrCodeAndSetGlobalErr(error);
    }
    return ACL_RT_SUCCESS;
}
```

### 4.3 ACL 实现层

```cpp
// 文件: src/acl/aclrt_impl/symbol.cpp

#include "acl_rt_impl.h"
#include "runtime/rt_inner_symbols.h"
#include "runtime/mem.h"
#include "common/log_inner.h"
#include "common/error_codes_inner.h"
#include "common/prof_reporter.h"

namespace {
aclError MemcpyKindTranslate(const aclrtMemcpyKind kind, rtMemcpyKind_t &rtKind)
{
    switch (kind) {
        case ACL_MEMCPY_HOST_TO_DEVICE:
            rtKind = RT_MEMCPY_HOST_TO_DEVICE;
            break;
        case ACL_MEMCPY_DEVICE_TO_DEVICE:
            rtKind = RT_MEMCPY_DEVICE_TO_DEVICE;
            break;
        case ACL_MEMCPY_DEVICE_TO_HOST:
            rtKind = RT_MEMCPY_DEVICE_TO_HOST;
            break;
        case ACL_MEMCPY_HOST_TO_HOST:
            rtKind = RT_MEMCPY_HOST_TO_HOST;
            break;
        case ACL_MEMCPY_DEFAULT:
            rtKind = RT_MEMCPY_DEFAULT;
            break;
        default:
            ACL_LOG_ERROR("[Check][MemcpyKindTranslate]param kind invalid, which is %d.", static_cast<int32_t>(kind));
            acl::AclErrorLogManager::ReportInputError(acl::INVALID_PARAM_MSG,
                std::vector<const char *>({"param", "value", "reason"}),
                std::vector<const char *>({"kind", std::to_string(kind).c_str(),
                "Memcpy kind should be ACL_MEMCPY_HOST_TO_DEVICE, ACL_MEMCPY_DEVICE_TO_DEVICE,"
                "ACL_MEMCPY_DEVICE_TO_HOST, ACL_MEMCPY_HOST_TO_HOST or ACL_MEMCPY_DEFAULT."}));
            return ACL_ERROR_INVALID_PARAM;
    }
    return ACL_SUCCESS;
}
}

aclError aclrtGetSymbolAddressImpl(const void *symbol, void **devPtr)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtGetSymbolAddress);
    ACL_LOG_DEBUG("start to execute aclrtGetSymbolAddress");

    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(symbol);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(devPtr);

    size_t size = 0UL;
    const rtError_t rtErr = rtSymbolLookup(symbol, devPtr, &size);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("rtSymbolLookup failed, runtime result = %d", rtErr);
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    return ACL_SUCCESS;
}

aclError aclrtGetSymbolSizeImpl(const void *symbol, size_t *size)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtGetSymbolSize);
    ACL_LOG_DEBUG("start to execute aclrtGetSymbolSize");

    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(symbol);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(size);

    void *devPtr = nullptr;
    const rtError_t rtErr = rtSymbolLookup(symbol, &devPtr, size);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("rtSymbolLookup failed, runtime result = %d", rtErr);
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
    return ACL_SUCCESS;
}

aclError aclrtMemcpyFromSymbolImpl(void *dst, size_t dstMax, const void *symbol,
                                    size_t count, size_t offset, aclrtMemcpyKind kind)
{
    ACL_PROFILING_REG(acl::AclProfType::AclrtMemcpyFromSymbol);
    ACL_LOG_DEBUG("start to execute aclrtMemcpyFromSymbol, count = %zu, offset = %zu", count, offset);

    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(dst);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(symbol);
    ACL_REQUIRES_POSITIVE(count);
    ACL_REQUIRES_POSITIVE(dstMax);

    if (count > dstMax) {
        ACL_LOG_ERROR("[Check][Count]count[%zu] must be smaller than dstMax[%zu]", count, dstMax);
        acl::AclErrorLogManager::ReportInputError(acl::INVALID_PARAM_MSG,
            std::vector<const char *>({"param", "value", "reason"}),
            std::vector<const char *>({"count", std::to_string(count).c_str(), "must be smaller than dstMax"}));
        return ACL_ERROR_INVALID_PARAM;
    }

    void *devPtr = nullptr;
    size_t symbolSize = 0UL;
    const rtError_t rtErr = rtSymbolLookup(symbol, &devPtr, &symbolSize);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("rtSymbolLookup failed, runtime result = %d", rtErr);
        return ACL_GET_ERRCODE_RTS(rtErr);
    }

    if ((offset + count) > symbolSize) {
        ACL_LOG_ERROR("[Check][Offset]offset[%zu] + count[%zu] must be <= symbolSize[%zu]",
            offset, count, symbolSize);
        acl::AclErrorLogManager::ReportInputError(acl::INVALID_PARAM_MSG,
            std::vector<const char *>({"param", "value", "reason"}),
            std::vector<const char *>({"offset+count", std::to_string(offset + count).c_str(),
            "must be <= symbolSize"}));
        return ACL_ERROR_INVALID_PARAM;
    }

    rtMemcpyKind_t rtKind = RT_MEMCPY_HOST_TO_HOST;
    const aclError aclErr = MemcpyKindTranslate(kind, rtKind);
    if (aclErr != ACL_SUCCESS) {
        return aclErr;
    }

    void *srcAddr = static_cast<void *>(static_cast<uint8_t *>(devPtr) + offset);
    const rtError_t copyErr = rtMemcpy(dst, dstMax, srcAddr, count, rtKind);
    if (copyErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("rtMemcpy failed, runtime result = %d", copyErr);
        return ACL_GET_ERRCODE_RTS(copyErr);
    }
    return ACL_SUCCESS;
}

// 其他接口实现类似...
```

---

## 5. 错误码设计

### 5.1 错误码定义

```cpp
// RT 内部错误码
// 文件: src/runtime/core/inc/common/internal_error_define.hpp
constexpr int32_t RT_ERROR_INVALID_SYMBOL = 0x07090008;

// ACL 外部错误码
// 文件: include/external/acl/error_codes/rt_error_codes.h
#define ACL_ERROR_RT_INVALID_SYMBOL 107041
```

### 5.2 错误码映射

```cpp
// 文件: src/runtime/core/src/common/errcode_manage.cc

rtErrMap_[RT_ERROR_INVALID_SYMBOL] = {ACL_ERROR_RT_INVALID_SYMBOL, "symbol not found"};
```

### 5.3 错误码转换流程

```
┌─────────────────────────────────────────────────────────────────────┐
│                        错误码分层转换机制                              │
├─────────────────────────────────────────────────────────────────────┤
│                                                                     │
│  RT 内部层                                                          │
│  ├─ SymbolTable::GetDeviceAddress                                   │
│  ├─ 返回 RT_ERROR_INVALID_SYMBOL (0x07090008)                       │
│  │                                                                  │
│  RT API 层                                                          │
│  ├─ rtSymbolLookup                                                  │
│  ├─ 调用 GetRtExtErrCodeAndSetGlobalErr(error)                      │
│  ├─ 通过 errcode_manage.cc 映射表转换                                │
│  ├─ 返回 ACL_ERROR_RT_INVALID_SYMBOL (107041)                       │
│  │                                                                  │
│  ACL impl 层                                                        │
│  ├─ aclrtGetSymbolAddressImpl                                       │
│  ├─ 调用 ACL_GET_ERRCODE_RTS(rtErr)                                 │
│  ├─ 直接返回（RT API 已转换）                                        │
│  │                                                                  │
│  用户层                                                             │
│  └─ 接收 ACL_ERROR_RT_INVALID_SYMBOL                                │
│                                                                     │
└─────────────────────────────────────────────────────────────────────┘
```

### 5.4 参数校验错误码

| 校验失败场景 | 返回错误码 | 校验位置 |
|------------|----------|---------|
| symbol 为 NULL | ACL_ERROR_INVALID_PARAM | ACL impl 层 |
| devPtr/size 为 NULL | ACL_ERROR_INVALID_PARAM | ACL impl 层 |
| count == 0 | ACL_SUCCESS（无操作，与 CUDA 对齐） | ACL impl 层 |
| count > dstMax | ACL_ERROR_INVALID_PARAM | ACL impl 层 |
| kind 非法（FromSymbol 非 D2H/DEFAULT） | ACL_ERROR_INVALID_PARAM | ACL impl 层 |
| kind 非法（ToSymbol 非 H2D/DEFAULT） | ACL_ERROR_INVALID_PARAM | ACL impl 层 |
| offset + count > symbolSize | ACL_ERROR_INVALID_PARAM | ACL impl 层 |
| 符号未找到 | ACL_ERROR_RT_INVALID_SYMBOL | RT API 层 |
| context 为 NULL | ACL_ERROR_RT_CONTEXT_NULL | RT API 层 |
| Program 基地址为 NULL | ACL_ERROR_RT_INTERNAL_ERROR | 符号管理层 |

---

## 6. 处理流程

### 6.1 符号注册流程

```mermaid
sequenceDiagram
    participant Compiler as 编译器
    participant UserApp as 用户程序
    participant RT as RT API层
    participant SymbolTable as 符号表
    participant Program as Program模块

    Compiler->>UserApp: 生成注册代码
    UserApp->>RT: rtRegisterVariable(binHandle, hostVar, name, size, flags)
    RT->>SymbolTable: Instance()->Register()
    SymbolTable->>Program: SymbolOffset(deviceVarName)
    Program-->>SymbolTable: 返回偏移量
    Note over SymbolTable: 创建 SymbolEntry<br/>存入 symbolMap_
    SymbolTable-->>RT: RT_ERROR_NONE
    RT-->>UserApp: 注册完成
```

**关键步骤**：
1. 编译器生成 `rtRegisterVariable` 注册代码
2. RT API 层调用 `SymbolTable::Register`
3. 符号表通过 `Program::SymbolOffset` 获取设备符号偏移量
4. 创建 `SymbolEntry` 存入 `symbolMap_`
5. 若已注册，更新现有条目并打印 warning

### 6.2 符号地址查询流程

```mermaid
sequenceDiagram
    participant UserApp as 用户程序
    participant ACL as ACL接口层
    participant ACLImpl as ACL实现层
    participant RT as RT API层
    participant SymbolTable as 符号表
    participant Program as Program模块
    participant Context as Context

    UserApp->>ACL: aclrtGetSymbolAddress(symbol, &devPtr)
    ACL->>ACLImpl: aclrtGetSymbolAddressImpl()
    Note over ACLImpl: ACL_REQUIRES_NOT_NULL 校验<br/>ACL_PROFILING_REG
    ACLImpl->>RT: rtSymbolLookup(symbol, &devPtr, &size)
    RT->>Context: CurrentContext()
    Context-->>RT: 返回当前 Context
    Note over RT: 获取 deviceId
    RT->>SymbolTable: GetDeviceAddress(hostVar, deviceId)
    SymbolTable->>SymbolTable: Lookup(hostVar)
    SymbolTable->>Program: GetBinAlignBaseAddr(deviceId)
    Program-->>SymbolTable: baseAddrAlign_[deviceId]
    Note over SymbolTable: devPtr = baseAddr + offset
    SymbolTable-->>RT: RT_ERROR_NONE / RT_ERROR_INVALID_SYMBOL
    Note over RT: GetRtExtErrCodeAndSetGlobalErr<br/>转换为 ACL 外部错误码
    RT-->>ACLImpl: ACL_RT_SUCCESS / ACL_ERROR_RT_INVALID_SYMBOL
    ACLImpl-->>ACL: ACL_SUCCESS / 错误码
    ACL-->>UserApp: 返回结果
```

### 6.3 符号内存拷贝流程

```mermaid
flowchart TD
    A[aclrtMemcpyFromSymbol 入口] --> B{参数校验}
    B -->|dst/symbol NULL| C[返回 ACL_ERROR_INVALID_PARAM]
    B -->|count == 0| C
    B -->|dstMax == 0| C
    B -->|count > dstMax| C
    B -->|校验通过| D[调用 rtSymbolLookup]
    D --> E{符号找到?}
    E -->|否| F[返回 ACL_ERROR_RT_INVALID_SYMBOL]
    E -->|是| G[获取 devPtr 和 symbolSize]
    G --> H{offset + count <= symbolSize?}
    H -->|否| C
    H -->|是| I[MemcpyKindTranslate]
    I --> J{kind 有效?}
    J -->|否| C
    J -->|是| K[计算 srcAddr = devPtr + offset]
    K --> L{同步 or 异步?}
    L -->|同步| M[调用 rtMemcpy]
    L -->|异步| N[调用 rtMemcpyAsync]
    M --> O[返回 ACL_GET_ERRCODE_RTS]
    N --> O
```

---

## 7. 单元测试设计

### 7.1 测试文件

```cpp
// 文件: tests/ut/acl/testcase/acl_symbol_unittest.cpp

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "acl/acl_rt.h"
#include "acl_stub.h"

using namespace testing;

class UTEST_ACL_Symbol : public Test {
public:
    void SetUp() override
    {
        Mock::VerifyAndClear((void *)(&MockFunctionTest::aclStubInstance()));
    }
    void TearDown() override
    {
        Mock::VerifyAndClear((void *)(&MockFunctionTest::aclStubInstance()));
    }
};
```

### 7.2 测试场景覆盖

#### aclrtGetSymbolAddress 测试

| 测试用例 | 场景 | Mock 设置 | 预期结果 |
|---------|------|----------|---------|
| GetSymbolAddress_NullSymbol | symbol 为 NULL | 无 mock | ACL_ERROR_INVALID_PARAM |
| GetSymbolAddress_NullDevPtr | devPtr 为 NULL | 无 mock | ACL_ERROR_INVALID_PARAM |
| GetSymbolAddress_SymbolNotFound | 符号未找到 | rtSymbolLookup 返回 ACL_ERROR_RT_INVALID_SYMBOL | ACL_ERROR_RT_INVALID_SYMBOL |
| GetSymbolAddress_Success | 正常调用 | rtSymbolLookup 返回 RT_ERROR_NONE | ACL_SUCCESS |

#### aclrtMemcpyFromSymbol 测试

| 测试用例 | 场景 | Mock 设置 | 预期结果 |
|---------|------|----------|---------|
| MemcpyFromSymbol_NullDst | dst 为 NULL | 无 mock | ACL_ERROR_INVALID_PARAM |
| MemcpyFromSymbol_NullSymbol | symbol 为 NULL | 无 mock | ACL_ERROR_INVALID_PARAM |
| MemcpyFromSymbol_ZeroCount | count == 0 | 无 mock | ACL_SUCCESS（无操作） |
| MemcpyFromSymbol_CountOverDstMax | count > dstMax | 无 mock | ACL_ERROR_INVALID_PARAM |
| MemcpyFromSymbol_InvalidKind | kind 非 D2H/DEFAULT（如传入 H2D） | 无 mock | ACL_ERROR_INVALID_PARAM |
| MemcpyFromSymbol_SymbolNotFound | 符号未找到 | rtSymbolLookup 返回 ACL_ERROR_RT_INVALID_SYMBOL | ACL_ERROR_RT_INVALID_SYMBOL |
| MemcpyFromSymbol_OffsetOverflow | offset + count > symbolSize | rtSymbolLookup 设置 symbolSize=5 | ACL_ERROR_INVALID_PARAM |
| MemcpyFromSymbol_Success | 正常调用 | rtSymbolLookup + rtMemcpy 成功 | ACL_SUCCESS |

### 7.3 Mock 设计

```cpp
// Mock rtSymbolLookup 返回 ACL 外部错误码
EXPECT_CALL(MockFunctionTest::aclStubInstance(), rtSymbolLookup(_, _, _))
    .WillOnce(Return(ACL_ERROR_RT_INVALID_SYMBOL));

// Mock rtSymbolLookup 设置 symbolSize 并返回成功
EXPECT_CALL(MockFunctionTest::aclStubInstance(), rtSymbolLookup(_, _, _))
    .WillOnce(DoAll(SetArgPointee<2>(symbolSize), Return(RT_ERROR_NONE)));

// Mock rtMemcpy 返回成功
EXPECT_CALL(MockFunctionTest::aclStubInstance(), rtMemcpy(_, _, _, _, _))
    .WillOnce(Return(RT_ERROR_NONE));
```

---

## 8. 依赖关系

### 8.1 核心依赖

| 依赖模块 | 依赖接口/数据 | 用途 |
|---------|-------------|------|
| Program | `SymbolOffset(deviceVarName, length)` | 获取设备符号偏移量 |
| Program | `baseAddrAlign_[deviceId]` | 获取 binary 设备基地址 |
| Context | `CurrentContext()` | 获取当前上下文和 deviceId |
| Memory | `rtMemcpy` | 同步内存拷贝 |
| Memory | `rtMemcpyAsync` | 异步内存拷贝 |
| Error | `GetRtExtErrCodeAndSetGlobalErr` | RT→ACL 错误码转换 |
| Error | `errcode_manage.cc` | 错误码映射表 |

### 8.2 设备地址计算公式

```
deviceSymbolAddr[deviceId] = Program::baseAddrAlign_[deviceId] + entry->deviceSymbolOffset
```

**说明**：
- `baseAddrAlign_[deviceId]`：binary 加载到指定设备后的基地址（每个设备独立，存储在 Program 对象中）
- `deviceSymbolOffset`：符号在 binary 内的偏移量（注册时从 ELF 解析，所有设备相同）

### 8.3 多设备场景处理

#### 8.3.1 Lazy Load 触发机制

符号查询时，若 binary 未加载到当前设备，触发延迟加载：

```mermaid
flowchart TD
    A[GetDeviceAddress] --> B[Lookup hostVar]
    B --> C[获取 Program]
    C --> D[CheckLoaded2Device]
    D --> E{已加载?}
    E -->|是| F[GetBinAlignBaseAddr]
    E -->|否| G[触发延迟加载]
    G --> H[分配设备内存]
    H --> I[H2D 拷贝 binary]
    I --> J[设置 baseAddrAlign_]
    J --> F
    F --> K[计算 devPtr = baseAddr + offset]
```

#### 8.3.2 跨设备访问限制

| 场景 | 行为 | 说明 |
|-----|------|------|
| 符号注册 | 与 Device 无关 | 注册时仅存储 hostVar → offset 映射 |
| Device 0 首次查询 | 触发 lazy load 到 Device 0 | 设置 `baseAddrAlign_[0]` |
| Device 1 首次查询 | 触发 lazy load 到 Device 1 | 设置 `baseAddrAlign_[1]` |
| 切换 Device 后查询 | 返回对应设备地址 | `devPtr[0] != devPtr[1]` |

**代码示例**：
```cpp
// Device 0 首次查询，触发 lazy load
aclrtSetDevice(0);
aclrtGetSymbolAddress(&symbol, &devPtr0);  // baseAddrAlign_[0] + offset

// Device 1 首次查询，触发 lazy load
aclrtSetDevice(1);
aclrtGetSymbolAddress(&symbol, &devPtr1);  // baseAddrAlign_[1] + offset

// 不同设备返回不同地址
assert(devPtr0 != devPtr1);
```

### 8.4 Program 卸载清理

在 `Program::~Program()` 析构函数中调用 `SymbolTable::Instance()->RemoveByBinHandle(this)` 清理符号表，确保所有卸载路径（显式卸载、隐式卸载）都能触发清理，避免 UAF 问题。

---

## 9. 版本信息

| 项目 | 版本/日期 |
|-----|---------|
| 文档版本 | v1.0 |
| 创建日期 | 2026-04-28 |
| CANN 版本 | 8.0+ |
| 对标 CUDA | Runtime API 符号接口 |