# Runtime错误处理宏分析文档

## 概述

本文档分析runtime代码库中所有用于**记录日志**或**上报ErrMsg**的宏，梳理其封装层级、用途和使用场景。

### 错误码体系说明

Runtime中存在两种错误记录方式和三类错误码：

| 错误码类型 | 范围 | 说明 | 上报方式 |
|-----------|------|------|---------|
| **内部错误码** | EE9999、EE8888、EK9999、EL9999 | Runtime内部错误，不可被用户直接处理 | `REPORT_INNER_ERROR` / `RT_LOG_INNER_MSG` |
| **外部错误码** | EE0000~EE8999（不含EE8888） | 用户可见错误，有对应的错误描述模板（error_code.json） | `RT_LOG_OUTER_MSG` / `ATCReportErrMessage` |
| **模块调用错误码** | RT_AICPU_INNER_ERROR、RT_DRV_INNER_ERROR等 | 其他模块（如DRV、HCCL）调用失败 | `RT_LOG_CALL_MSG` |

### 宏行为标识

文档中使用以下标识快速识别宏行为：

| 标识 | 含义 |
|------|------|
| `[LOG]` | 仅打印日志 |
| `[ERR_INNER]` | 上报内部ErrMsg(EE9999/EE8888) |
| `[ERR_OUTER]` | 上报外部ErrMsg(EE0000-EE8999) |
| `[ERR_CALL]` | 上报模块调用ErrMsg |
| `[COND]` | 条件判断 |
| `[RETURN]` | 返回错误码 |
| `[GOTO]` | 跳转到标签 |
| `[PROC]` | 执行PROC操作 |
| `[NOLOG]` | 不打印日志 |

---

## 一、底层函数/宏（第0层）

### 1.1 日志底层函数

| 函数 | 文件位置 | 说明 |
|------|---------|------|
| `dlog_info()` | dlog_pub.h | 打印INFO级别日志 |
| `dlog_warn()` | dlog_pub.h | 打印WARNING级别日志 |
| `DlogRecord()` | log_inner.h | 底层日志记录函数 |
| `DlogFlush()` | base.hpp:158 | 刷新日志缓冲区 |
| `RecordErrorLog()` | rt_log.h:19 | 记录ERROR日志 |
| `RecordLog()` | rt_log.h:20 | 记录指定级别日志 |
| `CheckLogLevel()` | base.hpp:92 | 检查日志级别 |

### 1.2 ErrorManager底层函数

| 函数 | 文件位置 | 说明 |
|------|---------|------|
| `ErrorManager::GetInstance().ATCReportErrMessage()` | error_manager.h:180 | 上报外部ErrMsg（带模板） |
| `ErrorManager::GetInstance().ReportInterErrMessage()` | error_manager.h:142 | 上报内部ErrMsg |
| `ErrorManager::GetInstance().ReportErrMessage()` | error_manager.h:148 | 上报ErrMsg（带参数map） |
| `ErrorManager::GetInstance().ReportErrMsgWithoutTpl()` | error_manager.h:154 | 上报无模板ErrMsg |
| `error_message::ReportInnerError()` | error_manager.h:33 | C接口上报内部错误 |
| `ReportErrMsg()` | rt_log.h:21 | 上报ErrMsg到ErrorManager |
| `ErrorCodeProcess()` | base.hpp:235 | 处理外部错误码并上报 |
| `ProcessErrorCodeImpl()` | rt_log.h:44 | 错误码处理底层实现 |
| `FormatErrorMessage()` | error_manager.h:30 | 格式化错误消息 |

### 1.3 基础REPORT宏

#### REPORT_INPUT_ERROR `[ERR_OUTER]`

**定义位置：** error_manager.h:49-50

```cpp
#define REPORT_INPUT_ERROR(error_code, key, value)                                          \
  ErrorManager::GetInstance().ATCReportErrMessage(error_code, key, value)
```

**用途：** 上报外部输入错误，需要传入key-value参数列表
**参数：**
- `error_code`: 错误码字符串（如"EE1001"）
- `key`: 参数名vector
- `value`: 参数值vector

---

#### REPORT_ENV_ERROR `[ERR_OUTER]`

**定义位置：** error_manager.h:57-58

```cpp
#define REPORT_ENV_ERROR(error_code, key, value)                                            \
  ErrorManager::GetInstance().ATCReportErrMessage(error_code, key, value)
```

**用途：** 上报环境相关错误，与REPORT_INPUT_ERROR相同实现
**参数：** 同REPORT_INPUT_ERROR

---

#### REPORT_INNER_ERROR `[ERR_INNER]`

**定义位置：** error_manager.h:60-61

```cpp
#define REPORT_INNER_ERROR(error_code, fmt, ...) \
  error_message::ReportInnerError(__FILE__, &__FUNCTION__[0], __LINE__, (error_code), (fmt), ##__VA_ARGS__)
```

**用途：** 上报内部错误码（EE9999/EE8888等）
**参数：**
- `error_code`: 内部错误码字符串
- `fmt`: 格式化字符串
- `...`: 可变参数

---

#### REPORT_CALL_ERROR `[ERR_INNER]`

**定义位置：** error_manager.h:63

```cpp
#define REPORT_CALL_ERROR REPORT_INNER_ERROR
```

**用途：** 上报模块调用错误，实际调用REPORT_INNER_ERROR
**说明：** 与REPORT_INNER_ERROR等价

---

## 二、纯日志宏（第1层）

### 2.1 RT_LOG系列

#### RT_LOG `[LOG]`

**定义位置：** base.hpp:63, 123

```cpp
#define RT_LOG(level, format, ...) RT_LOG_##level(format, ##__VA_ARGS__)
```

**用途：** 组合宏，根据level调用对应的RT_LOG_ERROR/WARNING/INFO/DEBUG
**参数：**
- `level`: 日志级别（RT_LOG_ERROR/WARNING/INFO/DEBUG/EVENT）
- `format`: 格式化字符串
- `...`: 可变参数

---

#### RT_LOG_ERROR `[LOG]`

**定义位置：** base.hpp:75-78, 136-139, log_inner.h:43-46, 69-73

```cpp
#define RT_LOG_RT_LOG_ERROR(format, ...)                                                            \
    do {                                                                                            \
        cce::runtime::RecordErrorLog(__FILE__, __LINE__, &__func__[0], format "\n", ##__VA_ARGS__); \
    } while (false)
```

**用途：** 打印ERROR级别日志
**参数：**
- `format`: 格式化字符串
- `...`: 可变参数

---

#### RT_LOG_WARNING `[LOG]`

**定义位置：** base.hpp:80-83, 141-144, log_inner.h:48-51, 75-79

**用途：** 打印WARNING级别日志
**实现：** 调用`dlog_warn()`或`DlogRecord(DLOG_WARN)`

---

#### RT_LOG_INFO `[LOG]`

**定义位置：** base.hpp:85-88, 146-149, log_inner.h:53-56, 81-85

**用途：** 打印INFO级别日志
**实现：** 调用`dlog_info()`或`DlogRecord(DLOG_INFO)`

---

#### RT_LOG_DEBUG `[LOG]`

**定义位置：** base.hpp:90-95, 151-156, log_inner.h:58-61, 87-91

```cpp
#define RT_LOG_RT_LOG_DEBUG(format, ...)                                                                       \
    do {                                                                                                       \
        if (CheckLogLevel(static_cast<int32_t>(RUNTIME), DLOG_DEBUG) == 1) {                                   \
            cce::runtime::RecordLog(DLOG_DEBUG, __FILE__, __LINE__, &__func__[0], format "\n", ##__VA_ARGS__); \
        }                                                                                                      \
    } while (false)
```

**用途：** 打印DEBUG级别日志（需先检查日志级别）

---

#### RT_LOG_EVENT `[LOG]`

**定义位置：** base.hpp:65-68, 126-129, log_inner.h:38-41, 63-67

**用途：** 打印EVENT级别日志（用于事件跟踪）
**实现：** 使用`RT_EVENT_LOG_MASK`组合掩码

---

#### RT_LOG_RT_LOG_WARNING_EVENT `[LOG]`

**定义位置：** base.hpp:70-73, 131-134

**用途：** 打印带EVENT标记的WARNING日志

---

### 2.2 条件日志宏

#### COND_LOG `[LOG] [COND]`

**定义位置：** base.hpp:350-353

```cpp
#define COND_LOG(COND, format, ...)                    \
    if (unlikely(COND)) {                      \
        RT_LOG(RT_LOG_WARNING, format, ##__VA_ARGS__); \
    }
```

**用途：** 条件成立时打印WARNING日志（无返回）
**参数：**
- `COND`: 条件表达式
- `format`: 格式化字符串
- `...`: 可变参数

---

#### COND_LOG_DEBUG `[LOG] [COND]`

**定义位置：** base.hpp:355-358

**用途：** 条件成立时打印DEBUG日志

---

#### COND_LOG_ERROR `[LOG] [COND]`

**定义位置：** base.hpp:360-363

**用途：** 条件成立时打印ERROR日志

---

### 2.3 其他日志宏

#### RT_LOG_FLUSH `[LOG]`

**定义位置：** base.hpp:109, 158

```cpp
#define RT_LOG_FLUSH() DlogFlush()
```

**用途：** 刷新日志缓冲区

---

#### RT_LOG_STDOUT `[LOG]`

**定义位置：** base.hpp:114

**用途：** 打印到标准输出（仅在特定平台定义）

---

## 三、日志+ErrMsg组合宏（第1层）

### 3.1 内部ErrMsg上报

#### RT_LOG_INNER_MSG `[LOG] [ERR_INNER]`

**定义位置：** base.hpp:177-181

```cpp
#define RT_LOG_INNER_MSG(level, format, ...) \
    do { \
        RT_LOG(level, format, ##__VA_ARGS__);                           \
        REPORT_INNER_ERROR(RT_LOG_LEVEL_TO_ERR_MSG[(level)], format, ##__VA_ARGS__);                 \
    } while (false)
```

**用途：** 同时打印日志和上报内部ErrMsg
**展开逻辑：**
1. 调用`RT_LOG`打印日志
2. 调用`REPORT_INNER_ERROR`上报ErrMsg，错误码通过`RT_LOG_LEVEL_TO_ERR_MSG[level]`映射

**错误码映射表（base.hpp:161-163）：**
| level | 错误码 |
|-------|--------|
| RT_LOG_ERROR | RT_INNER_ERROR ("EE9999") |
| RT_LOG_WARNING | RT_INNER_WARNING |

---

#### RT_LOG_INNER_DETAIL_MSG `[ERR_INNER]`

**定义位置：** error_message_manage.hpp:249

```cpp
#define RT_LOG_INNER_DETAIL_MSG   (ErrorMessageUtils::RuntimeErrorMessage)
```

**用途：** 获取详细错误消息上报函数指针

---

### 3.2 模块调用ErrMsg上报

#### RT_LOG_CALL_MSG `[LOG] [ERR_CALL]`

**定义位置：** base.hpp:184-188

```cpp
#define RT_LOG_CALL_MSG(module_type, format, ...) \
    do { \
        RT_LOG(RT_LOG_ERROR, format, ##__VA_ARGS__);               \
        REPORT_CALL_ERROR(RT_MODULE_TYPE_TO_ERR_MSG[(module_type)], format, ##__VA_ARGS__);      \
    } while (false)
```

**用途：** 上报模块调用错误（DRV、HCCL、AICPU等）
**参数：**
- `module_type`: 模块类型（ERR_MODULE_DRV、ERR_MODULE_HCCL等）
- `format`: 格式化字符串
- `...`: 可变参数

**模块类型映射表（base.hpp:165-169）：**
| module_type | 错误码 |
|-------------|--------|
| ERR_MODULE_AICPU | RT_AICPU_INNER_ERROR |
| ERR_MODULE_DRV | RT_DRV_INNER_ERROR ("EL9999") |
| ERR_MODULE_HCCL | RT_HCCL_INNER_ERROR |
| ERR_MODULE_PROFILE | RT_PROFILE_INNER_ERROR ("EK9999") |
| ERR_MODULE_TBE | RT_TBE_INNER_ERROR |
| ERR_MODULE_SYSTEM | RT_SYSTEM_INNER_ERROR |
| ERR_MODULE_FE | RT_FE_INNER_ERROR |
| ERR_MODULE_AICPU_TIMEOUT | RT_AICPU_TIMEOUT_ERROR |

---

### 3.3 外部ErrMsg上报

#### RT_LOG_OUTER_MSG `[LOG] [ERR_OUTER]`

**定义位置：** base.hpp:191-198

```cpp
#define RT_LOG_OUTER_MSG(error_code, format, ...)                                                                    \
    do { \
        RT_LOG(RT_LOG_ERROR, format, ##__VA_ARGS__);                                                                 \
        std::vector<char> value_string(LIMIT_PER_MESSAGE, '\0');                                                     \
        if (error_message::FormatErrorMessage(value_string.data(), value_string.size(), format, ##__VA_ARGS__) > 0) {\
            ReportErrMsg((error_code), value_string);                                                                  \
        }                                                                                                            \
    } while (false)
```

**用途：** 上报外部错误码（用于EE1001等）
**展开逻辑：**
1. 打印ERROR日志
2. 格式化错误消息
3. 调用`ReportErrMsg()`上报

**参数：**
- `error_code`: 外部错误码字符串
- `format`: 格式化字符串
- `...`: 可变参数

---

#### RT_LOG_OUTER_MSG_IMPL `[LOG] [ERR_OUTER]`

**定义位置：** base.hpp:281-284

```cpp
#define RT_LOG_OUTER_MSG_IMPL(error_code, ...)                                                               \
    do {                                                                                                     \
        ErrorCodeProcess((error_code), __FILE__, __LINE__, &__func__[0], ##__VA_ARGS__);                     \
    } while (false)
```

**用途：** 外部ErrMsg上报底层实现，调用`ErrorCodeProcess()`
**说明：** `ErrorCodeProcess()`会调用`ATCReportErrMessage()`上报错误

---

#### RT_LOG_OUTER_MSG_WITH_FUNC `[LOG] [ERR_OUTER]`

**定义位置：** base.hpp:277-278

```cpp
#define RT_LOG_OUTER_MSG_WITH_FUNC(error_code, ...) \
    RT_LOG_OUTER_MSG_IMPL((error_code), __func__, ##__VA_ARGS__)
```

**用途：** 带函数名的外部ErrMsg上报
**参数：** 自动传入当前函数名`__func__`

---

#### RT_LOG_OUTER_MSG_INVALID_PARAM `[LOG] [ERR_OUTER]`

**定义位置：** base.hpp:274-275

```cpp
#define RT_LOG_OUTER_MSG_INVALID_PARAM(parm, ...) \
    RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1003, (parm), #parm, ##__VA_ARGS__)
```

**用途：** EE1003错误码专用，上报参数校验失败
**参数：**
- `parm`: 校验失败的参数值
- `...`: 参数期望值

---

## 四、条件返回宏（第2层）

### 4.1 底层实现宏（不直接使用）

#### COND_RETURN_ `[LOG] [COND] [RETURN]`

**定义位置：** base.hpp:374-378

```cpp
#define COND_RETURN_(COND, ERRCODE, LOGTYPE, format, ...) \
    if (unlikely(COND)) {                         \
        RT_LOG(LOGTYPE, format, ##__VA_ARGS__);           \
        return ERRCODE;                           \
    }
```

**用途：** 条件返回的底层实现，先打印日志再返回
**说明：** 被其他宏调用，不应直接使用

---

#### COND_RETURN_WITH_NOLOG_ `[NOLOG] [COND] [RETURN]`

**定义位置：** base.hpp:369-372

```cpp
#define COND_RETURN_WITH_NOLOG_(COND, ERRCODE) \
    if ((COND)) {                              \
        return ERRCODE;                        \
    }
```

**用途：** 条件返回无日志版本底层实现

---

### 4.2 纯日志版条件返回宏

#### COND_RETURN_ERROR `[LOG] [COND] [RETURN]`

**定义位置：** base.hpp:326-327

```cpp
#define COND_RETURN_ERROR(COND, ERRCODE, format, ...) \
    COND_RETURN_((COND), ERRCODE, RT_LOG_ERROR, format, ##__VA_ARGS__)
```

**用途：** 条件成立时打印ERROR日志并返回错误码
**参数：**
- `COND`: 条件表达式
- `ERRCODE`: 返回的错误码
- `format`: 格式化字符串
- `...`: 可变参数

---

#### COND_RETURN_WARN `[LOG] [COND] [RETURN]`

**定义位置：** base.hpp:332-333

**用途：** 条件成立时打印WARNING日志并返回错误码

---

#### COND_RETURN_DEBUG `[LOG] [COND] [RETURN]`

**定义位置：** base.hpp:329-330

**用途：** 条件成立时打印DEBUG日志并返回错误码

---

#### COND_RETURN_INFO `[LOG] [COND] [RETURN]`

**定义位置：** base.hpp:344-345

**用途：** 条件成立时打印INFO日志并返回错误码

---

#### COND_RETURN_EVENT `[LOG] [COND] [RETURN]`

**定义位置：** base.hpp:341-342

**用途：** 条件成立时打印EVENT日志并返回错误码

---

#### COND_RETURN_NORMAL `[LOG] [COND] [RETURN]`

**定义位置：** base.hpp:320-321

**用途：** 条件成立时打印INFO日志并返回（无错误码）

---

#### COND_RETURN_VOID `[LOG] [COND] [RETURN]`

**定义位置：** base.hpp:314-315

**用途：** 条件成立时打印ERROR日志并返回void

---

#### COND_RETURN_VOID_WARN `[LOG] [COND] [RETURN]`

**定义位置：** base.hpp:317-318

**用途：** 条件成立时打印WARNING日志并返回void

---

#### COND_RETURN_WITH_NOLOG `[NOLOG] [COND] [RETURN]`

**定义位置：** base.hpp:323-324

```cpp
#define COND_RETURN_WITH_NOLOG(COND, ERRCODE) \
    COND_RETURN_WITH_NOLOG_((COND), ERRCODE)
```

**用途：** 条件成立时直接返回错误码，不打印日志

---

#### COND_RETURN_WARN_WITH_NOLOG_SWITCH `[LOG] [COND] [RETURN]`

**定义位置：** base.hpp:397-404

```cpp
#define COND_RETURN_WARN_WITH_NOLOG_SWITCH(COND, NO_LOG, ERRCODE, format, ...) \
    do {                                                                       \
        if (NO_LOG) {                                                          \
            COND_RETURN_WITH_NOLOG(COND, ERRCODE);                             \
        } else {                                                               \
            COND_RETURN_WARN(COND, ERRCODE, format, ##__VA_ARGS__);            \
        }                                                                      \
    } while (false)
```

**用途：** 根据开关决定是否打印日志的条件返回

---

### 4.3 无条件错误返回宏

#### ERROR_RETURN `[LOG] [COND] [RETURN]`

**定义位置：** base.hpp:308-309

```cpp
#define ERROR_RETURN(ERRCODE, format, ...) \
    COND_RETURN_ERROR((ERRCODE) != RT_ERROR_NONE, ERRCODE, format, ##__VA_ARGS__)
```

**用途：** 错误码非零时打印日志并返回该错误码
**参数：**
- `ERRCODE`: 错误码变量
- `format`: 格式化字符串
- `...`: 可变参数

---

### 4.4 空指针检查返回宏

#### NULL_PTR_RETURN `[LOG] [COND] [RETURN]`

**定义位置：** base.hpp:305-306

```cpp
#define NULL_PTR_RETURN(PTR, ERRCODE) \
    COND_RETURN_ERROR(((PTR) == nullptr), ERRCODE, #PTR " is NULL!")
```

**用途：** 空指针检查，打印日志并返回错误码
**参数：**
- `PTR`: 指针变量
- `ERRCODE`: 返回的错误码

---

#### NULL_PTR_RETURN_NOLOG `[NOLOG] [COND] [RETURN]`

**定义位置：** base.hpp:296-298

**用途：** 空指针检查，直接返回错误码（不打印日志）

---

#### NULL_PTR_RETURN_DIRECTLY `[LOG] [COND] [RETURN]`

**定义位置：** base.hpp:300-303

**用途：** 空指针检查，打印日志并返回void

---

### 4.5 ErrMsg版条件返回宏

#### COND_RETURN_ERROR_MSG_INNER `[LOG] [ERR_INNER] [COND] [RETURN]`

**定义位置：** error_message_manage.hpp:101-102

```cpp
#define COND_RETURN_ERROR_MSG_INNER(COND, ERRCODE, format, ...) \
    COND_RETURN_ERROR_MSG_(INNER, COND, ERRCODE, format, ##__VA_ARGS__)
```

**用途：** 条件成立时打印日志、上报内部ErrMsg并返回
**展开逻辑：**
1. 条件判断
2. 调用`RT_LOG_INNER_MSG`打印日志并上报ErrMsg
3. 返回错误码

---

#### ERROR_RETURN_MSG_INNER `[LOG] [ERR_INNER] [COND] [RETURN]`

**定义位置：** error_message_manage.hpp:117-118

```cpp
#define ERROR_RETURN_MSG_INNER(ERRCODE, format, ...) \
    ERROR_RETURN_MSG_(INNER, ERRCODE, format, ##__VA_ARGS__)
```

**用途：** 错误码非零时打印日志、上报内部ErrMsg并返回

---

#### COND_RETURN_AND_MSG_INNER `[LOG] [ERR_INNER] [COND] [RETURN]`

**定义位置：** error_message_manage.hpp:165-169

```cpp
#define COND_RETURN_AND_MSG_INNER(COND, RTERRCODE, format, ...) \
    if (unlikely(COND)) { \
        RT_LOG_INNER_MSG(RT_LOG_ERROR, format, ##__VA_ARGS__); \
        return RTERRCODE; \
    }
```

**用途：** EE9999专用，条件成立时上报内部ErrMsg并返回

---

#### NULL_PTR_RETURN_MSG `[LOG] [ERR_INNER] [COND] [RETURN]`

**定义位置：** error_message_manage.hpp:120-121

```cpp
#define NULL_PTR_RETURN_MSG(PARAM, ERROR_CODE)                        \
    NULL_PTR_PROC_RETURN_ERROR_MSG_(INNER, PARAM, ERROR_CODE, RT_LOG_ERROR,)
```

**用途：** 空指针检查，打印日志、上报内部ErrMsg并返回

---

#### ZERO_RETURN_MSG `[LOG] [ERR_CALL] [COND] [RETURN]`

**定义位置：** error_message_manage.hpp:129-131

```cpp
#define ZERO_RETURN_MSG(PARAM)            \
    COND_RETURN_CALL_MSG_(CALL, (PARAM) == 0U, \
        RT_ERROR_INVALID_VALUE, "Check param failed, " #PARAM " can not be 0.");
```

**用途：** 零值检查，上报模块调用ErrMsg并返回

---

## 五、带PROC的条件返回宏（第2层）

### 5.1 底层实现宏

#### COND_PROC_RETURN_ `[LOG] [COND] [PROC] [RETURN]`

**定义位置：** base.hpp:381-386

```cpp
#define COND_PROC_RETURN_(COND, ERRCODE, PROC, LOGTYPE, format, ...) \
    if (unlikely(COND)) {                                    \
        RT_LOG(LOGTYPE, format, ##__VA_ARGS__);                      \
        PROC;                                                \
        return ERRCODE;                                      \
    }
```

**用途：** 带PROC的条件返回底层实现
**执行顺序：** Log → PROC → Return

---

#### COND_PROC_RETURN_MSG_ `[LOG] [ERR_*] [COND] [PROC] [RETURN]`

**定义位置：** error_message_manage.hpp:26-31

```cpp
#define COND_PROC_RETURN_MSG_(TYPE, COND, ERRCODE, PROC, LOGTYPE, format, ...) \
    if (unlikely(COND)) {                                    \
        PROC;                                                \
        RT_LOG_##TYPE##_MSG(LOGTYPE, format, ##__VA_ARGS__);         \
        return ERRCODE;                                      \
    }
```

**用途：** 带PROC和ErrMsg的条件返回底层实现
**执行顺序：** PROC → ErrMsg → Return

---

### 5.2 纯日志版

#### COND_PROC_RETURN_ERROR `[LOG] [COND] [PROC] [RETURN]`

**定义位置：** base.hpp:335-336

```cpp
#define COND_PROC_RETURN_ERROR(COND, ERRCODE, PROC, format, ...) \
    COND_PROC_RETURN_((COND), ERRCODE, PROC, RT_LOG_ERROR, format, ##__VA_ARGS__)
```

**用途：** 条件成立时：打印日志 → 执行PROC → 返回
**参数：**
- `COND`: 条件表达式
- `ERRCODE`: 返回的错误码
- `PROC`: 要执行的操作（如`(void)free(ptr);`）
- `format`: 格式化字符串
- `...`: 可变参数

---

#### COND_PROC_RETURN_WARN `[LOG] [COND] [PROC] [RETURN]`

**定义位置：** base.hpp:338-339

**用途：** 条件成立时打印WARNING日志 → 执行PROC → 返回

---

#### NULL_PTR_PROC_RETURN_ERROR `[LOG] [COND] [PROC] [RETURN]`

**定义位置：** base.hpp:291-295

```cpp
#define NULL_PTR_PROC_RETURN_ERROR(PTR, ERR, PROC) \
    if (unlikely((PTR) == nullptr)) { \
        PROC; \
        RT_LOG(RT_LOG_ERROR, #PTR " is NULL!");     \
        return (ERR); }
```

**用途：** 空指针检查：执行PROC → 打印日志 → 返回
**执行顺序：** PROC → Log → Return

---

#### COND_PROC `[LOG] [COND] [PROC]`

**定义位置：** base.hpp:364-367

```cpp
#define COND_PROC(COND, PROC) \
    if (unlikely(COND)) { \
        PROC; \
    }
```

**用途：** 条件成立时执行PROC（不返回）

---

### 5.3 ErrMsg版

#### COND_PROC_RETURN_ERROR_MSG_INNER `[LOG] [ERR_INNER] [COND] [PROC] [RETURN]`

**定义位置：** error_message_manage.hpp:86-87

```cpp
#define COND_PROC_RETURN_ERROR_MSG_INNER(COND, ERRCODE, PROC, format, ...) \
    COND_PROC_RETURN_ERROR_MSG_(INNER, COND, ERRCODE, PROC, format, ##__VA_ARGS__)
```

**用途：** 条件成立时：执行PROC → 上报内部ErrMsg → 返回
**执行顺序：** PROC → ErrMsg → Return（与纯日志版顺序相反）

---

#### ERROR_PROC_RETURN_MSG_INNER `[LOG] [ERR_INNER] [COND] [PROC] [RETURN]`

**定义位置：** error_message_manage.hpp:89-90

**用途：** 错误码非零时：执行PROC → 上报内部ErrMsg → 返回

---

#### NULL_PTR_PROC_RETURN_ERROR_MSG_INNER `[LOG] [ERR_INNER] [COND] [PROC] [RETURN]`

**定义位置：** error_message_manage.hpp:83-84

**用途：** 空指针检查：执行PROC → 上报内部ErrMsg → 返回

---

#### COND_PROC_RETURN_ERROR_MSG_CALL `[LOG] [ERR_CALL] [COND] [PROC] [RETURN]`

**定义位置：** error_message_manage.hpp:177-182

```cpp
#define COND_PROC_RETURN_ERROR_MSG_CALL(MODULE_TYPE, COND, ERRCODE, PROC, format, ...) \
    if (unlikely(COND)) {                                    \
        PROC;                                                \
        RT_LOG_CALL_MSG(MODULE_TYPE, format, ##__VA_ARGS__);         \
        return ERRCODE;                                      \
    }
```

**用途：** 条件成立时：执行PROC → 上报模块调用ErrMsg → 返回

---

#### NULL_PTR_PROC_RETURN_ERROR_MSG_CALL `[LOG] [ERR_CALL] [COND] [PROC] [RETURN]`

**定义位置：** error_message_manage.hpp:171-175

**用途：** 空指针检查：执行PROC → 上报模块调用ErrMsg → 返回

---

## 六、GOTO宏（第2层）

### 6.1 底层实现宏

#### COND_GOTO_WITH_ERRCODE_ `[LOG] [COND] [GOTO]`

**定义位置：** base.hpp:389-394

```cpp
#define COND_GOTO_WITH_ERRCODE_(COND, LABEL, ERROR, ERRCODE, LOGTYPE, format, ...) \
    if (unlikely(COND)) {                                                  \
        RT_LOG(LOGTYPE, format, ##__VA_ARGS__);                                    \
        ERROR = (ERRCODE);                                                 \
        goto LABEL;                                                        \
    }
```

**用途：** 条件GOTO底层实现，带ERROR变量赋值
**执行顺序：** Log → ERROR赋值 → goto

---

#### COND_GOTO_ERROR_MSG_AND_ASSIGN_ `[LOG] [ERR_*] [COND] [GOTO]`

**定义位置：** error_message_manage.hpp:34-39

```cpp
#define COND_GOTO_ERROR_MSG_AND_ASSIGN_(TYPE, COND, LABEL, ERROR, ERRCODE, format, ...) \
    if (unlikely(COND)) {                                                   \
        RT_LOG_##TYPE##_MSG(RT_LOG_ERROR, format, ##__VA_ARGS__);                       \
        (ERROR) = static_cast<rtError_t>(ERRCODE);                                      \
        goto LABEL;                                                        \
    }
```

**用途：** 条件GOTO底层实现，带ErrMsg上报和ERROR赋值

---

#### COND_PROC_GOTO_MSG_ `[LOG] [ERR_*] [COND] [PROC] [GOTO]`

**定义位置：** error_message_manage.hpp:59-64

```cpp
#define COND_PROC_GOTO_MSG_(TYPE, COND, LABEL, PROC, format, ...) \
    if (unlikely(COND)) {                                                  \
        PROC; \
        RT_LOG_##TYPE##_MSG(RT_LOG_ERROR, format, ##__VA_ARGS__);                  \
        goto LABEL;                                                        \
    }
```

**用途：** 带PROC的GOTO底层实现
**执行顺序：** PROC → ErrMsg → goto

---

### 6.2 纯日志版

#### ERROR_GOTO `[LOG] [COND] [GOTO]`

**定义位置：** base.hpp:311-312

```cpp
#define ERROR_GOTO(ERRCODE, LABEL, format, ...) \
    COND_GOTO_ERROR((ERRCODE) != RT_ERROR_NONE, LABEL, ERRCODE, ERRCODE, format, ##__VA_ARGS__)
```

**用途：** 错误码非零时：打印日志 → ERROR赋值 → goto

---

#### COND_GOTO_ERROR `[LOG] [COND] [GOTO]`

**定义位置：** base.hpp:347-348

```cpp
#define COND_GOTO_ERROR(COND, LABEL, ERROR, ERRCODE, format, ...) \
    COND_GOTO_WITH_ERRCODE_((COND), LABEL, ERROR, ERRCODE, RT_LOG_ERROR, format, ##__VA_ARGS__)
```

**用途：** 条件成立时：打印日志 → ERROR赋值 → goto
**参数：**
- `COND`: 条件表达式
- `LABEL`: goto目标标签
- `ERROR`: 要赋值的错误变量
- `ERRCODE`: 赋值的错误码值
- `format`: 格式化字符串
- `...`: 可变参数

---

### 6.3 ErrMsg版

#### ERROR_GOTO_MSG_INNER `[LOG] [ERR_INNER] [COND] [GOTO]`

**定义位置：** error_message_manage.hpp:92-93

```cpp
#define ERROR_GOTO_MSG_INNER(ERRCODE, LABEL, format, ...)     \
    ERROR_GOTO_MSG_(INNER, ERRCODE, LABEL, format, ##__VA_ARGS__)
```

**用途：** 错误码非零时：上报内部ErrMsg → goto（无ERROR赋值）

---

#### COND_GOTO_ERROR_MSG_AND_ASSIGN_INNER `[LOG] [ERR_INNER] [COND] [GOTO]`

**定义位置：** error_message_manage.hpp:104-105

**用途：** 条件成立时：上报内部ErrMsg → ERROR赋值 → goto

---

#### NULL_PTR_GOTO_MSG_INNER `[LOG] [ERR_INNER] [COND] [GOTO]`

**定义位置：** error_message_manage.hpp:107-108

**用途：** 空指针检查：上报内部ErrMsg → ERROR赋值 → goto

---

#### COND_GOTO_MSG_OUTER `[LOG] [ERR_OUTER] [COND] [GOTO]`

**定义位置：** error_message_manage.hpp:110-115

```cpp
#define COND_GOTO_MSG_OUTER(COND, LABEL, ERROR, RTERRCODE, ERRCODE, ...) \
    if (unlikely(COND)) { \
        RT_LOG_OUTER_MSG_IMPL(ERRCODE, ##__VA_ARGS__); \
        (ERROR) = static_cast<rtError_t>(RTERRCODE); \
        goto LABEL; \
    }
```

**用途：** 条件成立时：上报外部ErrMsg → ERROR赋值 → goto

---

### 6.4 带PROC版

#### ERROR_PROC_GOTO_MSG_INNER `[LOG] [ERR_INNER] [COND] [PROC] [GOTO]`

**定义位置：** error_message_manage.hpp:95-96

```cpp
#define ERROR_PROC_GOTO_MSG_INNER(ERRCODE, LABEL, PROC, format, ...) \
    ERROR_PROC_GOTO_MSG_(INNER, ERRCODE, LABEL, PROC, format, ##__VA_ARGS__)
```

**用途：** 错误码非零时：执行PROC → 上报内部ErrMsg → goto

---

#### COND_PROC_GOTO_MSG_INNER `[LOG] [ERR_INNER] [COND] [PROC] [GOTO]`

**定义位置：** error_message_manage.hpp:98-99

**用途：** 条件成立时：执行PROC → 上报内部ErrMsg → goto

---

## 七、外部错误码专用宏（第3层）

### 7.1 条件返回类

#### COND_RETURN_AND_MSG_OUTER `[LOG] [ERR_OUTER] [COND] [RETURN]`

**定义位置：** error_message_manage.hpp:151-155

```cpp
#define COND_RETURN_AND_MSG_OUTER(COND, RTERRCODE, ERRCODE, ...) \
    if (unlikely(COND)) { \
        RT_LOG_OUTER_MSG_IMPL(ERRCODE, ##__VA_ARGS__); \
        return RTERRCODE; \
    }
```

**用途：** 上报外部ErrMsg并返回（除EE1003、EE1001外的错误码）
**参数：**
- `COND`: 条件表达式
- `RTERRCODE`: 返回的rtError_t错误码
- `ERRCODE`: ErrorCode枚举值
- `...`: ErrMsg参数

---

#### COND_RETURN_AND_MSG_OUTER_WITH_PARAM `[LOG] [ERR_OUTER] [COND] [RETURN]`

**定义位置：** error_message_manage.hpp:144-148

```cpp
#define COND_RETURN_AND_MSG_OUTER_WITH_PARAM(COND, RTERRCODE, param, ...) \
    if (unlikely(COND)) { \
        RT_LOG_OUTER_MSG_INVALID_PARAM(param, ##__VA_ARGS__); \
        return RTERRCODE; \
    }
```

**用途：** EE1003专用，上报参数校验失败ErrMsg并返回
**参数：**
- `param`: 校验失败的参数值
- `...`: 参数期望值

---

### 7.2 带PROC类

#### COND_PROC_RETURN_AND_MSG_OUTER `[LOG] [ERR_OUTER] [COND] [PROC] [RETURN]`

**定义位置：** error_message_manage.hpp:158-163

```cpp
#define COND_PROC_RETURN_AND_MSG_OUTER(COND, RTERRCODE, ERRCODE, PROC, ...) \
    if (unlikely(COND)) { \
        PROC; \
        RT_LOG_OUTER_MSG_IMPL(ERRCODE, ##__VA_ARGS__); \
        return RTERRCODE; \
    }
```

**用途：** 执行PROC → 上报外部ErrMsg → 返回

---

### 7.3 空指针/零值检查类

#### NULL_PTR_RETURN_MSG_OUTER `[LOG] [ERR_OUTER] [COND] [RETURN]`

**定义位置：** error_message_manage.hpp:123-127

```cpp
#define NULL_PTR_RETURN_MSG_OUTER(PTR, RET_CODE)                        \
    if (unlikely((PTR) == nullptr)) { \
        RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1004, #PTR); \
        return RET_CODE; \
    }
```

**用途：** EE1004专用，空指针检查上报外部ErrMsg并返回

---

#### ZERO_RETURN_MSG_OUTER `[LOG] [ERR_OUTER] [COND] [RETURN]`

**定义位置：** error_message_manage.hpp:134-137

**用途：** 零值检查，上报外部ErrMsg并返回（待删除）

---

#### ZERO_RETURN_AND_MSG_OUTER `[LOG] [ERR_OUTER] [COND] [RETURN]`

**定义位置：** error_message_manage.hpp:139-141

**用途：** EE1003专用，零值检查上报外部ErrMsg并返回

---

### 7.4 其他外部ErrMsg宏

#### COND_RETURN_OUT_ERROR_MSG_CALL `[LOG] [ERR_OUTER] [COND] [RETURN]`

**定义位置：** error_message_manage.hpp:211-215

**用途：** EE1001专用，上报外部ErrMsg并返回

---

#### COND_PROC_RETURN_OUT_ERROR_MSG_CALL `[LOG] [ERR_OUTER] [COND] [PROC] [RETURN]`

**定义位置：** error_message_manage.hpp:217-222

**用途：** EE1001专用，执行PROC → 上报外部ErrMsg → 返回

---

## 八、模块调用专用宏（第3层）

### 8.1 条件返回类

#### COND_RETURN_ERROR_MSG_CALL `[LOG] [ERR_CALL] [COND] [RETURN]`

**定义位置：** error_message_manage.hpp:204-208

```cpp
#define COND_RETURN_ERROR_MSG_CALL(MODULE_TYPE, COND, ERRCODE, format, ...) \
    if (unlikely(COND)) {                         \
        RT_LOG_CALL_MSG(MODULE_TYPE, format, ##__VA_ARGS__);           \
        return ERRCODE;                           \
    }
```

**用途：** 条件成立时上报模块调用ErrMsg并返回

---

#### ERROR_RETURN_MSG_CALL `[LOG] [ERR_CALL] [COND] [RETURN]`

**定义位置：** error_message_manage.hpp:235-239

**用途：** 错误码非零时上报模块调用ErrMsg并返回

---

#### ERROR_PROC_RETURN_MSG_CALL `[LOG] [ERR_CALL] [COND] [PROC] [RETURN]`

**定义位置：** error_message_manage.hpp:241-246

**用途：** 错误码非零时：执行PROC → 上报模块调用ErrMsg → 返回

---

### 8.2 GOTO类

#### ERROR_GOTO_MSG_CALL `[LOG] [ERR_CALL] [COND] [GOTO]`

**定义位置：** error_message_manage.hpp:184-188

```cpp
#define ERROR_GOTO_MSG_CALL(MODULE_TYPE, ERRCODE, LABEL, format, ...) \
    if (unlikely((ERRCODE) != RT_ERROR_NONE)) {                                                  \
        RT_LOG_CALL_MSG(MODULE_TYPE, format, ##__VA_ARGS__);                  \
        goto LABEL;                                                        \
    }
```

**用途：** 错误码非零时上报模块调用ErrMsg并goto（无ERROR赋值）

---

#### ERROR_PROC_GOTO_MSG_CALL `[LOG] [ERR_CALL] [COND] [PROC] [GOTO]`

**定义位置：** error_message_manage.hpp:190-195

**用途：** 错误码非零时：执行PROC → 上报模块调用ErrMsg → goto

---

#### COND_PROC_GOTO_MSG_CALL `[LOG] [ERR_CALL] [COND] [PROC] [GOTO]`

**定义位置：** error_message_manage.hpp:197-202

**用途：** 条件成立时：执行PROC → 上报模块调用ErrMsg → goto

---

#### COND_GOTO_ERROR_MSG_AND_ASSIGN_CALL `[LOG] [ERR_CALL] [COND] [GOTO]`

**定义位置：** error_message_manage.hpp:224-229

**用途：** 条件成立时：上报模块调用ErrMsg → ERROR赋值 → goto

---

#### NULL_PTR_GOTO_MSG_CALL `[LOG] [ERR_CALL] [COND] [GOTO]`

**定义位置：** error_message_manage.hpp:231-233

**用途：** 空指针检查：上报模块调用ErrMsg → ERROR赋值 → goto

---

## 九、API层扩展宏（第3层）

### 9.1 外部错误码扩展宏

**定义位置：** api_c.h

#### REPORT_FUNC_ERROR_REASON `[LOG] [ERR_INNER]`

**定义位置：** api_c.h:19-26

```cpp
#define REPORT_FUNC_ERROR_REASON(ERRCODE) \
    do { \
        const std::string errorStr = RT_GET_ERRDESC(ERRCODE); \
        RT_LOG(RT_LOG_ERROR, "%s", errorStr.c_str()); \
        constexpr const char_t * const functionName = __func__; \
        ErrorMessageUtils::FuncErrorReason((ERRCODE), functionName); \
        RT_LOG_FLUSH(); \
    } while (false)
```

**用途：** API层错误原因上报

---

#### ERROR_RETURN_WITH_EXT_ERRCODE `[LOG] [COND] [RETURN]`

**定义位置：** api_c.h:28-34

**用途：** 错误码非零时上报并返回扩展错误码

---

#### COND_RETURN_WITH_EXT_ERRCODE `[LOG] [ERR_*] [COND] [RETURN]`

**定义位置：** api_c.h:36-49

**用途：** 根据错误码类型选择上报内部或外部ErrMsg并返回

---

#### COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER_WITH_PARAM `[LOG] [ERR_OUTER] [COND] [RETURN]`

**定义位置：** api_c.h:56-65

**用途：** EE1003专用，上报外部ErrMsg并返回扩展错误码

---

#### COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER `[LOG] [ERR_OUTER] [COND] [RETURN]`

**定义位置：** api_c.h:68-77

**用途：** 上报外部ErrMsg并返回扩展错误码

---

#### COND_RETURN_EXT_WARNCODE_AND_MSG_OUTER `[LOG] [ERR_OUTER] [COND] [RETURN]`

**定义位置：** api_c.h:80-89

**用途：** WE0001专用，上报警告码并返回扩展错误码

---

#### COND_RETURN_EXT_ERRCODE_AND_MSG_INNER `[LOG] [ERR_INNER] [COND] [RETURN]`

**定义位置：** api_c.h:92-101

**用途：** EE9999专用，上报内部ErrMsg并返回扩展错误码

---

### 9.2 空指针检查扩展宏

#### NULL_RETURN_ERROR_WITH_EXT_ERRCODE `[LOG] [COND] [RETURN]`

**定义位置：** api_c.h:103-110

**用途：** 空指针检查，打印日志并返回内部错误码

---

#### NULL_RETURN_WARNING_WITH_EXT_ERRCODE `[LOG] [COND] [RETURN]`

**定义位置：** api_c.h:112-121

**用途：** 空指针检查，根据错误码选择打印WARNING日志

---

#### PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE `[LOG] [ERR_OUTER] [COND] [RETURN]`

**定义位置：** api_c.h:123-130

**用途：** EE1004专用，空指针检查上报外部ErrMsg并返回扩展错误码

---

## 十、其他辅助宏

### 10.1 流空指针专用

#### NULL_STREAM_PTR_RETURN_MSG `[LOG] [ERR_INNER] [COND] [RETURN]`

**定义位置：** error_message_manage.hpp:251

```cpp
#define NULL_STREAM_PTR_RETURN_MSG(STREAM)     NULL_PTR_RETURN_MSG((STREAM), RT_ERROR_STREAM_NULL)
```

**用途：** Stream空指针检查专用宏

---

### 10.2 错误码转换宏

**定义位置：** errcode_manage.hpp

| 宏 | 用途 |
|----|------|
| `RT_GET_DRV_ERRCODE` | 获取DRV错误码对应的RT错误码 |
| `RT_GET_ERRDESC` | 获取错误码描述字符串 |
| `RT_GET_EXT_ERRCODE` | 获取RT扩展错误码 |
| `RT_TRANS_EXT_ERRCODE` | 转换扩展错误码 |
| `RT_GET_ERRREASON` | 获取错误原因字符串 |
| `RT_GET_MODULE_NAME` | 获取模块名称 |

---

## 十一、宏调用关系图

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                           第0层：底层函数                                      │
├─────────────────────────────────────────────────────────────────────────────┤
│  dlog_*() │ DlogRecord() │ RecordErrorLog() │ ReportInnerError() │           │
│  ATCReportErrMessage() │ ReportInterErrMessage() │ ReportErrMsg() │           │
└─────────────────────────────────────────────────────────────────────────────┘
                                    │
                                    ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│                           第1层：基础宏                                        │
├─────────────────────────────────────────────────────────────────────────────┤
│  [LOG]                                                                       │
│  RT_LOG → RT_LOG_ERROR/WARNING/INFO/DEBUG/EVENT                              │
│  COND_LOG / COND_LOG_DEBUG / COND_LOG_ERROR                                  │
│                                                                              │
│  [LOG] + [ERR_INNER]                                                         │
│  RT_LOG_INNER_MSG → RT_LOG + REPORT_INNER_ERROR                              │
│                                                                              │
│  [LOG] + [ERR_CALL]                                                          │
│  RT_LOG_CALL_MSG → RT_LOG + REPORT_CALL_ERROR                                │
│                                                                              │
│  [LOG] + [ERR_OUTER]                                                         │
│  RT_LOG_OUTER_MSG → RT_LOG + ReportErrMsg                                    │
│  RT_LOG_OUTER_MSG_IMPL → ErrorCodeProcess                                    │
│  RT_LOG_OUTER_MSG_WITH_FUNC → RT_LOG_OUTER_MSG_IMPL                          │
│  RT_LOG_OUTER_MSG_INVALID_PARAM → RT_LOG_OUTER_MSG_WITH_FUNC (EE1003)        │
└─────────────────────────────────────────────────────────────────────────────┘
                                    │
                                    ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│                           第2层：条件/控制宏                                   │
├─────────────────────────────────────────────────────────────────────────────┤
│  [LOG] + [COND] + [RETURN]                                                   │
│  COND_RETURN_ERROR → COND_RETURN_                                            │
│  ERROR_RETURN → COND_RETURN_ERROR                                            │
│  NULL_PTR_RETURN → COND_RETURN_ERROR                                         │
│                                                                              │
│  [LOG] + [ERR_INNER] + [COND] + [RETURN]                                     │
│  COND_RETURN_ERROR_MSG_INNER → COND_RETURN_ERROR_MSG_ → RT_LOG_INNER_MSG     │
│  ERROR_RETURN_MSG_INNER → ERROR_RETURN_MSG_                                  │
│  NULL_PTR_RETURN_MSG → NULL_PTR_PROC_RETURN_ERROR_MSG_                       │
│                                                                              │
│  [LOG] + [COND] + [PROC] + [RETURN]                                          │
│  COND_PROC_RETURN_ERROR → COND_PROC_RETURN_                                  │
│  NULL_PTR_PROC_RETURN_ERROR                                                  │
│                                                                              │
│  [LOG] + [ERR_INNER] + [COND] + [PROC] + [RETURN]                            │
│  COND_PROC_RETURN_ERROR_MSG_INNER → COND_PROC_RETURN_MSG_                    │
│                                                                              │
│  [LOG] + [COND] + [GOTO]                                                     │
│  COND_GOTO_ERROR → COND_GOTO_WITH_ERRCODE_                                   │
│  ERROR_GOTO → COND_GOTO_ERROR                                                │
│                                                                              │
│  [LOG] + [ERR_INNER] + [COND] + [GOTO]                                       │
│  ERROR_GOTO_MSG_INNER → ERROR_GOTO_MSG_                                      │
│  COND_GOTO_ERROR_MSG_AND_ASSIGN_INNER → COND_GOTO_ERROR_MSG_AND_ASSIGN_      │
│                                                                              │
│  [LOG] + [ERR_INNER] + [COND] + [PROC] + [GOTO]                              │
│  ERROR_PROC_GOTO_MSG_INNER → ERROR_PROC_GOTO_MSG_                            │
│  COND_PROC_GOTO_MSG_INNER → COND_PROC_GOTO_MSG_                              │
└─────────────────────────────────────────────────────────────────────────────┘
                                    │
                                    ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│                           第3层：专用宏                                        │
├─────────────────────────────────────────────────────────────────────────────┤
│  [ERR_OUTER] 专用                                                            │
│  COND_RETURN_AND_MSG_OUTER → RT_LOG_OUTER_MSG_IMPL                           │
│  COND_RETURN_AND_MSG_OUTER_WITH_PARAM → RT_LOG_OUTER_MSG_INVALID_PARAM (EE1003)│
│  NULL_PTR_RETURN_MSG_OUTER → RT_LOG_OUTER_MSG_WITH_FUNC (EE1004)             │
│  COND_GOTO_MSG_OUTER → RT_LOG_OUTER_MSG_IMPL                                 │
│                                                                              │
│  [ERR_CALL] 专用                                                             │
│  ERROR_GOTO_MSG_CALL → RT_LOG_CALL_MSG                                       │
│  COND_RETURN_ERROR_MSG_CALL → RT_LOG_CALL_MSG                                │
│  COND_GOTO_ERROR_MSG_AND_ASSIGN_CALL → RT_LOG_CALL_MSG                       │
│  NULL_PTR_GOTO_MSG_CALL → COND_GOTO_ERROR_MSG_AND_ASSIGN_CALL                │
│                                                                              │
│  API层扩展                                                                   │
│  REPORT_FUNC_ERROR_REASON → RT_LOG + FuncErrorReason                         │
│  COND_RETURN_WITH_EXT_ERRCODE → RT_LOG_INNER_MSG/OUTER_MSG                   │
└─────────────────────────────────────────────────────────────────────────────┘
```

---

## 十二、宏替换关系表

### 12.1 替换规则说明

在进行ErrMsg整改时，需要确保：

1. **返回值不变**：替换后函数返回值必须相同
2. **GOTO目标不变**：涉及GOTO的宏，跳转标签必须相同
3. **条件判断不变**：条件表达式必须一致
4. **PROC执行顺序可能变化**：需确认是否影响业务逻辑

### 12.2 纯Log → ErrMsg 替换关系表

#### A. 第1层：基础宏替换

| 纯Log宏 | ErrMsg宏 | 差异点 | 安全性 |
|---------|---------|--------|--------|
| `RT_LOG(RT_LOG_ERROR, format, ...)` | `RT_LOG_INNER_MSG(RT_LOG_ERROR, format, ...)` | 新增ErrMsg上报（EE9999） | ✅ 安全 |
| `RT_LOG(RT_LOG_ERROR, format, ...)` | `RT_LOG_CALL_MSG(module_type, format, ...)` | 新增ErrMsg上报（模块调用错误码） | ⚠️ 需指定module_type |
| `RT_LOG(RT_LOG_ERROR, format, ...)` | `RT_LOG_OUTER_MSG(error_code, format, ...)` | 新增ErrMsg上报（外部错误码） | ⚠️ 需指定error_code |

#### B. 第2层：条件返回宏替换

| 纯Log宏 | ErrMsg宏 | 差异点 | 安全性 |
|---------|---------|--------|--------|
| `COND_RETURN_ERROR(COND, ERRCODE, format, ...)` | `COND_RETURN_ERROR_MSG_INNER(COND, ERRCODE, format, ...)` | 新增ErrMsg上报 | ✅ 安全 |
| `ERROR_RETURN(ERRCODE, format, ...)` | `ERROR_RETURN_MSG_INNER(ERRCODE, format, ...)` | 新增ErrMsg上报 | ✅ 安全 |
| `NULL_PTR_RETURN(PTR, ERRCODE)` | `NULL_PTR_RETURN_MSG(PTR, ERRCODE)` | 新增ErrMsg上报 | ✅ 安全 |
| `NULL_PTR_RETURN(PTR, ERRCODE)` | `NULL_PTR_RETURN_MSG_OUTER(PTR, RET_CODE)` | 新增ErrMsg上报（EE1004），参数含义变化 | ⚠️ RET_CODE≠ERRCODE |

#### C. 第2层：带PROC的条件返回宏替换

| 纯Log宏 | ErrMsg宏 | 差异点 | 安全性 |
|---------|---------|--------|--------|
| `COND_PROC_RETURN_ERROR(COND, ERRCODE, PROC, format, ...)` | `COND_PROC_RETURN_ERROR_MSG_INNER(COND, ERRCODE, PROC, format, ...)` | **PROC执行顺序变化** | ⚠️ 需确认PROC依赖 |
| `NULL_PTR_PROC_RETURN_ERROR(PTR, ERR, PROC)` | `NULL_PTR_PROC_RETURN_ERROR_MSG_INNER(PTR, ERR, PROC)` | **PROC执行顺序变化** | ⚠️ 需确认PROC依赖 |

**PROC执行顺序差异详解：**

```
纯Log版（COND_PROC_RETURN_ERROR）：
┌─────────────────────────────────────┐
│ if (unlikely(COND)) {               │
│     RT_LOG(LOGTYPE, format, ...);   │ ← 先Log
│     PROC;                           │ ← 后PROC
│     return ERRCODE;                 │
│ }                                   │
└─────────────────────────────────────┘

ErrMsg版（COND_PROC_RETURN_ERROR_MSG_INNER）：
┌─────────────────────────────────────┐
│ if (unlikely(COND)) {               │
│     PROC;                           │ ← 先PROC
│     RT_LOG_INNER_MSG(...);          │ ← 后ErrMsg
│     return ERRCODE;                 │
│ }                                   │
└─────────────────────────────────────┘
```

#### D. 第2层：GOTO宏替换

| 纯Log宏 | ErrMsg宏 | 差异点 | 安全性 |
|---------|---------|--------|--------|
| `ERROR_GOTO(ERRCODE, LABEL, format, ...)` | `ERROR_GOTO_MSG_INNER(ERRCODE, LABEL, format, ...)` | **ErrMsg版无ERROR赋值** | ⚠️ 需确认ERROR变量 |
| `ERROR_GOTO(ERRCODE, LABEL, format, ...)` | `COND_GOTO_ERROR_MSG_AND_ASSIGN_INNER(ERRCODE!=RT_ERROR_NONE, LABEL, ERROR, ERRCODE, format, ...)` | ErrMsg版有ERROR赋值 | ✅ 安全（需加ERROR参数） |
| `COND_GOTO_ERROR(COND, LABEL, ERROR, ERRCODE, format, ...)` | `COND_GOTO_ERROR_MSG_AND_ASSIGN_INNER(COND, LABEL, ERROR, ERRCODE, format, ...)` | 新增ErrMsg上报 | ✅ 安全 |
| `ERROR_GOTO(ERRCODE, LABEL, format, ...)` | `ERROR_GOTO_MSG_CALL(MODULE_TYPE, ERRCODE, LABEL, format, ...)` | **ErrMsg版无ERROR赋值，新增MODULE_TYPE参数** | ⚠️ 参数变化+需确认ERROR |

#### E. 第3层：模块调用专用替换

| 纯Log宏 | ErrMsg宏 | 差异点 | 安全性 |
|---------|---------|--------|--------|
| `COND_RETURN_ERROR(COND, ERRCODE, format, ...)` | `COND_RETURN_ERROR_MSG_CALL(MODULE_TYPE, COND, ERRCODE, format, ...)` | 新增MODULE_TYPE参数 | ⚠️ 需指定MODULE_TYPE |
| `ERROR_RETURN(ERRCODE, format, ...)` | `ERROR_RETURN_MSG_CALL(MODULE_TYPE, ERRCODE, format, ...)` | 新增MODULE_TYPE参数 | ⚠️ 需指定MODULE_TYPE |

---

### 12.3 ErrMsg → 纯Log 替换关系表

#### A. 第1层：基础宏替换

| ErrMsg宏 | 纯Log宏 | 差异点 | 安全性 |
|---------|---------|--------|--------|
| `RT_LOG_INNER_MSG(RT_LOG_ERROR, format, ...)` | `RT_LOG(RT_LOG_ERROR, format, ...)` | 删除ErrMsg上报 | ✅ 安全 |
| `RT_LOG_CALL_MSG(module_type, format, ...)` | `RT_LOG(RT_LOG_ERROR, format, ...)` | 删除ErrMsg上报，移除module_type | ✅ 安全 |
| `RT_LOG_OUTER_MSG(error_code, format, ...)` | `RT_LOG(RT_LOG_ERROR, format, ...)` | 删除ErrMsg上报，移除error_code | ✅ 安全 |
| `RT_LOG_OUTER_MSG_INVALID_PARAM(parm, ...)` | `RT_LOG(RT_LOG_ERROR, "Invalid param %s, expected ...", parm, ...)` | 参数格式变化，需重写Log | ⚠️ 需重写format |

#### B. 第2层：条件返回宏替换

| ErrMsg宏 | 纯Log宏 | 差异点 | 安全性 |
|---------|---------|--------|--------|
| `COND_RETURN_ERROR_MSG_INNER(COND, ERRCODE, format, ...)` | `COND_RETURN_ERROR(COND, ERRCODE, format, ...)` | 删除ErrMsg上报 | ✅ 安全 |
| `ERROR_RETURN_MSG_INNER(ERRCODE, format, ...)` | `ERROR_RETURN(ERRCODE, format, ...)` | 删除ErrMsg上报 | ✅ 安全 |
| `NULL_PTR_RETURN_MSG(PTR, ERRCODE)` | `NULL_PTR_RETURN(PTR, ERRCODE)` | 删除ErrMsg上报 | ✅ 安全 |
| `NULL_PTR_RETURN_MSG_OUTER(PTR, RET_CODE)` | `NULL_PTR_RETURN(PTR, RET_CODE)` | 删除ErrMsg上报（EE1004） | ✅ 安全 |

#### C. 第2层：带PROC的条件返回宏替换

| ErrMsg宏 | 纯Log宏 | 差异点 | 安全性 |
|---------|---------|--------|--------|
| `COND_PROC_RETURN_ERROR_MSG_INNER(COND, ERRCODE, PROC, format, ...)` | `COND_PROC_RETURN_ERROR(COND, ERRCODE, PROC, format, ...)` | **PROC执行顺序变化** | ⚠️ 需确认PROC依赖 |
| `ERROR_PROC_RETURN_MSG_INNER(ERRCODE, PROC, format, ...)` | `COND_PROC_RETURN_ERROR(ERRCODE!=RT_ERROR_NONE, ERRCODE, PROC, format, ...)` | 需补条件表达式 | ⚠️ 需补COND |
| `NULL_PTR_PROC_RETURN_ERROR_MSG_INNER(PTR, ERR, PROC)` | `NULL_PTR_PROC_RETURN_ERROR(PTR, ERR, PROC)` | **PROC执行顺序变化** | ⚠️ 需确认PROC依赖 |

**PROC执行顺序差异详解：**

```
ErrMsg版（COND_PROC_RETURN_ERROR_MSG_INNER）：
┌─────────────────────────────────────┐
│ if (unlikely(COND)) {               │
│     PROC;                           │ ← 先PROC
│     RT_LOG_INNER_MSG(...);          │ ← 后ErrMsg
│     return ERRCODE;                 │
│ }                                   │
└─────────────────────────────────────┘

纯Log版（COND_PROC_RETURN_ERROR）：
┌─────────────────────────────────────┐
│ if (unlikely(COND)) {               │
│     RT_LOG(LOGTYPE, format, ...);   │ ← 先Log
│     PROC;                           │ ← 后PROC
│     return ERRCODE;                 │
│ }                                   │
└─────────────────────────────────────┘
```

**替换风险分析：**
- 若PROC是资源释放（如`free(ptr)`），顺序变化无影响
- 若PROC涉及状态设置并依赖ErrMsg上报前的状态，可能有影响

#### D. 第2层：GOTO宏替换

| ErrMsg宏 | 纯Log宏 | 差异点 | 安全性 |
|---------|---------|--------|--------|
| `ERROR_GOTO_MSG_INNER(ERRCODE, LABEL, format, ...)` | `ERROR_GOTO(ERRCODE, LABEL, format, ...)` | 纯Log版会额外执行`ERROR = ERRCODE` | ⚠️ ERROR变量赋值新增 |
| `ERROR_GOTO_MSG_INNER(ERRCODE, LABEL, format, ...)` | `COND_GOTO_ERROR(ERRCODE!=RT_ERROR_NONE, LABEL, ERRCODE, ERRCODE, format, ...)` | 纯Log版有ERROR赋值 | ✅ 安全（需补ERROR参数） |
| `COND_GOTO_ERROR_MSG_AND_ASSIGN_INNER(COND, LABEL, ERROR, ERRCODE, format, ...)` | `COND_GOTO_ERROR(COND, LABEL, ERROR, ERRCODE, format, ...)` | 删除ErrMsg上报 | ✅ 安全 |
| `NULL_PTR_GOTO_MSG_INNER(PTR, LABEL, ERROR, ERRCODE)` | `COND_GOTO_ERROR(PTR==nullptr, LABEL, ERROR, ERRCODE, "PTR is NULL!")` | Log内容变化 | ✅ 安全（Log内容可调整） |
| `ERROR_GOTO_MSG_CALL(MODULE_TYPE, ERRCODE, LABEL, format, ...)` | `ERROR_GOTO(ERRCODE, LABEL, format, ...)` | 移除MODULE_TYPE，纯Log版有ERROR赋值 | ⚠️ 参数变化+新增ERROR赋值 |

#### E. 第3层：模块调用专用替换

| ErrMsg宏 | 纯Log宏 | 差异点 | 安全性 |
|---------|---------|--------|--------|
| `COND_RETURN_ERROR_MSG_CALL(MODULE_TYPE, COND, ERRCODE, format, ...)` | `COND_RETURN_ERROR(COND, ERRCODE, format, ...)` | 移除MODULE_TYPE | ✅ 安全 |
| `ERROR_RETURN_MSG_CALL(MODULE_TYPE, ERRCODE, format, ...)` | `ERROR_RETURN(ERRCODE, format, ...)` | 移除MODULE_TYPE | ✅ 安全 |
| `ERROR_GOTO_MSG_CALL(MODULE_TYPE, ERRCODE, LABEL, format, ...)` | `ERROR_GOTO(ERRCODE, LABEL, format, ...)` | 移除MODULE_TYPE，纯Log版有ERROR赋值 | ⚠️ 新增ERROR赋值 |
| `COND_PROC_GOTO_MSG_CALL(MODULE_TYPE, COND, LABEL, PROC, format, ...)` | 无直接对应 | 需使用其他宏组合 | ⚠️ 需新组合 |

#### F. 第3层：外部ErrMsg专用替换

| ErrMsg宏 | 纯Log宏 | 差异点 | 安全性 |
|---------|---------|--------|--------|
| `COND_RETURN_AND_MSG_OUTER(COND, RTERRCODE, ERRCODE, ...)` | `COND_RETURN_ERROR(COND, RTERRCODE, format, ...)` | 移除ERRCODE，需补format | ⚠️ 需补format参数 |
| `COND_RETURN_AND_MSG_OUTER_WITH_PARAM(COND, RTERRCODE, param, ...)` | `COND_RETURN_ERROR(COND, RTERRCODE, "Invalid param %s", param)` | 格式变化 | ⚠️ 需重写format |
| `COND_GOTO_MSG_OUTER(COND, LABEL, ERROR, RTERRCODE, ERRCODE, ...)` | `COND_GOTO_ERROR(COND, LABEL, ERROR, RTERRCODE, format, ...)` | 移除ERRCODE，需补format | ⚠️ 需补format参数 |
| `NULL_PTR_RETURN_MSG_OUTER(PTR, RET_CODE)` | `NULL_PTR_RETURN(PTR, RET_CODE)` | 删除ErrMsg上报（EE1004） | ✅ 安全 |

---

### 12.4 特殊替换场景汇总

#### ⚠️ 需特别注意的替换（PROC执行顺序变化）

| 原宏 | 目标宏 | 影响 | 建议 |
|------|--------|------|------|
| `COND_PROC_RETURN_ERROR` → `COND_PROC_RETURN_ERROR_MSG_INNER` | Log→PROC 变为 PROC→ErrMsg | PROC在Log前执行变为在ErrMsg前执行 | 确认PROC无状态依赖 |
| `COND_PROC_RETURN_ERROR_MSG_INNER` → `COND_PROC_RETURN_ERROR` | PROC→ErrMsg 变为 Log→PROC | PROC在ErrMsg前执行变为在Log后执行 | 确认PROC无状态依赖 |

#### ⚠️ 需特别注意的替换（ERROR赋值变化）

| 原宏 | 目标宏 | 影响 | 建议 |
|------|--------|------|------|
| `ERROR_GOTO` → `ERROR_GOTO_MSG_INNER` | 有ERROR赋值 → 无ERROR赋值 | ERROR变量不再被赋值 | 确认ERROR是否需要赋值，或改用`COND_GOTO_ERROR_MSG_AND_ASSIGN_INNER` |
| `ERROR_GOTO_MSG_INNER` → `ERROR_GOTO` | 无ERROR赋值 → 有ERROR赋值 | ERROR变量被额外赋值 | 确认是否影响后续逻辑 |

#### ⚠️ 需特别注意的替换（参数变化）

| 原宏 | 目标宏 | 影响 | 建议 |
|------|--------|------|------|
| `ERROR_GOTO(ERRCODE, LABEL, format, ...)` → `ERROR_GOTO_MSG_CALL(MODULE_TYPE, ERRCODE, LABEL, format, ...)` | 无MODULE_TYPE → 有MODULE_TYPE | 新增模块类型参数 | 指定正确的MODULE_TYPE |
| `ERROR_GOTO_MSG_CALL(MODULE_TYPE, ERRCODE, LABEL, format, ...)` → `ERROR_GOTO(ERRCODE, LABEL, format, ...)` | 有MODULE_TYPE → 无MODULE_TYPE | 移除模块类型参数 | ✅ 直接移除 |

---

### 12.5 安全替换总结

#### ✅ 可直接替换（无风险）

| 类型 | 替换规则 |
|------|---------|
| **条件返回** | `COND_RETURN_ERROR` ↔ `COND_RETURN_ERROR_MSG_INNER` |
| **错误返回** | `ERROR_RETURN` ↔ `ERROR_RETURN_MSG_INNER` |
| **空指针返回** | `NULL_PTR_RETURN` ↔ `NULL_PTR_RETURN_MSG` |
| **条件GOTO（带ERROR赋值）** | `COND_GOTO_ERROR` ↔ `COND_GOTO_ERROR_MSG_AND_ASSIGN_INNER` |
| **基础日志** | `RT_LOG(RT_LOG_ERROR)` ↔ `RT_LOG_INNER_MSG(RT_LOG_ERROR)` |

#### ⚠️ 需确认后替换（有风险）

| 类型 | 替换规则 | 风险点 |
|------|---------|--------|
| **带PROC的条件返回** | `COND_PROC_RETURN_ERROR` ↔ `COND_PROC_RETURN_ERROR_MSG_INNER` | PROC执行顺序变化 |
| **无ERROR赋值的GOTO** | `ERROR_GOTO` ↔ `ERROR_GOTO_MSG_INNER` | ERROR赋值变化 |
| **模块调用GOTO** | `ERROR_GOTO` ↔ `ERROR_GOTO_MSG_CALL` | 参数变化+ERROR赋值变化 |
| **EE1003专用** | `*_OUTER_MSG_INVALID_PARAM` ↔ `RT_LOG` | 格式参数完全不同 |

---

## 十三、使用建议

### 13.1 宏选择指南

| 场景 | 推荐宏 | 说明 |
|------|--------|------|
| 仅打印日志 | `RT_LOG` | 纯日志，不上报ErrMsg |
| 条件成立打印日志并返回 | `COND_RETURN_ERROR` | 纯日志版本 |
| 上报内部错误（EE9999） | `RT_LOG_INNER_MSG` | 日志+内部ErrMsg |
| 条件成立上报内部错误并返回 | `COND_RETURN_ERROR_MSG_INNER` | 日志+内部ErrMsg+返回 |
| 上报外部错误（EE0000-EE8999） | `RT_LOG_OUTER_MSG_IMPL` | 外部ErrMsg底层 |
| EE1003参数校验失败 | `RT_LOG_OUTER_MSG_INVALID_PARAM` | EE1003专用 |
| EE1004空指针 | `NULL_PTR_RETURN_MSG_OUTER` | EE1004专用 |
| DRV调用失败 | `RT_LOG_CALL_MSG` 或 `ERROR_GOTO_MSG_CALL` | 模块调用ErrMsg |
| 需执行清理操作再返回 | `COND_PROC_RETURN_ERROR` | 先Log后PROC |
| 需执行清理操作再上报ErrMsg | `COND_PROC_RETURN_ERROR_MSG_INNER` | 先PROC后ErrMsg |
| 错误处理跳转到清理标签 | `ERROR_GOTO` 或 `ERROR_GOTO_MSG_INNER` | GOTO版本 |

### 13.2 ErrMsg整改注意事项

当进行ErrMsg整改时：

1. **返回值不变**：新宏必须保持相同的返回值
2. **GOTO目标不变**：涉及GOTO的宏，跳转标签不能改变
3. **条件判断不变**：条件表达式必须一致
4. **PROC执行顺序**：注意PROC在Log前后执行的区别，确认是否影响业务
5. **ERROR赋值**：注意GOTO宏是否有ERROR变量赋值行为差异
6. **Log内容一致性**：新Log内容应与原ErrMsg描述一致

### 13.3 错误码选择指南

| 错误类型 | 错误码范围 | 使用场景 |
|---------|-----------|---------|
| **EE9999** | 内部错误 | Runtime内部错误，不可恢复 |
| **EE8888** | GE内部错误 | GE模块内部错误 |
| **EE1001** | 参数无效 | 参数为空、格式错误等 |
| **EE1002** | 参数无效 | 参数范围错误 |
| **EE1003** | 参数无效 | 参数值不符合预期 |
| **EE1004** | 参数无效 | 指针为空 |
| **EE1010** | 内存分配失败 | 申请内存失败 |
| **WE0001** | 警告 | 非错误级别的警告 |

---

## 附录：待删除宏

以下宏标记为"整改代码上线之后删除"：

| 宏 | 定义位置 | 说明 |
|----|---------|------|
| `ZERO_RETURN_MSG_OUTER` | error_message_manage.hpp:134 | 用`ZERO_RETURN_AND_MSG_OUTER`替代 |
| `COND_RETURN_ERROR_WITH_EXT_ERRCODE` | api_c.h:52 | 用`COND_RETURN_WITH_EXT_ERRCODE`替代 |