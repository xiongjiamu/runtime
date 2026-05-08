---
name: runtime-errmsg-rectification
description: Use when optimizing Runtime error messages, selecting Runtime error codes (EE series), or reviewing Runtime error handling code
---

# runtime-errmsg-rectification

## Overview

标准化 Runtime 错误信息整改，提升用户可读性和问题定位效率。

**核心原则**：用户错误指导自闭环，内部错误精确定位。

**Runtime 使用 EE 系列错误码**（EE1001-EE1020）。

## Error Code 格式与分类

### Error Code 格式

Error Code 以6位字符形式体现，例如 EE1003：

- **第1位**：级别（E=错误, W=警告, I=提示）
- **第2位**：模块（E=Runtime）
- **后4位**：错误码编号
  - **0000~8999**：用户类错误（Runtime 使用 EE1001-EE1020）
  - **9000~9999**：内部错误（Runtime 使用 EE9000-EE9999）

### 错误分类

**用户错误**（Error Code EE1001-EE1020）：
- 由用户使用不当引起或用户可感知的错误
- Error Message 必须能指导用户自闭环问题
- 包括：参数错误、特性不支持、负荷过高、资源不足等
- 使用 `REPORT_INPUT_ERROR` 上报结构化错误

**内部错误**（Error Code EE9000-EE9999）：
- Runtime 内部原因导致的错误
- 包括：网络连接异常、创建资源失败、内部逻辑错误等
- 使用 `REPORT_INNER_ERROR` 上报结构化错误，或仅使用 `RT_LOG()` 打印日志不上报

## 整改范围

**仅整改错误上报，不改业务逻辑**：

- ✅ **整改**：`REPORT_INNER_ERROR`、`REPORT_INPUT_ERROR`的错误信息内容
- ✅ **整改**：宏使用正确性（用户错误用`REPORT_INPUT_ERROR`，内部错误用`REPORT_INNER_ERROR`）
- ❌ **不整改**：`RT_LOG_ERROR`、`RT_LOG_DEBUG`、`RT_LOG_INFO`、`RT_LOG_WARNING`等普通日志
- ❌ **不修改**：返回值（如 `RT_ERROR_INVALID_PARAM` 保持不变）
- ❌ **不修改**：日志级别（如 `RT_LOG_ERROR` 保持 ERROR 级别，不改成 WARNING/DEBUG）

## 整改要求

### 核心规则

1. **用户类错误→非EX9XXX**：用户错误采用非EX9XXX的错误码，使用`REPORT_INPUT_ERROR`上报
2. **用户原因→非EX9XXX**：可能由用户使用不当引起的错误，要上报用户类错误，使用`REPORT_INPUT_ERROR`
3. **内部错误→EX9XXX**：内部原因导致的错误上报EX9XXX错误码，使用`REPORT_INNER_ERROR`
4. **不修改返回值与业务逻辑**：不能修改函数的返回值与业务逻辑

### 详细要求

#### (a) 宏合理性
检查使用的宏是否合理，如果不合理，使用专用的宏来替换。如果没有合适的专用宏，不要强制手动拆分，首先要先分析当前宏的合理性，如果不合理且没有替待的宏可用，需要给出建议。

**专用宏使用场景说明**：

| 宏名称 | 适用场景 | 错误码 | 参数说明 |
|--------|---------|--------|---------|
| **COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER_WITH_PARAM** | 参数非法+期望值（EE1003专用） | EE1003 | param: 参数名, ...: 期望值 |
| **COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER** | 用户错误码（除EE1003） | EE系列 | ERRCODE: 错误码, ...: 格式化参数 |
| **COND_RETURN_EXT_ERRCODE_AND_MSG_INNER** | 内部错误码 | EE9000系列 | format: 格式字符串, ...: 格式化参数 |
| **PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE** | 空指针检查 | EE1004 | PTR: 指针名, RET_CODE: 返回码 |
| **COND_RETURN_AND_MSG_OUTER_WITH_PARAM** | 参数非法+期望值（EE1003专用） | EE1003 | param: 参数值, ...: 期望值 |
| **COND_RETURN_AND_MSG_OUTER** | 用户错误码（除EE1003、EE1001） | EE系列 | ERRCODE: 错误码, ...: 格式化参数 |
| **COND_RETURN_AND_MSG_INNER** | 内部错误码 | EE9000系列 | format: 格式字符串, ...: 格式化参数 |
| **ZERO_RETURN_AND_MSG_OUTER** | 参数值为0检查 | EE1003 | PARAM: 参数名 |

**宏选择流程**：
1. **用户错误 → 判断错误码类型**：
   - EE1003（参数非法+期望值） → `COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER_WITH_PARAM` 或 `COND_RETURN_AND_MSG_OUTER_WITH_PARAM`
   - EE1004（空指针） → `PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE`
   - 其他用户错误码 → `COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER` 或 `COND_RETURN_AND_MSG_OUTER`

2. **内部错误 → 直接使用**：
   - 内部错误码（EE9000系列） → `COND_RETURN_EXT_ERRCODE_AND_MSG_INNER` 或 `COND_RETURN_AND_MSG_INNER`

**使用示例**：

```cpp
// EE1003 - 参数非法+期望值
COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER_WITH_PARAM(
    priority > 2, RT_ERROR_INVALID_PARAM, "priority", "[0, 2]");

// EE1004 - 空指针检查
PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE(stream, RT_ERROR_INVALID_PARAM);

// EE1018 - API调用序列错误
COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER(
    !IsContextInitialized(), RT_ERROR_CONTEXT_NOT_INIT, ErrorCode::EE1018, __func__, "context not initialized");

// EE9001 - 内部错误
COND_RETURN_EXT_ERRCODE_AND_MSG_INNER(
    internalState == nullptr, RT_ERROR_INTERNAL_ERROR, "Internal error: state is null in %s", __func__);
```

#### (b) memcpy_s 安全函数
对于 memcpy_s 等安全函数：
- 若入参为**内部参数**：上报内部错误
- 若入参为**用户传入的参数**：使用 EE1020 错误码（标准函数失败）

#### (c) new/malloc 失败
new/malloc 失败，统一按照外部错误打印，使用错误码 EE1013。

#### (d) 驱动接口
驱动接口报错调用 `DRV_MALLOC_ERROR_PROCESS`，外部调用只能使用 `RT_LOG()` 打印日志。

#### (e) 防御性编程判断
根据整个上下文调用链确认是否为防御性编程。防御性编程指上层已经拦截该异常，理论上不会出现的场景。如果是防御性编程，不需要上报结构化错误，只需要使用 `RT_LOG()` 打印错误日志。

#### (f) 第一现场打印错误日志
上报内部错误的源头需要打印日志，即第一现场需要打印错误日志。

#### (g) 不重复上报结构化错误
需要分析每个函数的完整调用链，不要重复通过 error_manager 上报结构化错误。

#### (h) 日志描述合理性
关注打印的日志描述信息是否合理，语言言简意赅，不能存在语法错误。

#### (i) 资源不足→用户错误
资源不足（包括 OS 系统资源、NPU 芯片资源）归为用户错误，需要上报用户类错误码。网络连接异常、创建资源失败归为内部错误。

## Runtime 错误码速查表（EE系列）

| 错误码 | 适用场景 | 典型用法 |
|--------|---------|---------|
| **EE1001** | 参数非法（兜底） | `The argument is invalid. Reason: %s.` |
| **EE1003** | 参数非法+期望值 | `value %s for parameter %s is invalid. Expected: %s.` |
| **EE1004** | 空指针+函数失败 | `%s failed because %s cannot be a NULL pointer.` |
| **EE1005** | 系统/设备不支持 | `The current system or device does not support %s.` |
| **EE1006** | 执行失败不支持 | `%s execution failed because %s is not supported.` |
| **EE1011** | 参数非法+Reason | `Value %s for parameter %s is invalid. Reason: %s.` |
| **EE1012** | 参数非法（特殊场景） | `%s failed. Value %s for %s is invalid. Reason: %s.` |
| **EE1013** | 内存分配失败 | `Failed to allocate %s bytes host memory for Runtime.` |
| **EE1017** | 参数非法+Reason（无value） | `Parameter %s is invalid. Reason: %s.` |
| **EE1018** | API调用序列错误 | `%s failed. Reason: %s.` |
| **EE1020** | 标准函数失败 | `%s failed. Reason: Standard function %s failed. [Errno %s] %s.` |

**优先级**：EE1003 > EE1011 > EE1020

### 内部错误码速查表（EE9000系列）

Runtime 内部错误码范围：EE9000-EE9999，由各模块自定义。

**使用场景**：
- 内部逻辑错误
- 网络连接异常
- 创建资源失败（非资源不足场景）
- 其他内部原因导致的错误

**上报方式**：
- 使用 `REPORT_INNER_ERROR` 上报结构化错误
- 或仅使用 `RT_LOG_ERROR` 打印日志不上报

**示例错误码**（具体定义由模块自行规划）：
- `EE9001`: 内部逻辑错误
- `EE9002`: 网络连接异常
- `EE9003`: 创建资源失败
- ...

## Runtime 错误上报机制

### 用户错误上报

```cpp
// 使用 REPORT_INPUT_ERROR
REPORT_INPUT_ERROR("EE1003", 
    "%s failed because value %s for parameter %s is invalid. Expected value: %s.",
    __func__, value, param_name, expected_value);

// 使用 REPORT_INPUT_ERROR（批量参数）
REPORT_INPUT_ERROR("EE1003", 
    std::vector<std::string>{"func", "value", "param", "expect"},
    std::vector<std::string>{__func__, value_str, param_name, expected_value});
```

### 内部错误上报

```cpp
// 使用 REPORT_INNER_ERROR 上报内部错误
REPORT_INNER_ERROR("EE9001", 
    "Internal error occurred in %s. Reason: %s.",
    __func__, "resource allocation failed");

// 仅日志，不上报
RT_LOG_ERROR("Failed to call memcpy_s to copy internal buffer, retCode=%#x.", ret);
```

## Common Patterns

### 1. 参数非法+期望值（EE1003）

```cpp
REPORT_INPUT_ERROR("EE1003", 
    "%s failed because value %s for parameter %s is invalid. Expected value: %s.",
    __func__, std::to_string(priority).c_str(), "priority", "[0, 2]");
```

### 2. 空指针检查（EE1004）

```cpp
if (stream == nullptr) {
    REPORT_INPUT_ERROR("EE1004", 
        "%s failed because %s cannot be a NULL pointer.",
        __func__, "stream");
    return RT_ERROR_INVALID_PARAM;
}
```

### 3. 标准函数失败（EE1020）

**有用户参数**（上报）：
```cpp
REPORT_INPUT_ERROR("EE1020", 
    "%s failed. Reason: Standard function memcpy_s failed. [Errno %s] %s. src=%p, dest=%p.",
    __func__, strerror(errno), errno_str, src, dest);
```

**全内部参数**（仅日志）：
```cpp
RT_LOG_ERROR("Failed to call memcpy_s to copy internal buffer, retCode=%#x.", ret);
```

### 4. 内存分配失败（EE1013）

**内存分配失败**（new/malloc等）：
```cpp
REPORT_INPUT_ERROR("EE1013", 
    "Failed to allocate %s bytes host memory for Runtime.",
    std::to_string(size).c_str());
```

**说明**：资源不足属于用户错误（用户可调整资源使用），因此使用 `REPORT_INPUT_ERROR` 上报。

### 5. 系统/设备不支持（EE1005）

```cpp
REPORT_INPUT_ERROR("EE1005", 
    "The current system or device does not support %s.",
    __func__);
```

### 6. API调用序列错误（EE1018）

```cpp
REPORT_INPUT_ERROR("EE1018", 
    "%s failed. Reason: %s.",
    __func__, "context not initialized");
```

### 7. 内部错误（EE9000系列）

**上报内部错误**：
```cpp
// 内部逻辑错误，需要上报结构化错误
REPORT_INNER_ERROR("EE9001", 
    "Internal error in %s. Reason: %s failed unexpectedly.",
    __func__, "device connection");
```

**仅日志不上报**：
```cpp
// 防御性编程场景，理论上不应出现，仅打印日志
RT_LOG_ERROR("Unexpected state in %s: internal flag is invalid.", __func__);
```

## Common Mistakes

| 问题 | 正确做法 |
|------|---------|
| 使用 EH错误码 | 改用 EE系列 |
| 用户错误用仅日志 | 使用 REPORT_INPUT_ERROR + EE错误码 |
| 内部错误用用户错误码 | 使用 REPORT_INNER_ERROR（或仅日志不上报） |
| 用户错误用 REPORT_INNER_ERROR | 使用 REPORT_INPUT_ERROR 上报用户错误 |
| 内部错误用 REPORT_INPUT_ERROR | 使用 REPORT_INNER_ERROR 上报内部错误 |
| **修改返回值** | **保持原有返回值**（如 RT_ERROR_INVALID_PARAM） |
| **修改日志级别** | **保持原有级别**（RT_LOG_ERROR不改成WARN） |
| 打印枚举数值 | 使用描述转换函数 |
| 不以 Failed to 开头 | 内部日志使用 `"Failed to..."` |
| 使用不完整动词 | 使用完整动词（allocate/configure） |
| 使用感叹号 | 使用句号 `.` |
| memcpy_s 用户参数用内部错误 | 使用 EE1020 错误码（标准函数失败） |
| new/malloc 失败用内部错误 | 使用 EE1013 错误码 |
| 重复上报结构化错误 | 分析调用链，避免重复上报 |

## Review Checklist

### 错误码与上报
1. [ ] 用户错误使用 EE1001-EE1020
2. [ ] 内部错误使用 EE9000-EE9999（或仅日志不上报）
3. [ ] 用户错误使用 `REPORT_INPUT_ERROR` 上报
4. [ ] 内部错误使用 `REPORT_INNER_ERROR` 上报（或仅日志）
5. [ ] 用户错误指导自闭环
6. [ ] 错误码选择正确（参考优先级）
7. [ ] Arglist参数匹配（参考 error_code.json）
8. [ ] 不重复上报

### 业务逻辑
9. [ ] **不整改 RT_LOG_ERROR 等普通日志**
10. [ ] **不修改返回值**（保持原有 RTError）
11. [ ] **不修改日志级别**（ERROR保持ERROR，不改WARN/DEBUG）

### 特殊场景
12. [ ] memcpy_s 安全函数：用户参数用EE1020（标准函数失败），内部参数用内部错误
13. [ ] new/malloc 失败：使用 EE1013/
14. [ ] 防御性编程：仅打印日志，不上报结构化错误
15. [ ] 第一现场打印错误日志

### 代码质量
16. [ ] 枚举参数打印描述
17. [ ] 内部日志使用 "Failed to" 句式
18. [ ] 使用完整动词+句号
19. [ ] 日志描述合理，无语法错误

## Related Files

- `src/dfx/error_manager/error_code.json` — Runtime错误码定义（EE1001-EE1020）
- `src/dfx/error_manager/error_manager.h` — Runtime错误上报宏定义
- `src/runtime/core/inc/spec/base_info.hpp` — Runtime错误码宏定义
- `src/runtime/core/src/device/device_error_core_proc.cc` — 设备错误处理实现