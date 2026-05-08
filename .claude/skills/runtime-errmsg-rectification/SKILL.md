---
name: runtime-errmsg-rectification
description: Use when optimizing Runtime error messages, selecting Runtime error codes (EE series), or reviewing Runtime error handling code
---

# runtime-errmsg-rectification

## Overview

标准化 Runtime 错误信息整改，提升用户可读性和问题定位效率。

**核心原则**：用户错误指导自闭环，内部错误精确定位。

**Runtime 使用 EE 系列错误码**（EE1001-EE1020）。

## 整改范围

**仅整改错误上报，不改业务逻辑**：

- ✅ **整改**：`REPORT_INNER_ERROR`、`REPORT_INPUT_ERROR`的错误信息内容
- ❌ **不整改**：`RT_LOG_ERROR`、`RT_LOG_DEBUG`、`RT_LOG_INFO`、`RT_LOG_WARNING`等普通日志
- ❌ **不修改**：返回值（如 `ACL_ERROR_INVALID_PARAM` 保持不变）
- ❌ **不修改**：日志级别（如 `RT_LOG_ERROR` 保持 ERROR 级别，不改成 WARNING/DEBUG）

## Runtime 错误码速查表（EE系列）

| 错误码 | 适用场景 | 典型用法 |
|--------|---------|---------|
| **EE1001** | 参数非法（兜底） | `The argument is invalid. Reason: %s.` |
| **EE1003** | 参数非法+期望值 | `value %s for parameter %s is invalid. Expected: %s.` |
| **EE1004** | 空指针+函数失败 | `%s failed because %s cannot be a NULL pointer.` |
| **EE1005** | 系统/设备不支持 | `The current system or device does not support %s.` |
| **EE1006** | 执行失败不支持 | `%s execution failed because %s is not supported.` |
| **EE1011** | 参数非法+Reason | `Value %s for parameter %s is invalid. Reason: %s.` |
| **EE1013** | 内存分配失败 | `Failed to allocate %s bytes host memory for Runtime.` |
| **EE1017** | 参数非法+Reason（无value） | `Parameter %s is invalid. Reason: %s.` |
| **EE1018** | API调用序列错误 | `%s failed. Reason: %s.` |
| **EE1020** | 标准函数失败 | `%s failed. Reason: Standard function %s failed. [Errno %s] %s.` |
| **EE1021** | 算子执行失败 | `OP[%s] execution failed on device %s. Error type: %s. Details: %s` |

**优先级**：EE1003 > EE1011 > EE1020

## Runtime 错误上报机制

### 用户错误上报

```cpp
// 使用 REPORT_INNER_ERROR（推荐）
REPORT_INNER_ERROR("EE1003", 
    "%s failed because value %s for parameter %s is invalid. Expected value: %s.",
    __func__, value, param_name, expected_value);

// 使用 REPORT_INPUT_ERROR（批量参数）
REPORT_INPUT_ERROR("EE1003", 
    std::vector<std::string>{"func", "value", "param", "expect"},
    std::vector<std::string>{__func__, value_str, param_name, expected_value});
```

### 内部错误日志

```cpp
// 仅日志，不上报
RT_LOG_ERROR("Failed to call memcpy_s to copy internal buffer, retCode=%#x.", ret);
```

## Common Patterns

### 1. 参数非法+期望值（EE1003）

```cpp
REPORT_INNER_ERROR("EE1003", 
    "%s failed because value %s for parameter %s is invalid. Expected value: %s.",
    __func__, std::to_string(priority).c_str(), "priority", "[0, 2]");
```

### 2. 空指针检查（EE1004）

```cpp
if (stream == nullptr) {
    REPORT_INNER_ERROR("EE1004", 
        "%s failed because %s cannot be a NULL pointer.",
        __func__, "stream");
    return ACL_ERROR_INVALID_PARAM;
}
```

### 3. 标准函数失败（EE1020）

**有用户参数**（上报）：
```cpp
REPORT_INNER_ERROR("EE1020", 
    "%s failed. Reason: Standard function memcpy_s failed. [Errno %s] %s. src=%p, dest=%p.",
    __func__, strerror(errno), errno_str, src, dest);
```

**全内部参数**（仅日志）：
```cpp
ACL_LOG_ERROR("Failed to call memcpy_s to copy internal buffer, retCode=%#x.", ret);
```

### 4. 内存分配失败（EE1013）

```cpp
REPORT_INNER_ERROR("EE1013", 
    "Failed to allocate %s bytes host memory for Runtime.",
    std::to_string(size).c_str());
```

### 5. 系统/设备不支持（EE1005）

```cpp
REPORT_INNER_ERROR("EE1005", 
    "The current system or device does not support %s.",
    __func__);
```

### 6. API调用序列错误（EE1018）

```cpp
REPORT_INNER_ERROR("EE1018", 
    "%s failed. Reason: %s.",
    __func__, "context not initialized");
```

### 7. 算子执行失败（EE1021）

```cpp
// 算子执行失败，包含设备信息、错误类型和详细错误描述
std::string opName = "MatMul";
std::string deviceInfo = "device(0), aicore[0-3]";
std::string errorType = "Data Error";  // 或 "Configuration Error", "Hardware Error", "Resource Conflict"
std::string errorDetails = "aicore(0): divide by zero. [error_code: 0x0000000000000008]; ";

REPORT_INPUT_ERROR("EE1021",
    std::vector<std::string>{"op_name", "device_info", "error_type", "error_details"},
    std::vector<std::string>{opName, deviceInfo, errorType, errorDetails});
```

**错误类型分类**：
- **Data Error**: 数据相关错误（INF/NAN、除零、负数开方等）
- **Configuration Error**: 配置相关错误（非法指令、参数错误、地址不对齐等）
- **Hardware Error**: 硬件相关错误（ECC错误、总线错误、超时等）
- **Resource Conflict**: 资源冲突（读写冲突、地址越界等）

## Common Mistakes

| 问题 | 正确做法 |
|------|---------|
| 使用 EH错误码 | 改用 EE系列 |
| 用户错误用仅日志 | 使用 REPORT_INNER_ERROR + EE错误码 |
| 内部错误用用户错误码 | 改用 ACL_LOG_ERROR（不上报） |
| **修改返回值** | **保持原有返回值**（如 ACL_ERROR_INVALID_PARAM） |
| **修改日志级别** | **保持原有级别**（ACL_LOG_ERROR不改成WARN） |
| 打印枚举数值 | 使用描述转换函数 |
| 不以 Failed to 开头 | 内部日志使用 `"Failed to..."` |
| 使用不完整动词 | 使用完整动词（allocate/configure） |
| 使用感叹号 | 使用句号 `.` |

## Review Checklist

1. [ ] 错误码使用 EE系列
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

## Related Files

- `src/dfx/error_manager/error_code.json` — Runtime错误码定义（EE1001-EE1021）
- `src/dfx/error_manager/error_manager.h` — Runtime错误上报宏定义
- `include/external/acl/acl_base.h` — aclError类型
- `src/runtime/core/inc/spec/base_info.hpp` — Runtime错误码宏定义
- `src/runtime/core/src/device/device_error_core_proc.cc` — 设备错误处理实现