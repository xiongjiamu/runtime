# Event.cc 调用链深度分析报告

## 一、调用链完整路径

### 1.1 Wait 函数调用链

```
用户层 API
  ↓ aclrtStreamWaitEvent (acl_rt_wrapper.h:115)
    参数: aclrtStream stream, aclrtEvent event
    
Runtime API 层
  ↓ rtStreamWaitEvent (api_c_stream.cc:120)
    参数验证: RT_VALIDATE_AND_UNWRAP_OBJECT(stm, Stream, exeStream)
    参数验证: RT_VALIDATE_AND_UNWRAP_OBJECT(evt, Event, waitEvent)
    调用: apiInstance->StreamWaitEvent(exeStream, waitEvent, timeout)
    
API 实现层
  ↓ ApiImpl::StreamWaitEvent (api_impl.cc:1469)
    参数处理: curStm = stm (用户传入的 stream)
    参数处理: evt (用户传入的 event)
    上下文验证: CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL)
    调用: curStm->WaitEvent(evt, timeout)
    
Stream 层
  ↓ Stream::WaitEvent (stream.cc:1620)
    参数传递: evt->Wait(this, timeout)
    关键: stream 参数由用户传入，event 参数由用户传入
    
Event 层 (核心)
  ↓ Event::Wait (event.cc:515)
    参数: Stream * const stm (来自用户调用)
    参数: const uint32_t timeout
    Line 529: 错误检测 - Wait 前未 Record
    Line 530: RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1018, ...)
```

### 1.2 Record 函数调用链

```
用户层 API
  ↓ aclrtRecordEvent (acl_rt_wrapper.h:62)
    
Runtime API 层
  ↓ rtEventRecord (api_c.cc:717)
    参数验证: RT_VALIDATE_AND_UNWRAP_OBJECT(evt, Event, eventPtr)
    参数验证: RT_VALIDATE_AND_UNWRAP_OBJECT(stm, Stream, streamPtr)
    
API 实现层
  ↓ ApiImpl::EventRecord (api_impl.cc:1954)
    参数处理: curStm = stm (用户传入的 stream)
    调用: evt->Record(curStm, true)
    
Event 层
  ↓ Event::Record (event.cc:404)
    Line 406: NULL_PTR_RETURN_MSG(stm, RT_ERROR_STREAM_NULL)
    Line 421: AllocTask - 分配任务
    Line 428: ERROR_GOTO_MSG_INNER - Event ID 分配失败
    Line 441: ERROR_GOTO_MSG_INNER - Record task init 失败
    Line 453: ERROR_GOTO_MSG_INNER - Submit record task 失败
```

## 二、Line 529 (EE1018) 错误分析

### 2.1 错误触发条件

**位置**: event.cc:527-533

```cpp
if ((!isNotify_) && ((eventFlag_ & (RT_EVENT_DDSYNC_NS | RT_EVENT_EXTERNAL)) == 0U) &&
    (!HasRecord() || (eventId == INVALID_EVENT_ID))) {
    RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1018, 
        "The wait event cannot be submitted before the record event.");
    EventIdCountSub(eventId);
    return RT_ERROR_INVALID_VALUE;
}
```

**触发条件**：
1. `!isNotify_` - 不是通知类型的 event
2. `eventFlag_` 不包含 `RT_EVENT_DDSYNC_NS` 或 `RT_EVENT_EXTERNAL`
3. `!HasRecord()` - 该 event 尚未被 record，或
4. `eventId == INVALID_EVENT_ID` - event ID 无效

### 2.2 错误性质判断

**✅ 这是用户错误**

**理由**：
1. **用户应该先调用 Record 再调用 Wait**：Event 的标准使用模式是先在 stream A 上 Record，然后在 stream B 上 Wait，建立流间依赖关系
2. **参数来自用户**：
   - stream 参数：由用户通过 `aclrtStreamWaitEvent` 传入
   - event 参数：由用户通过 `aclrtStreamWaitEvent` 传入
3. **正确上报了结构化错误**：
   - 使用 `RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1018, ...)` 上报
   - 这是面向用户的结构化错误，符合错误上报规范

### 2.3 错误上报机制

**上报方式**: `RT_LOG_OUTER_MSG_WITH_FUNC`

**定义位置**: rt_log.h:43

```cpp
enum class ErrorCode {
    EE1018,  // Wait event cannot be submitted before record event
}
```

**错误码含义**: EE1018 - Wait 事件前未 Record

**上报流程**:
```cpp
RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1018, message)
  ↓ ProcessErrorCodeImpl(ErrorCode::EE1018, file, line, func, values)
    ↓ PrintErrMsgToLog(ErrorCode::EE1018, ...)
      ↓ ReportErrMsg("EE1018", valueString)
```

## 三、内部错误统计与分析

### 3.1 内部错误统计

**event.cc 中的内部错误数量**: **15处**

| 函数 | 内部错误数量 | 错误类型 |
|------|-------------|---------|
| Event::Record | 4处 | 任务分配、Event ID分配、任务初始化、任务提交 |
| Event::Wait | 1处 | 任务提交失败 |
| Event::Reset | 1处 | 任务提交失败 |
| Event::QueryEventTask | 2处 | Stream查询失败 |
| Event::RecordForNotify | 2处 | 任务初始化、任务提交 |
| Event::Synchronize | 1处 | Notifier创建失败 |
| Event::QueryEventWaitStatus | 1处 | Query失败 |
| Event::WaitTask | 1处 | Stream查询失败 |
| 其他函数 | 3处 | 各种查询失败 |

### 3.2 内部错误分布详情

#### Record 函数 (event.cc:404)

```cpp
Line 422: COND_RETURN_ERROR_MSG_INNER - 任务分配失败
  "Failed to alloc task when event record, stream_id=%d."

Line 428: ERROR_GOTO_MSG_INNER - Event ID分配失败
  "Event id alloc error, deviceId=%u, tsId=%u, retCode=%#x!"

Line 441: ERROR_GOTO_MSG_INNER - Record任务初始化失败
  "Failed to init record task, retCode=%#x."

Line 445: ERROR_GOTO_MSG_INNER - Timeline buffer获取失败
  "Get timeline buffer failed, retCode=%#x."

Line 453: ERROR_GOTO_MSG_INNER - Record任务提交失败
  "Failed to submit record task, retCode=%#x."
```

#### Wait 函数 (event.cc:515)

```cpp
Line 544: COND_PROC_RETURN_ERROR_MSG_INNER - 任务分配失败
  "task alloc fail err:%#x"

Line 553: ERROR_GOTO_MSG_INNER - Wait任务提交失败
  "Failed to submit wait task, retCode=%#x."
```

#### 其他函数

```cpp
Line 591: ERROR_GOTO_MSG_INNER - Reset任务提交失败
Line 685: COND_RETURN_ERROR_MSG_INNER - Stream查询失败
Line 732: COND_RETURN_ERROR_MSG_INNER - Stream查询失败
Line 842: COND_RETURN_ERROR_MSG_INNER - 任务分配失败
Line 846: ERROR_GOTO_MSG_INNER - Record任务初始化失败
Line 851: ERROR_GOTO_MSG_INNER - Record任务提交失败
Line 911: COND_RETURN_ERROR_MSG_INNER - Notifier创建失败
Line 1015: COND_RETURN_ERROR_MSG_INNER - Query失败
```

### 3.3 内部错误性质分析

**❌ 内部错误不应该上报结构化错误**

**理由**：

1. **内部资源分配失败**：
   - Event ID分配失败 (Line 428)
   - 任务分配失败 (Line 422, 544, 842)
   - 这些是 Runtime 内部资源管理问题，不应由用户感知

2. **任务提交失败**：
   - Record任务提交失败 (Line 453)
   - Wait任务提交失败 (Line 553)
   - Reset任务提交失败 (Line 591)
   - 这些是驱动层返回的错误，Runtime 已通过日志记录

3. **内部对象查询失败**：
   - Stream查询失败 (Line 685, 732)
   - Notifier创建失败 (Line 911)
   - 这些是内部逻辑错误，不应暴露给用户

### 3.4 内部错误处理方式

**当前处理**：
- 使用 `ERROR_GOTO_MSG_INNER` / `ERROR_RETURN_MSG_INNER` / `COND_RETURN_ERROR_MSG_INNER`
- 仅记录日志，不上报结构化错误
- 返回通用错误码（如 `RT_ERROR_INVALID_VALUE`）

**正确性**：
✅ 当前处理方式正确，内部错误不应上报结构化错误

## 四、参数传递链分析

### 4.1 Stream 参数来源

```
用户调用: aclrtStreamWaitEvent(aclrtStream stream, aclrtEvent event)
  ↓ stream 参数来自用户
    ↓ rtStreamWaitEvent(rtStream_t stm, rtEvent_t evt)
      ↓ RT_VALIDATE_AND_UNWRAP_OBJECT(stm, Stream, exeStream)
        ↓ exeStream (解包后的 Stream*)
          ↓ ApiImpl::StreamWaitEvent(Stream * const stm, ...)
            ↓ curStm = stm (如果为NULL，使用 default stream)
              ↓ Stream::WaitEvent(Event * const evt, ...)
                ↓ this (当前 Stream 对象)
                  ↓ Event::Wait(Stream * const stm, ...)
                    ↓ stm 参数来自用户调用链
```

**结论**: 
- ✅ Stream 参数来自用户调用 `aclrtStreamWaitEvent`
- ✅ 如果用户传入 NULL，使用当前 context 的 default stream
- ✅ 参数验证在 API 层完成 (`RT_VALIDATE_AND_UNWRAP_OBJECT`)

### 4.2 Event 参数来源

```
用户调用: aclrtStreamWaitEvent(aclrtStream stream, aclrtEvent event)
  ↓ event 参数来自用户
    ↓ rtStreamWaitEvent(rtStream_t stm, rtEvent_t evt)
      ↓ RT_VALIDATE_AND_UNWRAP_OBJECT(evt, Event, waitEvent)
        ↓ waitEvent (解包后的 Event*)
          ↓ ApiImpl::StreamWaitEvent(Stream * const stm, Event * const evt, ...)
            ↓ evt (用户传入的 Event*)
              ↓ Stream::WaitEvent(Event * const evt, ...)
                ↓ evt 参数传递
                  ↓ Event::Wait(Stream * const stm, const uint32_t timeout)
                    ↓ this (当前 Event 对象)
                      ↓ Line 528: !HasRecord() 检查当前 event 是否被 record
```

**结论**:
- ✅ Event 参数来自用户调用 `aclrtStreamWaitEvent`
- ✅ 参数验证在 API 层完成 (`RT_VALIDATE_AND_UNWRAP_OBJECT`)
- ✅ Line 528 检查的是用户传入的 event 对象的状态

## 五、Record 函数调用时机分析

### 5.1 Record 函数调用链

```
用户调用: aclrtRecordEvent(aclrtEvent event, aclrtStream stream)
  ↓ event 参数和 stream 参数都来自用户
    ↓ rtEventRecord(rtEvent_t evt, rtStream_t stm)
      ↓ ApiImpl::EventRecord(Event * const evt, Stream * const stm)
        ↓ evt->Record(curStm, true)
          ↓ Event::Record(Stream * const stm, const bool isApiCall)
            ↓ Line 406: NULL_PTR_RETURN_MSG(stm, RT_ERROR_STREAM_NULL)
            ↓ Line 418: SetRecord(true) - 设置 hasRecord_ 标志
            ↓ Line 453: 提交 record task
```

### 5.2 Record 与 Wait 的依赖关系

**标准使用流程**：

```cpp
// 1. 创建 event
aclrtEvent event;
aclrtCreateEvent(&event);

// 2. 在 stream1 上 record event
aclrtRecordEvent(event, stream1);  // ← 调用 Event::Record，设置 hasRecord_=true

// 3. 在 stream2 上 wait event
aclrtStreamWaitEvent(stream2, event);  // ← 调用 Event::Wait，检查 hasRecord_
```

**错误使用流程**：

```cpp
// 1. 创建 event
aclrtEvent event;
aclrtCreateEvent(&event);

// 2. 直接在 stream 上 wait，未先 record
aclrtStreamWaitEvent(stream, event);  // ← 错误！Line 529 触发 EE1018
```

### 5.3 是否应该在 Wait 前强制 Record？

**❌ 不应该自动 Record**

**理由**：

1. **语义错误**：Event 的语义是建立流间依赖关系，Wait 前未 Record 说明用户意图不明确
2. **资源浪费**：自动 Record 会创建不必要的 event ID 和任务
3. **错误掩盖**：自动处理会掩盖用户的错误使用，导致后续难以调试
4. **标准实现**：CUDA、OpenCL 等 Runtime 都要求显式 Record，不自动处理

**✅ 当前处理正确**：
- Line 529 明确上报 EE1018 错误
- 返回 `RT_ERROR_INVALID_VALUE`
- 指导用户正确使用 API

## 六、调用链上游错误上报分析

### 6.1 API 层错误上报

**rtStreamWaitEvent (api_c_stream.cc:120)**：

```cpp
Line 123: RT_VALIDATE_AND_UNWRAP_OBJECT(stm, Stream, exeStream)
  ↓ 如果失败，调用 RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1004, "stm")
  ↓ 上报结构化错误 EE1004: 参数为 NULL 或无效

Line 124: RT_VALIDATE_AND_UNWRAP_OBJECT(evt, Event, waitEvent)
  ↓ 如果失败，调用 RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1004, "evt")
  ↓ 上报结构化错误 EE1004: 参数为 NULL 或无效

Line 140: ERROR_RETURN_WITH_EXT_ERRCODE(ret)
  ↓ 处理返回的错误码，转换为 ACL 错误码
```

### 6.2 ApiImpl 层错误上报

**ApiImpl::StreamWaitEvent (api_impl.cc:1469)**：

```cpp
Line 1473: CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL)
  ↓ 检查 context 是否有效，如果失败返回 RT_ERROR_CONTEXT_NULL

Line 1478: NULL_STREAM_PTR_RETURN_MSG(curStm)
  ↓ 如果 default stream 为 NULL，记录日志并返回错误

Line 1485: COND_RETURN_AND_MSG_INVALID_CONTEXT(...)
  ↓ 如果 stream context 不匹配，上报错误

Line 1489-1496: 多个错误检查
  ↓ 使用 COND_RETURN_AND_MSG_OUTER 上报结构化错误
  ↓ 包括 EE1011 (stream flag不支持)、EE1017 (默认stream不能用于Graph)

Line 1527: ERROR_RETURN(error, "Stream wait event failed.")
  ↓ 记录日志并返回错误
```

### 6.3 错误上报层级总结

| 层级 | 错误类型 | 上报方式 | 错误码 |
|------|---------|---------|-------|
| API 层 (api_c_stream.cc) | 参数验证失败 | RT_LOG_OUTER_MSG_WITH_FUNC | EE1004 (参数无效) |
| ApiImpl 层 (api_impl.cc) | Context验证失败 | 日志记录 | RT_ERROR_CONTEXT_NULL |
| ApiImpl 层 | Stream flag不支持 | RT_LOG_OUTER_MSG_WITH_FUNC | EE1011 |
| ApiImpl 层 | 默认stream用于Graph | RT_LOG_OUTER_MSG_WITH_FUNC | EE1017 |
| Event 层 (event.cc) | Wait前未Record | RT_LOG_OUTER_MSG_WITH_FUNC | EE1018 |
| Event 层 | 内部错误 | ERROR_GOTO_MSG_INNER | 仅日志 |

## 七、关键问题回答

### 7.1 Wait 函数的 stream/event 参数来自哪里？

**答案**：

✅ **Stream 参数**：来自用户调用 `aclrtStreamWaitEvent(stream, event)` 的第一个参数
- 如果用户传入 NULL，则使用当前 context 的 default stream (api_impl.cc:1476)
- 经过 API 层验证 (`RT_VALIDATE_AND_UNWRAP_OBJECT`)
- 最终传递到 `Event::Wait(Stream * const stm, timeout)` 的 `stm` 参数

✅ **Event 参数**：来自用户调用 `aclrtStreamWaitEvent(stream, event)` 的第二个参数
- 经过 API 层验证 (`RT_VALIDATE_AND_UNWRAP_OBJECT`)
- 最终传递到 `Stream::WaitEvent(evt, timeout)`，再调用 `evt->Wait(this, timeout)`
- Event::Wait 中检查的是用户传入的 event 对象的 `hasRecord_` 状态

### 7.2 Record 函数是否应该在此之前调用？

**答案**：

✅ **是的，Record 应该在 Wait 之前调用**

**标准使用模式**：
```cpp
aclrtRecordEvent(event, stream1);  // 先 Record
aclrtStreamWaitEvent(stream2, event);  // 后 Wait
```

**理由**：
1. Event 的语义是建立流间依赖关系：Record 标记 event，Wait 等待 event
2. 未 Record 的 event 没有"标记"，Wait 无法建立依赖关系
3. Line 529 的 EE1018 错误正是为了捕获这种错误使用

### 7.3 是否存在调用链上游的错误上报？

**答案**：

✅ **是的，存在调用链上游的错误上报**

**上游错误上报点**：

1. **API 层 (api_c_stream.cc:123-124)**：
   - 参数验证失败，上报 EE1004
   - 使用 `RT_VALIDATE_AND_UNWRAP_OBJECT` 自动上报

2. **ApiImpl 层 (api_impl.cc:1489-1496)**：
   - Stream flag 不支持，上报 EE1011
   - 默认 stream 用于 Graph，上报 EE1017
   - Event flag 不支持，上报 EE1011

3. **Event 层 (event.cc:529)**：
   - Wait 前未 Record，上报 EE1018

**错误上报层级清晰**：
- API 层：参数验证错误
- ApiImpl 层：Context 和 flag 验证错误
- Event 层：使用逻辑错误

## 八、总结与建议

### 8.1 核心发现

1. ✅ **EE1018 是正确的用户错误上报**
   - Wait 前未 Record 是用户使用错误
   - 使用结构化错误上报，符合规范
   - 参数来自用户调用链，验证完整

2. ✅ **内部错误不上报结构化错误**
   - 15处内部错误仅记录日志
   - 包括资源分配、任务提交等内部失败
   - 不暴露给用户，符合错误隔离原则

3. ✅ **调用链错误上报完整**
   - API 层验证参数有效性
   - ApiImpl 层验证 Context 和 flag
   - Event 层验证使用逻辑

### 8.2 设计评价

**优秀设计点**：
1. 参数验证分层清晰：API层验证基本有效性，ApiImpl层验证上下文和配置，Event层验证使用逻辑
2. 错误上报分层合理：用户错误上报结构化错误码，内部错误仅记录日志
3. 错误消息准确：EE1018 明确指出错误原因和解决方法

**潜在改进**：
1. 可以在文档中更明确说明 Record-Wait 的正确使用流程
2. 可以在 Event 创建时提供使用提示
3. 可以在 Event::Wait 中增加更多 debug 信息，帮助用户定位问题

### 8.3 最终结论

**Line 529 (EE1018)**：
- ✅ 正确识别了用户错误
- ✅ 正确上报了结构化错误
- ✅ 参数来自用户调用链
- ✅ 不应该自动 Record，应该要求用户显式调用

**内部错误**：
- ✅ 不上报结构化错误，仅记录日志
- ✅ 处理方式符合内部错误隔离原则
- ✅ 内部错误不应由用户感知

**调用链上游**：
- ✅ 存在完整的错误上报机制
- ✅ 分层验证和错误上报
- ✅ 参数传递链清晰可追溯

---

**报告生成时间**: 2026-05-08  
**分析文件**: D:\runtime\src\runtime\core\src\event\event.cc  
**关键行号**: Line 529 (EE1018)  
**内部错误数量**: 15处