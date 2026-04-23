# C++ API 封装整改接口文档

## 一、封装原则

参考 CUDA 的 C++ 封装设计：
1. **函数重载 + 默认语义** - API 更简洁，隐藏底层复杂接口
2. **类型安全** - 模板封装避免手动 cast，减少类型错误
3. **inline 雈成本抽象** - 性能无损
4. **封装复杂 API 组合** - 用户只记简单 API
5. **向后兼容 + 向前扩展** - 保持 C ABI 稳定

## 二、Event 相关接口整改

### 2.1 rtEventCreate 系列

| 原 C API | C++ 封装 API | 说明 |
|----------|--------------|------|
| `rtEventCreate(rtEvent_t *evt)` | `rtEventCreate(rtEvent_t *evt)` | 默认 flags 重载 |
| `rtEventCreateWithFlag(rtEvent_t *evt, uint32_t flag)` | `rtEventCreate(rtEvent_t *evt, uint32_t flag)` | 带参数重载 |
| `rtEventCreateExWithFlag(rtEvent_t *evt, uint32_t flag)` | `rtEventCreateEx(rtEvent_t *evt)` | 默认 flags 重载 |
| `rtEventCreateExWithFlag(rtEvent_t *evt, uint32_t flag)` | `rtEventCreateEx(rtEvent_t *evt, uint32_t flag)` | 带参数重载 |

### 2.2 rtEventSynchronize 系列

| 原 C API | C++ 封装 API | 说明 |
|----------|--------------|------|
| `rtEventSynchronize(rtEvent_t evt)` | `rtEventSynchronize(rtEvent_t evt)` | 无限等待重载 |
| `rtEventSynchronizeWithTimeout(rtEvent_t evt, int32_t timeout)` | `rtEventSynchronize(rtEvent_t evt, int32_t timeout)` | 带超时重载 |

### 2.3 rtEventDestroy 系列

| 原 C API | C++ 封装 API | 说明 |
|----------|--------------|------|
| `rtEventDestroy(rtEvent_t evt)` | `rtEventDestroy(rtEvent_t evt)` | 异步销毁 |
| `rtEventDestroySync(rtEvent_t evt)` | `rtEventDestroySync(rtEvent_t evt)` | 同步销毁 |

### 2.4 rtEventRecord 系列

| 原 C API | C++ 封装 API | 说明 |
|----------|--------------|------|
| `rtEventRecord(rtEvent_t evt, rtStream_t stm)` | `rtEventRecord(rtEvent_t evt, rtStream_t stm)` | 记录事件 |
| `rtEventReset(rtEvent_t evt, rtStream_t stm)` | `rtEventReset(rtEvent_t evt, rtStream_t stm)` | 重置事件 |

### 2.5 rtEventQuery 系列

| 原 C API | C++ 封装 API | 说明 |
|----------|--------------|------|
| `rtEventQuery(rtEvent_t evt)` | `rtEventQuery(rtEvent_t evt)` | 查询完成状态 |
| `rtEventQueryWaitStatus(rtEvent_t evt, rtEventWaitStatus_t *status)` | `rtEventQueryWaitStatus(rtEvent_t evt, rtEventWaitStatus_t *status)` | 查询等待状态 |
| `rtEventQueryStatus(rtEvent_t evt, rtEventStatus_t *status)` | `rtEventQueryStatus(rtEvent_t evt, rtEventStatus_t *status)` | 查询记录状态 |

### 2.6 其他 Event API

| 原 C API | C++ 封装 API | 说明 |
|----------|--------------|------|
| `rtGetEventID(rtEvent_t evt, uint32_t *evtId)` | `rtGetEventID(rtEvent_t evt, uint32_t *evtId)` | 获取事件 ID |
| `rtEventElapsedTime(float32_t *timeInterval, rtEvent_t startEvent, rtEvent_t endEvent)` | `rtEventElapsedTime(float32_t *timeInterval, rtEvent_t startEvent, rtEvent_t endEvent)` | 计算时间间隔 |
| `rtEventGetTimeStamp(uint64_t *timeStamp, rtEvent_t evt)` | `rtEventGetTimeStamp(uint64_t *timeStamp, rtEvent_t evt)` | 获取时间戳 |

## 三、Notify 相关接口整改

### 3.1 rtNotifyCreate 系列

| 原 C API | C++ 封装 API | 说明 |
|----------|--------------|------|
| `rtNotifyCreate(int32_t deviceId, rtNotify_t *notify)` | `rtNotifyCreate(int32_t deviceId, rtNotify_t *notify)` | 默认 flags 创建 |
| `rtNotifyCreateWithFlag(int32_t deviceId, rtNotify_t *notify, uint32_t flag)` | `rtNotifyCreate(int32_t deviceId, rtNotify_t *notify, uint32_t flag)` | 带参数重载 |

### 3.2 rtNotify 操作系列

| 原 C API | C++ 封装 API | 说明 |
|----------|--------------|------|
| `rtNotifyDestroy(rtNotify_t notify)` | `rtNotifyDestroy(rtNotify_t notify)` | 销毁 notify |
| `rtNotifyRecord(rtNotify_t notify, rtStream_t stm)` | `rtNotifyRecord(rtNotify_t notify, rtStream_t stm)` | 记录 notify |
| `rtNotifyReset(rtNotify_t notify)` | `rtNotifyReset(rtNotify_t notify)` | 重置 notify |
| `rtNotifyWait(rtNotify_t notify, rtStream_t stm)` | `rtNotifyWait(rtNotify_t notify, rtStream_t stm)` | 无限等待 |
| `rtNotifyWaitWithTimeOut(rtNotify_t notify, rtStream_t stm, uint32_t timeOut)` | `rtNotifyWait(rtNotify_t notify, rtStream_t stm, uint32_t timeOut)` | 带超时重载 |

## 四、示例代码

### 4.1 Event Create 封装示例

```cpp
static __inline__ __host__ rtError_t rtEventCreate(rtEvent_t *evt)
{
    return ::rtEventCreateWithFlag(evt, RT_EVENT_DEFAULT);
}

static __inline__ __host__ rtError_t rtEventCreate(rtEvent_t *evt, uint32_t flag)
{
    return ::rtEventCreateWithFlag(evt, flag);
}
```

### 4.2 Event Synchronize 封装示例

```cpp
static __inline__ __host__ rtError_t rtEventSynchronize(rtEvent_t evt)
{
    return ::rtEventSynchronizeWithTimeout(evt, -1);
}

static __inline__ __host__ rtError_t rtEventSynchronize(rtEvent_t evt, int32_t timeout)
{
    return ::rtEventSynchronizeWithTimeout(evt, timeout);
}
```

### 4.3 Notify Wait 封装示例

```cpp
static __inline__ __host__ rtError_t rtNotifyWait(rtNotify_t notify, rtStream_t stm)
{
    return ::rtNotifyWaitWithTimeOut(notify, stm, 0);
}

static __inline__ __host__ rtError_t rtNotifyWait(rtNotify_t notify, rtStream_t stm, uint32_t timeOut)
{
    return ::rtNotifyWaitWithTimeOut(notify, stm, timeOut);
}
```

## 五、实现文件

封装实现在 `pkg_inc/runtime/runtime/event_cxx.h` 文件中，通过 `#if defined(__cplusplus)` 条件编译，确保：
- C 代码继续使用原 API
- C++ 代码自动获得重载版本
- inline 函数零成本抽象
- ABI 完全兼容

## 六、注意事项

1. 所有封装函数使用 `static __inline__ __host__` 确保零成本抽象
2. 默认 flags 使用 `RT_EVENT_DEFAULT` 宏
3. 超时默认值 `-1` 表示无限等待
4. 保持与原 C API 的 ABI 兼容性
5. 新增文件不修改原有 C API 定义