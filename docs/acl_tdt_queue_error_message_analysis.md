# acl_tdt_queue 模块错误上报排查报告

## 排查依据
基于 `docs/docs/error_message_rectification_requirements.md` 中的整改要求进行排查。

---

## 一、严重问题

### 1. 队列满/空处理错误（违反要求a、b）

#### 问题位置
**文件**: `queue_process.cpp:23-48, 50-75`

```cpp
aclError QueueProcessor::acltdtEnqueue(const uint32_t qid, const acltdtBuf buf, const int32_t timeout)
{
    // ...
    do {
        const rtError_t rtRet = rtMemQueueEnQueue(deviceId, qid, buf);
        if (rtRet == RT_ERROR_NONE) {
            return ACL_SUCCESS;
        }
        if (rtRet != ACL_ERROR_RT_QUEUE_FULL) {
            ACL_LOG_CALL_ERROR("[Enqueue][Queue]fail to enqueue result = %d", rtRet);
            return rtRet;
        }
        // ...
    } while (continueFlag || (timeout < 0));
    return ACL_ERROR_FAILURE;  // ❌ 问题1：超时返回内部错误
}
```

#### 问题分析
1. **队列满时返回错误码不一致**：
   - 队列满（`ACL_ERROR_RT_QUEUE_FULL`）时继续重试，超时后返回 `ACL_ERROR_FAILURE`
   - 队列满是临时可恢复的异常，属于用户错误，应返回用户错误码

2. **未上报结构化错误**：
   - 超时后只返回 `ACL_ERROR_FAILURE`，未调用 `ReportInputError`

#### 整改建议
```cpp
// 超时后应返回用户错误码
ACL_LOG_WARN("Enqueue timeout, queue is full, qid=%u, timeout=%d", qid, timeout);
acl::AclErrorLogManager::ReportInputError("EH0020",
    std::vector<const char *>({"func", "qid", "timeout"}),
    std::vector<const char *>({__func__, std::to_string(qid).c_str(), std::to_string(timeout).c_str()}));
return ACL_ERROR_RT_QUEUE_FULL;  // 返回原始错误码
```

---

### 2. 参数错误未上报结构化错误（违反要求a、b）

#### 问题位置1
**文件**: `queue.cpp:26-29`

```cpp
if (srcLen > dstLen) {
    ACL_LOG_INNER_ERROR("[Check][Len]src length=%zu is larger than dst length=%zu when memcpy", srcLen, dstLen);
    return ACL_ERROR_INVALID_PARAM;  // ❌ 未上报结构化错误
}
```

#### 问题分析
- 用户参数错误，应使用 `ReportInputError` 上报
- 使用了 `ACL_LOG_INNER_ERROR`（内部错误日志），应使用 `ACL_LOG_ERROR`

#### 整改建议
```cpp
if (srcLen > dstLen) {
    ACL_LOG_ERROR("[Check][Len]src length=%zu is larger than dst length=%zu when memcpy", srcLen, dstLen);
    acl::AclErrorLogManager::ReportInputError("EH0009",
        std::vector<const char *>({"func", "value", "param", "reason"}),
        std::vector<const char *>({__func__, std::to_string(srcLen).c_str(), "srcLen",
            "srcLen must not be larger than dstLen"}));
    return ACL_ERROR_INVALID_PARAM;
}
```

#### 问题位置2
**文件**: `queue.cpp:364-368`

```cpp
if ((tmpLen + 1U) > static_cast<size_t>(RT_MQ_MAX_NAME_LEN)) {
    ACL_LOG_ERROR("queue name len [%zu] can not be larger than %d",
                  tmpLen + 1U, RT_MQ_MAX_NAME_LEN);
    return ACL_ERROR_INVALID_PARAM;  // ❌ 未上报结构化错误
}
```

#### 整改建议
```cpp
if ((tmpLen + 1U) > static_cast<size_t>(RT_MQ_MAX_NAME_LEN)) {
    ACL_LOG_ERROR("queue name len [%zu] can not be larger than %d",
                  tmpLen + 1U, RT_MQ_MAX_NAME_LEN);
    acl::AclErrorLogManager::ReportInputError("EH0009",
        std::vector<const char *>({"func", "value", "param", "reason"}),
        std::vector<const char *>({__func__, std::to_string(tmpLen).c_str(), "queue name length",
            "queue name length must not be larger than RT_MQ_MAX_NAME_LEN"}));
    return ACL_ERROR_INVALID_PARAM;
}
```

#### 问题位置3
**文件**: `queue.cpp:46-48`

```cpp
if (!queryInfo->isConfigMode) {
    ACL_LOG_ERROR("mode must be set in acltdtQueueRouteQueryInfo, please use acltdtSetQueueRouteQueryInfo");
    return ACL_ERROR_INVALID_PARAM;  // ❌ 未上报结构化错误
}
```

#### 整改建议
```cpp
if (!queryInfo->isConfigMode) {
    ACL_LOG_ERROR("mode must be set in acltdtQueueRouteQueryInfo, please use acltdtSetQueueRouteQueryInfo");
    acl::AclErrorLogManager::ReportInputError("EH0009",
        std::vector<const char *>({"func", "value", "param", "reason"}),
        std::vector<const char *>({__func__, "false", "queryInfo->isConfigMode",
            "mode must be set in acltdtQueueRouteQueryInfo, please use acltdtSetQueueRouteQueryInfo"}));
    return ACL_ERROR_INVALID_PARAM;
}
```

#### 问题位置4
**文件**: `queue.cpp:492-497`

```cpp
if (index >= routeList->routeList.size()) {
    ACL_LOG_ERROR("[Check][index] index [%zu] must be smaller than [%zu]", index, routeList->routeList.size());
    const char_t *argList[] = {"func", "value", "param", "reason"};
    std::string expect= "greater than routeList size " + std::to_string(routeList->routeList.size());
    const char_t *argVal[] = {__func__, std::to_string(index).c_str(), "index", expect.c_str()};
    acl::AclErrorLogManager::ReportInputErrorWithChar("EH0009", argList, argVal, 4UL);
    return ACL_ERROR_INVALID_PARAM;  // ✅ 已上报，但描述不准确
}
```

#### 问题分析
- 已上报结构化错误，但 reason 描述不准确："greater than routeList size" 应改为 "index must be smaller than routeList size"

---

### 3. memcpy_s 失败未上报（违反要求e、j）

#### 问题位置
**文件**: `queue.cpp:31-34`

```cpp
const auto ret = memcpy_s(dst, dstLen, src, srcLen);
if (ret != EOK) {
    ACL_LOG_INNER_ERROR("[Call][MemCpy]call memcpy failed, result=%d, srcLen=%zu, dstLen=%zu",
        ret, srcLen, dstLen);
    return ACL_ERROR_FAILURE;  // ❌ 问题1：返回内部错误码
    // ❌ 问题2：未上报结构化错误
}
```

#### 问题分析
1. **错误码选择错误**：
   - `memcpy_s` 参数均为内部参数（src、dst、srcLen、dstLen）
   - 根据要求(e)，应上报内部错误（EX9XXX）
   - 当前返回 `ACL_ERROR_FAILURE`，未明确是否为内部错误

2. **未上报结构化错误**：
   - 根据要求(j)，第一现场需要打印错误日志（已满足）
   - 但未调用 `ReportInnerError` 上报结构化错误

#### 整改建议
```cpp
const auto ret = memcpy_s(dst, dstLen, src, srcLen);
if (ret != EOK) {
    ACL_LOG_INNER_ERROR("[Call][MemCpy]call memcpy failed, result=%d, srcLen=%zu, dstLen=%zu",
        ret, srcLen, dstLen);
    acl::AclErrorLogManager::ReportInnerError("EH9001",
        std::vector<const char *>({"func", "ret", "srcLen", "dstLen"}),
        std::vector<const char *>({__func__, std::to_string(ret).c_str(),
            std::to_string(srcLen).c_str(), std::to_string(dstLen).c_str()}));
    return ACL_ERROR_INTERNAL_ERROR;  // 返回内部错误码
}
```

---

### 4. new 失败未使用 EE1012（违反要求g）

#### 问题位置
**文件**: `queue.cpp:335, 415, 518`

```cpp
acltdtQueueAttr *const attr = new(std::nothrow) acltdtQueueAttr();
ACL_CHECK_MALLOC_RESULT_RET_NULL_REPORT(attr, sizeof(attr));  // ❌ 未使用 EE1012
```

#### 问题分析
- 宏 `ACL_CHECK_MALLOC_RESULT_RET_NULL_REPORT` 使用 `EH0010` 错误码
- 根据要求(g)，new/malloc 失败应统一使用 `EE1012`

#### 宏定义
**文件**: `src/acl/common/log_inner.h:436-445`

```cpp
#define ACL_CHECK_MALLOC_RESULT_RET_NULL_REPORT(val, size) \
    do { \
        if ((val) == nullptr) { \
            ACL_LOG_INNER_ERROR("[Check][Malloc]Allocate memory for [%s] failed, bufferSize=%zu.", #val, size); \
            acl::AclErrorLogManager::ReportInputError("EH0010",  // ❌ 应改为 EE1012
                std::vector<const char *>({"buf_size"}), \
                std::vector<const char *>({std::to_string(size).c_str()})); \
            return nullptr; } \
        } \
    } while (false)
```

#### 整改建议
修改宏定义，将 `EH0010` 改为 `EE1012`：

```cpp
#define ACL_CHECK_MALLOC_RESULT_RET_NULL_REPORT(val, size) \
    do { \
        if ((val) == nullptr) { \
            ACL_LOG_INNER_ERROR("[Check][Malloc]Allocate memory for [%s] failed, bufferSize=%zu.", #val, size); \
            acl::AclErrorLogManager::ReportInputError("EE1012",  // ✅ 使用 EE1012
                std::vector<const char *>({"buf_size"}), \
                std::vector<const char *>({std::to_string(size).c_str()})); \
            return nullptr; } \
        } \
    } while (false)
```

---

### 5. rtMalloc 失败未使用 DRV_MALLOC_ERROR_PROCESS（违反要求f、l）

#### 问题位置1
**文件**: `queue_process_host.cpp:166`

```cpp
ACL_REQUIRES_CALL_RTS_OK(rtMalloc(&devPtr, routeSize, flags, acl::ACL_MODE_ID_U16), rtMalloc);
```

#### 问题分析
- 宏 `ACL_REQUIRES_CALL_RTS_OK` 直接返回 `rtMalloc` 的错误码
- 根据要求(f)，驱动接口报错应调用 `DRV_MALLOC_ERROR_PROCESS` 宏
- 根据要求(l)，资源不足应返回内部错误

#### 宏定义
**文件**: `src/acl/common/log_inner.h:255-267`

```cpp
#define ACL_REQUIRES_CALL_RTS_OK(expr, interface) \
    do { \
        const rtError_t __ret = (expr); \
        if (__ret != RT_ERROR_NONE) { \
            if (__ret == ACL_ERROR_RT_FEATURE_NOT_SUPPORT) { \
                ACL_LOG_WARN("rts api [%s] is not supported currently,", #interface); \
                return __ret; \
            } \
            ACL_LOG_CALL_ERROR("[Call][Rts]call rts api [%s] failed, retCode is %d", #interface, __ret); \
            return __ret;  // ❌ 未使用 DRV_MALLOC_ERROR_PROCESS \
        } \
    } \
    while (false)
```

#### 整改建议
对于 `rtMalloc` 等内存分配接口，应使用专用宏处理：

```cpp
// 在调用处使用专用宏
DRV_MALLOC_ERROR_PROCESS(rtMalloc(&devPtr, routeSize, flags, acl::ACL_MODE_ID_U16), rtMalloc);
```

或修改宏，对内存分配接口特殊处理：

```cpp
#define ACL_REQUIRES_CALL_RTS_OK(expr, interface) \
    do { \
        const rtError_t __ret = (expr); \
        if (__ret != RT_ERROR_NONE) { \
            if (__ret == ACL_ERROR_RT_FEATURE_NOT_SUPPORT) { \
                ACL_LOG_WARN("rts api [%s] is not supported currently,", #interface); \
                return __ret; \
            } \
            ACL_LOG_CALL_ERROR("[Call][Rts]call rts api [%s] failed, retCode is %d", #interface, __ret); \
            /* 对内存分配接口使用专用处理 */ \
            if (strcmp(#interface, "rtMalloc") == 0) { \
                DRV_MALLOC_ERROR_PROCESS(__ret, rtMalloc); \
            } \
            return __ret; \
        } \
    } \
    while (false)
```

#### 问题位置2
**文件**: `queue_process_host.cpp:256, `queue_process.cpp:240, 350`
同样的问题，需要统一整改。

---

### 6. ACL_CHECK_MALLOC_RESULT 宏未上报结构化错误（违反要求j）

#### 宏定义
**文件**: `src/acl/common/log_inner.h:482-488`

```cpp
#define ACL_CHECK_MALLOC_RESULT(val) \
    do { \
        if ((val) == nullptr) { \
            ACL_LOG_INNER_ERROR("[Check][Malloc]Allocate memory for [%s] failed.", #val); \
            return ACL_ERROR_BAD_ALLOC;  // ❌ 未上报结构化错误 \
        } \
    } while (false)
```

#### 问题分析
- 只打印日志，未调用 `ReportInputError` 或 `ReportInnerError`
- 根据要求(j)，第一现场需要打印错误日志（已满足）
- 但未上报结构化错误

#### 整改建议
```cpp
#define ACL_CHECK_MALLOC_RESULT(val) \
    do { \
        if ((val) == nullptr) { \
            ACL_LOG_INNER_ERROR("[Check][Malloc]Allocate memory for [%s] failed.", #val); \
            acl::AclErrorLogManager::ReportInnerError("EE1012", \
                std::vector<const char *>({"func"}), \
                std::vector<const char *>({__func__})); \
            return ACL_ERROR_BAD_ALLOC; \
        } \
    } while (false)
```

---

## 二、中等问题

### 7. 错误码选择不合理（违反要求c、l）

#### 问题位置
多处使用 `ACL_ERROR_FAILURE`，未区分内部错误和用户错误：

| 文件 | 行号 | 场景 | 当前错误码 | 应使用错误码 |
|------|------|------|-----------|-------------|
| `queue.cpp:34` | memcpy_s 失败 | `ACL_ERROR_FAILURE` | 内部错误（EX9XXX） |
| `queue_process.cpp:47` | Enqueue 超时 | `ACL_ERROR_FAILURE` | 用户错误（ACL_ERROR_RT_QUEUE_FULL） |
| `queue_process.cpp:74` | Dequeue 超时 | `ACL_ERROR_FAILURE` | 用户错误（ACL_ERROR_RT_QUEUE_EMPTY） |
| `queue_process.cpp:128` | 队列有路由未解绑 | `ACL_ERROR_FAILURE` | 用户错误（参数错误） |
| `queue_process_host.cpp:66` | 队列有路由未解绑 | `ACL_ERROR_FAILURE` | 用户错误（参数错误） |
| `queue_process_host.cpp:217` | QS 连接失败 | `ACL_ERROR_FAILURE` | 内部错误（EX9XXX） |
| `queue_process_host.cpp:303` | 查询队列路由失败 | `ACL_ERROR_FAILURE` | 内部错误（EX9XXX） |

#### 问题分析
- `ACL_ERROR_FAILURE` 是通用错误码，无法区分错误类型
- 根据要求(c)，内部原因导致的错误应上报 EX9XXX
- 根据要求(l)，资源不足、网络连接异常、创建资源失败归为内部错误

#### 整改建议
根据具体场景选择合适的错误码：
- **内部错误**：使用 `ACL_ERROR_INTERNAL_ERROR` 或定义专用的 EX9XXX 错误码
- **用户错误**：返回具体的用户错误码（如 `ACL_ERROR_RT_QUEUE_FULL`）

---

### 8. 防御性编程判断未明确（违反要求k）

#### 问题位置
**文件**: `queue_manager.cpp:30-31`

```cpp
if (runningEnv != ACL_ACL_ENV_UNKNOWN) {
    return ACL_SUCCESS;
}
```

#### 问题分析
- 这是防御性编程，理论上不会进入此分支
- 根据要求(k)，防御性编程不需要上报结构化错误，只需使用 `RT_LOG` 打印日志
- 当前直接返回，未打印日志

#### 整改建议
```cpp
if (runningEnv != ACL_ACL_ENV_UNKNOWN) {
    ACL_LOG_DEBUG("Running env already initialized, env=%d", runningEnv);
    return ACL_SUCCESS;
}
```

---

## 三、正确实现（参考）

### 9. 不支持功能错误码正确（符合要求）

#### 示例位置
**文件**: `queue_process.cpp:84-88, 97-101`

```cpp
aclError QueueProcessor::acltdtGrantQueue(const uint32_t qid, const int32_t pid, const uint32_t permission,
    const int32_t timeout)
{
    // ...
    ACL_LOG_ERROR("[Unsupport][Feature]acltdtGrantQueue is not supported in this version. Please check.");
    const char_t *argList[] = {"func"};
    const char_t *argVal[] = {__func__};
    acl::AclErrorLogManager::ReportInputErrorWithChar("EH0011", argList, argVal, 1UL);  // ✅ 正确
    return ACL_ERROR_FEATURE_UNSUPPORTED;  // ✅ 正确
}
```

#### 评价
✅ 正确使用了用户错误码 `EH0011` 和 `ACL_ERROR_FEATURE_UNSUPPORTED`
✅ 先打印日志，再上报结构化错误
✅ 错误描述清晰，能指导用户

---

## 四、整改优先级建议

### P0（严重问题，必须立即整改）
1. **队列满/空处理错误** - 可能导致业务逻辑错误
2. **参数错误未上报结构化错误** - 影响用户体验
3. **memcpy_s 失败未上报** - 缺少错误信息

### P1（重要问题，尽快整改）
4. **new 失败未使用 EE1012** - 错误码不统一
5. **rtMalloc 失败未使用 DRV_MALLOC_ERROR_PROCESS** - 驱动接口处理不规范
6. **ACL_CHECK_MALLOC_RESULT 宏未上报结构化错误** - 缺少错误信息

### P2（一般问题，按计划整改）
7. **错误码选择不合理** - 影响错误分类
8. **防御性编程判断未明确** - 代码规范性问题

---

## 五、通用整改建议

### 1. 统一使用专用宏
建议使用以下专用宏替换手动检查：
- `PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE` - 参数空指针检查
- `COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER` - 条件判断返回用户错误
- `COND_RETURN_EXT_ERRCODE_AND_MSG_INNER` - 条件判断返回内部错误

### 2. 区分错误类型
- **用户错误**（非EX9XXX）：
  - 参数错误：EH0007, EH0008, EH0009
  - 特性不支持：EH0011
  - 内存分配失败：EE1012

- **内部错误**（EX9XXX）：
  - 资源不足：EX9XXX
  - 网络连接异常：EX9XXX
  - 创建资源失败：EX9XXX

### 3. 错误上报流程
```
1. 第一现场打印错误日志（ACL_LOG_ERROR/ACL_LOG_INNER_ERROR）
2. 上报结构化错误（ReportInputError/ReportInnerError）
3. 返回合适的错误码
```

### 4. 避免重复上报
- 分析调用链，避免在多个层次上报同一错误
- 上层函数应透传下层返回的错误码

---

## 六、总结

### 问题统计
| 问题类型 | 数量 |
|---------|------|
| 参数错误未上报 | 4 |
| memcpy_s 失败未上报 | 1 |
| new 失败未使用 EE1012 | 3 |
| 队列满/空处理错误 | 2 |
| rtMalloc 失败未使用专用宏 | 4 |
| 宏未上报结构化错误 | 2 |
| 错误码选择不合理 | 7 |
| 防御性编程未明确 | 1 |
| **总计** | **24** |

### 符合要求的实现
- 不支持功能错误处理（EH0011）✅
- 空指针参数检查（ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT）✅

### 需要修改的文件
1. `queue.cpp` - 参数检查、memcpy_s 处理
2. `queue_process.cpp` - 队列满/空处理
3. `queue_process_host.cpp` - rtMalloc 处理
4. `queue_process_sp.cpp` - rtMalloc 处理
5. `queue_process_ccpu.cpp` - rtMalloc 处理
6. `queue_manager.cpp` - 防御性编程
7. `src/acl/common/log_inner.h` - 宏定义修改

---

## 附录：相关错误码定义

### 用户错误码
| 错误码 | 描述 |
|--------|------|
| EH0007 | 参数值不在预期范围内 |
| EH0008 | 参数为空指针 |
| EH0009 | 参数不满足条件 |
| EH0010 | 内存分配失败（应改为 EE1012） |
| EH0011 | 特性不支持 |
| EE1012 | 内存分配失败 |

### 内部错误码
| 错误码 | 描述 |
|--------|------|
| EX9XXX | 内部错误（具体编码待定义） |

### Runtime 错误码
| 错误码 | 描述 |
|--------|------|
| ACL_ERROR_RT_QUEUE_FULL (207014) | 队列满 |
| ACL_ERROR_RT_QUEUE_EMPTY (207013) | 队列空 |
| ACL_ERROR_FAILURE | 通用错误 |
| ACL_ERROR_INTERNAL_ERROR | 内部错误 |
| ACL_ERROR_INVALID_PARAM | 参数错误 |
| ACL_ERROR_BAD_ALLOC | 内存分配失败 |
| ACL_ERROR_FEATURE_UNSUPPORTED | 特性不支持 |
