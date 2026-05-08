---
name: acl-errmsg-rectification
description: Use when rectifying ACL errmsg, optimizing error messages, selecting EH error codes (EH0001-EH0013), fixing ReportInputError calls, reviewing ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT usage, or handling ACL error reporting in src/acl. Keywords: errmsg rectification, error message, 错误信息整改, 参数非法, 空指针, invalid parameter, null pointer, EH error code.
---

# acl-errmsg-rectification

## Overview

标准化 ACL 错误信息整改，提升用户可读性和问题定位效率。

**核心原则**：用户错误指导自闭环，内部错误精确定位。

**ACL 使用 EH 系列错误码**（EH0001-EH0013）。

## 整改范围

**仅整改错误上报，不改业务逻辑**：

- ✅ **整改**：`ReportInputError`、`ReportInnerError`、`ACL_LOG_INNER_ERROR`的错误信息内容
- ❌ **不整改**：`ACL_LOG_ERROR`、`ACL_LOG_DEBUG`、`ACL_LOG_INFO`、`ACL_LOG_WARN`等普通日志
- ❌ **不修改**：返回值（如 `ACL_ERROR_INVALID_PARAM` 保持不变）
- ❌ **不修改**：日志级别（如 `ACL_LOG_ERROR` 保持 ERROR 级别，不改成 WARN/DEBUG）

## 如何区分用户错误 vs 内部错误

**核心判断原则**：**用户能否自闭环？**

### 判断流程

```
错误发生 → 用户能否通过修改参数/环境/调用方式解决？
           ├─ YES → 用户错误（使用 EH错误码 + ReportInputError）
           └─ NO  → 内部错误（仅日志 ACL_LOG_ERROR，不上报）
```

### 详细判断表格

| 判断维度 | 用户错误（上报EH） | 内部错误（仅日志） |
|---------|------------------|------------------|
| **参数来源** | 用户传入参数导致错误 | 内部变量/系统返回值导致错误 |
| **可控性** | 用户可修改参数解决 | 用户无法控制（系统/硬件问题） |
| **自闭环** | 用户可通过文档指导自行解决 | 需要技术支持介入 |
| **典型场景** | 参数非法、空指针、不支持特性 | 内存不足、驱动异常、硬件故障 |

### 典型场景对照

#### ✅ 用户错误（必须上报 EH错误码）

| 场景 | 参数来源 | 错误码 | 用户如何自闭环 |
|------|---------|--------|---------------|
| **空指针参数** | 用户传入 `nullptr` | EH0002/EH0008 | 用户传入有效指针 |
| **参数值非法** | 用户传入无效值（如 priority=-1） | EH0007/EH0009 | 用户传入合法值 |
| **特性不支持** | 用户调用不支持API | EH0006/EH0011 | 用户避免调用该API |
| **路径非法** | 用户传入非法路径 | EH0003 | 用户传入合法路径 |
| **内存分配失败** | 用户请求过大内存 | EH0010 | 用户减少内存请求 |

#### ❌ 内部错误（仅日志 ACL_LOG_ERROR，不上报）

| 场景 | 参数来源 | 用户能否自闭环 |
|------|---------|---------------|
| **系统内存不足** | OS返回ENOMEM | ❌ 用户无法控制OS内存 |
| **驱动版本不兼容** | 驱动返回错误 | ❌ 用户需升级驱动（技术支持） |
| **NPU硬件故障** | 硬件返回错误 | ❌ 用户无法修复硬件 |
| **网络连接异常** | 网络库返回错误 | ❌ 用户无法控制网络 |
| **内部逻辑错误** | 内部变量计算错误 | ❌ 用户无法修改内部逻辑 |

### 特殊情况：标准函数失败（EH0013）

**关键判断**：标准函数的参数是否有用户参数？

| 情况 | 参数来源 | 处理方式 |
|------|---------|---------|
| **有用户参数** | `memcpy_s(dest=userPtr, ...)` | ✅ 上报 EH0013（用户参数导致失败） |
| **全内部参数** | `memcpy_s(dest=internalBuf, ...)` | ❌ 仅日志 ACL_LOG_ERROR（内部错误） |

**示例对比**：

```cpp
// ✅ 有用户参数 → 上报 EH0013
acl::AclErrorLogManager::ReportInputError(acl::STANDARD_FUNC_FAILED_MSG,
    std::vector<const char *>({"func1", "func2", ...}),
    std::vector<const char *>({__func__, "memcpy_s", ..., "dest=userPtr"}));

// ❌ 全内部参数 → 仅日志
ACL_LOG_ERROR("Failed to call memcpy_s to copy internal buffer, retCode=%#x.", ret);
```

### 快速判断口诀

**三问判断法**：

1. **参数来源问**：错误参数是用户传入的吗？
   - YES → 用户错误
   - NO → 内部错误

2. **可控性问**：用户能否通过修改自己的行为解决？
   - YES → 用户错误
   - NO → 内部错误

3. **自闭环问**：文档能否指导用户自行解决？
   - YES → 用户错误
   - NO → 内部错误

**只要有一个YES，就是用户错误，必须上报EH错误码。**

## 用户参数来源判断（ACL API Mapping）

### 核心规则

**头文件接口（`include/external/acl/*.h`）的所有参数 = 用户参数**

```c
// 头文件接口定义（用户直接调用）
ACL_FUNC_VISIBILITY aclError aclrtMalloc(void **devPtr, size_t size, size_t alignment);

// ↑ 所有参数都是用户参数：devPtr、size、alignment
```

### 接口层级关系

| 层级 | 文件位置 | 参数来源 | 判断规则 |
|------|---------|---------|---------|
| **头文件接口** | `include/external/acl/*.h` | 用户传入 | ✅ **全是用户参数** |
| **Impl实现层** | `src/acl/aclrt_impl/*.cpp` | 头文件转发 | ✅ 从头文件来的 = 用户参数 |
| **内部调用** | Impl内部的私有函数 | 内部变量 | ❌ 内部变量 = 内部参数 |

### 典型调用链分析

**示例：aclrtMalloc调用链**

```
用户调用 aclrtMalloc(devPtr, size, alignment)
         ↓
头文件接口（include/external/acl/acl_rt.h）
         ↓ 所有参数都是用户参数
Impl实现（src/acl/aclrt_impl/memory.cpp::aclrtMallocImpl）
         ↓ 参数来源判断：
         ├─ devPtr、size、alignment → ✅ 用户参数（从头文件转发）
         └─ 内部变量（如 ret、rtPtr） → ❌ 内部参数（Impl内部定义）
```

### 判断示例

**场景1：Impl层参数检查**

```cpp
// src/acl/aclrt_impl/memory.cpp::aclrtMallocImpl
aclError aclrtMallocImpl(void **devPtr, size_t size, size_t alignment) {
    // ✅ devPtr是用户参数（从头文件转发）
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(devPtr);
    
    // ✅ size是用户参数（从头文件转发）
    ACL_REQUIRES_POSITIVE_REPORT(size);
    
    // ❌ rtErr是内部参数（Impl内部定义）
    const rtError_t rtErr = rtMalloc(devPtr, size, alignment);
    if (rtErr != RT_ERROR_NONE) {
        ACL_LOG_CALL_ERROR("Failed to call rtMalloc, runtime result = %d.", rtErr);  // 仅日志
        return ACL_GET_ERRCODE_RTS(rtErr);
    }
}
```

**场景2：内部私有函数参数**

```cpp
// 内部私有函数（非API接口）
static aclError ValidateMemcpyParams(void *dst, void *src, size_t size) {
    // ❓ 这里的参数来源需要追溯调用链：
    // - 如果调用者是 Impl 函数（参数来自头文件）→ ✅ 用户参数
    // - 如果调用者是内部函数（参数是内部变量）→ ❌ 内部参数
}
```

### ACL API Mapping 参考

**完整API映射见**：`ACL_API_MAPPING.md`

**主要接口分类**：

| 分类 | 头文件接口示例 | Impl实现 |
|------|--------------|---------|
| **Device** | `aclrtSetDevice` | `aclrtSetDeviceImpl` (device.cpp) |
| **Stream** | `aclrtCreateStream` | `aclrtCreateStreamImpl` (stream.cpp) |
| **Event** | `aclrtCreateEvent` | `aclrtCreateEventImpl` (event.cpp) |
| **Memory** | `aclrtMalloc` | `aclrtMallocImpl` (memory.cpp) |
| **Context** | `aclrtCreateContext` | `aclrtCreateContextImpl` (context.cpp) |
| **Kernel** | `aclrtLaunchKernel` | `aclrtLaunchKernelImpl` (kernel.cpp) |

**关键特征**：
- Impl 后缀函数的参数 = 头文件接口参数（用户参数）
- Impl 内部定义的变量 = 内部参数

### 快速判断流程

```
错误发生 → 参数来源追溯
         ├─ 头文件接口参数 → ✅ 用户错误（上报EH）
         └─ Impl内部变量 → ❌ 内部错误（仅日志）
```

## ACL 错误码速查表（EH系列）

| 错误码 | 适用场景 | 典型用法 |
|--------|---------|---------|
| **EH0001** | 参数非法（兜底） | 通用参数错误 |
| **EH0002** | 空指针（简单） | `Argument [%s] must not be null.` |
| **EH0007** | 参数非法+期望值 | `value %s for parameter %s is invalid. Expected: %s.` |
| **EH0008** | 空指针+函数失败 | `%s failed because %s cannot be a NULL pointer.` |
| **EH0009** | 参数非法+Reason | `Value %s for parameter %s is invalid. Reason: %s.` |
| **EH0010** | 内存分配失败 | `Failed to allocate %s bytes host memory for ACL.` |
| **EH0006** | 特性不支持 | `%s is not supported. Reason: %s.` |
| **EH0011** | 系统/设备不支持 | `The current system or device does not support %s.` |
| **EH0013** | 标准函数失败 | `%s failed. Reason: Standard function %s failed. [Errno %s] %s.` |

**优先级**：EH0007 > EH0009 > EH0013

**注意**：EH0014不存在，标准函数失败使用EH0013。

## 常用检查宏（推荐使用）

```cpp
// 空指针检查
ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(stream);

// 参数非法+期望值
ACL_CHECK_INVALID_VALUE_WITH_EXPECT(size > 0, size, "must be greater than zero");

// 参数非法+原因
ACL_CHECK_INVALID_PARAM_WITH_REASON(priority < 0, priority, "must be in range [0, 2]");

// 内存分配失败
ACL_CHECK_MALLOC_RESULT_REPORT_RET(ptr, 1024, ACL_ERROR_BAD_ALLOC);

// 正数检查
ACL_REQUIRES_POSITIVE_REPORT(size);
```

## Common Patterns

### 1. 参数非法+期望值（EH0007）

```cpp
// 使用宏（推荐）
ACL_CHECK_INVALID_VALUE_WITH_EXPECT(priority >= 0 && priority <= 2, priority, "[0, 2]");

// 手动上报
const std::string priorityVal = std::to_string(priority);
acl::AclErrorLogManager::ReportInputError(acl::INVALID_VALUE_MSG,
    std::vector<const char *>({"func", "value", "param", "expect"}),
    std::vector<const char *>({__func__, priorityVal.c_str(), "priority", "[0, 2]"}));
```

### 2. 空指针检查（EH0008）

```cpp
// 使用宏（推荐）
ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(stream);

// 手动上报
acl::AclErrorLogManager::ReportInputError(acl::NULL_POINTER_FUNC_MSG,
    std::vector<const char *>({"func", "param"}),
    std::vector<const char *>({__func__, "stream"}));
```

### 3. 标准函数失败（EH0013）

**有用户参数**（上报）：
```cpp
acl::AclErrorLogManager::ReportInputError(acl::STANDARD_FUNC_FAILED_MSG,
    std::vector<const char *>({"func1", "func2", "ret_code", "reason", "extend_info"}),
    std::vector<const char *>({__func__, "memcpy_s", strerror(errno), errno_str, "src=%p"}));
```

**全内部参数**（仅日志）：
```cpp
ACL_LOG_ERROR("Failed to call memcpy_s to copy internal buffer, retCode=%#x.", ret);
```

### 4. 内存分配失败（EH0010）

```cpp
ACL_CHECK_MALLOC_RESULT_REPORT_RET(ptr, 1024, ACL_ERROR_BAD_ALLOC);
```

### 5. 特性不支持（EH0006/EH0011）

```cpp
// 特性不支持
acl::AclErrorLogManager::ReportInputError(acl::UNSUPPORTED_FEATURE_MSG,
    std::vector<const char *>({"feature", "reason"}),
    std::vector<const char *>({"aclrtMallocCached", "current chip version"}));

// 系统/设备不支持
acl::AclErrorLogManager::ReportInputError(acl::UNSUPPORTED_SYSTEM_MSG,
    std::vector<const char *>({"func"}),
    std::vector<const char *>({"aclrtMallocCached"}));
```

### 6. 内部错误日志句式（Failed to...）

**ACL_LOG_INNER_ERROR 必须以 "Failed to" 开头**：

```cpp
// ✅ 正确：以 Failed to 开头
ACL_LOG_INNER_ERROR("Failed to init runtime platform info.");
ACL_LOG_INNER_ERROR("Failed to get platform info, SocVersion = %s.", socVersion.c_str());
ACL_LOG_INNER_ERROR("Failed to convert strVal to digital value.");

// ❌ 错误：不以 Failed to 开头（常见问题）
ACL_LOG_INNER_ERROR("init runtime platform info failed");  // ❌ 应改为 Failed to init...
ACL_LOG_INNER_ERROR("get platform info failed");           // ❌ 应改为 Failed to get...
ACL_LOG_INNER_ERROR("strVal cannot be converted");         // ❌ 应改为 Failed to convert...
```

## Common Mistakes

| 问题 | 正确做法 |
|------|---------|
| 使用 EE错误码 | 改用 EH系列 |
| 用户错误用仅日志 | 使用 ReportInputError + EH错误码 |
| 内部错误用用户错误码 | 改用 ACL_LOG_ERROR（不上报） |
| 使用 EH0014（不存在） | 改用 EH0013 |
| 整改 ACL_LOG_ERROR | **不整改**（仅日志） |
| **修改返回值** | **保持原有返回值**（如 ACL_ERROR_INVALID_PARAM） |
| **修改日志级别** | **保持原有级别**（ACL_LOG_ERROR不改成WARN） |
| 打印枚举数值 | 使用描述转换函数 |
| **ACL_LOG_INNER_ERROR不以Failed to开头** | 使用 `"Failed to..."` 句式 |
| 使用不完整动词 | 使用完整动词（allocate/configure） |
| 使用感叹号 | 使用句号 `.` |

## Review Checklist

1. [ ] 错误码使用 EH系列
2. [ ] 错误码选择正确（参考优先级）
3. [ ] 用户错误指导自闭环
4. [ ] Arglist参数匹配（参考 error_code.json）
5. [ ] 不重复上报
6. [ ] 内部错误仅日志（ACL_LOG_ERROR）
7. [ ] 枚举参数打印描述
8. [ ] 内部日志使用 "Failed to" 句式
9. [ ] 使用完整动词+句号
10. [ ] **不整改 ACL_LOG_ERROR 等普通日志**
11. [ ] **不修改返回值**（保持原有 aclError）
12. [ ] **不修改日志级别**（ERROR保持ERROR，不改WARN/DEBUG）

## Arglist参数匹配检查

**检查步骤**：
1. 打开 `src/dfx/error_manager/error_code.json`
2. 找到对应错误码的 `Arglist` 字段
3. 确保参数数量一致
4. 确保参数名称对应（顺序匹配）

**示例**（EH0009）：
```json
"ErrCode": "EH0009",
"ErrMessage": "%s failed. Value %s for parameter %s is invalid. Reason: %s.",
"Arglist": "func, value, param, reason"
```

**代码实现**：
```cpp
acl::AclErrorLogManager::ReportInputError(acl::INVALID_PARAM_REASON_MSG,
    std::vector<const char *>({"func", "value", "param", "reason"}),  // ← 对应Arglist
    std::vector<const char *>({__func__, value_str, "param_name", "reason_str"}));
```

## 优秀示例参考

**真实代码示例（src/acl/aclrt_impl/acl.cpp）**：

### 1. 参数非法上报（Line 288）
```cpp
acl::AclErrorLogManager::ReportInputError(acl::INVALID_PARAM_REASON_MSG,
    std::vector<const char *>({"func", "value", "param", "reason"}),
    std::vector<const char *>({__func__, strConfig.c_str(), "err_msg mode",
        "err_msg mode config is invalid, only support INTERNAL_MODE and PROCESS_MODE"}));
return ACL_ERROR_INVALID_PARAM;  // ← 返回值保持不变
```

### 2. 标准函数失败上报（Line 985）
```cpp
acl::AclErrorLogManager::ReportInputError(acl::STANDARD_FUNC_FAILED_MSG,
    std::vector<const char *>({"func1", "func2", "ret_code", "reason", "extend_info"}),
    std::vector<const char *>({__func__, "strcpy_s", strcpyRetVal.c_str(),
        strerror(strcpyRet), extendInfo.c_str()}));
```

## Related Files

- `src/dfx/error_manager/error_code.json` — ACL错误码定义（EH0001-EH0013）
- `src/acl/common/log_inner.h` — ACL错误上报宏和常量定义
- `include/external/acl/acl_base.h` — aclError类型