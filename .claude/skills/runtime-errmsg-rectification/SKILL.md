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

## 如何区分用户错误 vs 内部错误

**核心判断原则**：**用户能否自闭环？**

### 判断流程

```
错误发生 → 用户能否通过修改参数/环境/调用方式解决？
           ├─ YES → 用户错误（使用 EE错误码 + REPORT_INNER_ERROR）
           └─ NO  → 内部错误（仅日志 RT_LOG_ERROR，不上报）
```

### 快速判断表格

| 判断维度 | 用户错误（上报EE） | 内部错误（仅日志） |
|---------|------------------|------------------|
| **参数来源** | 用户传入参数导致错误 | 内部变量/系统返回值导致错误 |
| **可控性** | 用户可修改参数解决 | 用户无法控制（系统/硬件问题） |
| **自闭环** | 用户可通过文档指导自行解决 | 需要技术支持介入 |

### 三问判断法

**只要有一个YES，就是用户错误，必须上报EE错误码：**

1. **参数来源问**：错误参数是用户传入的吗？
2. **可控性问**：用户能否通过修改自己的行为解决？
3. **自闭环问**：文档能否指导用户自行解决？

### 特殊情况：标准函数失败（EE1020）

**关键判断**：标准函数的参数是否有用户参数？

| 情况 | 参数来源 | 处理方式 |
|------|---------|---------|
| **有用户参数** | `memcpy_s(dest=userPtr, ...)` | ✅ 上报 EE1020（用户参数导致失败） |
| **全内部参数** | `memcpy_s(dest=internalBuf, ...)` | ❌ 仅日志 RT_LOG_ERROR（内部错误） |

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
RT_LOG_ERROR("Failed to call memcpy_s to copy internal buffer, retCode=%#x.", ret);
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

## Common Mistakes

| 问题 | 正确做法 |
|------|---------|
| 使用 EH错误码 | 改用 EE系列 |
| 用户错误用仅日志 | 使用 REPORT_INNER_ERROR + EE错误码 |
| 内部错误用用户错误码 | 改用 RT_LOG_ERROR（不上报） |
| **修改返回值** | **保持原有返回值**（如 ACL_ERROR_INVALID_PARAM） |
| **修改日志级别** | **保持原有级别**（RT_LOG_ERROR不改成WARNING） |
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
6. [ ] 内部错误仅日志（RT_LOG_ERROR）
7. [ ] 枚举参数打印描述
8. [ ] 内部日志使用 "Failed to" 句式
9. [ ] 使用完整动词+句号
10. [ ] **不整改 RT_LOG_ERROR 等普通日志**
11. [ ] **不修改返回值**（保持原有返回码）
12. [ ] **不修改日志级别**（ERROR保持ERROR，不改WARNING/DEBUG）

## Related Files

- `src/dfx/error_manager/error_code.json` — Runtime错误码定义（EE1001-EE1020）
- `src/dfx/error_manager/error_manager.h` — Runtime错误上报宏定义
- `include/external/acl/acl_base.h` — aclError类型