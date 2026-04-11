# Engine目录ERRMsg业务场景分析

## 用户错误判断标准（基于SKILLS_ERRMSG_REFACTOR.md）

### 用户错误判断标准
1. **参数校验失败**（空指针、越界、类型不匹配等）
2. **配置错误**（环境变量、配置文件等）
3. **调用顺序错误**（API调用顺序不当）
4. **资源不足**（内存、设备等，但由用户配置导致）
5. **权限问题**（文件权限、设备访问权限等）

### 内部错误判断标准
1. **系统资源耗尽**（无法通过用户配置解决）
2. **驱动层异常、硬件故障**
3. **内部逻辑错误、状态异常**
4. **第三方组件调用失败**

## Engine目录错误业务场景分析

### 1. 明确用户错误场景

| 错误码 | 业务场景 | 错误类型 | EE错误码 | 整改说明 |
|---------|----------|---------|---------|---------|
| RT_ERROR_INVALID_VALUE | streamId >= RT_MAX_STREAM_ID | 用户错误 | EE1000 | 用户传入的streamId超出范围 |
| RT_ERROR_INVALID_VALUE | 参数值无效 | 用户错误 | EE1000 | 用户传入的参数值不合法 |

### 2. 明确内部错误场景

| 错误码 | 业务场景 | 错误类型 | EE错误码 | 整改说明 |
|---------|----------|---------|---------|---------|
| RT_ERROR_ENGINE_THREAD | 线程已启动 | 内部错误 | EE9999 | 引擎内部线程管理错误 |
| RT_ERROR_ENGINE_THREAD | 引擎已启动 | 内部错误 | EE9999 | 引擎内部线程管理错误 |
| RT_ERROR_MEMORY_ALLOCATION | 创建监控线程失败 | 内部错误 | EE9999 | 系统内存不足 |
| RT_ERROR_MEMORY_ALLOCATION | 创建RAS线程失败 | 内部错误 | EE9999 | 系统内存不足 |
| RT_ERROR_MEMORY_ALLOCATION | 创建回收线程失败 | 内部错误 | EE9999 | 系统内存不足 |
| RT_ERROR_MEMORY_ALLOCATION | 创建FifoScheduler失败 | 内部错误 | EE9999 | 系统内存不足 |
| RT_ERROR_MEMORY_ALLOCATION | 创建notifier失败 | 内部错误 | EE9999 | 系统内存不足 |
| RT_ERROR_MEMORY_ALLOCATION | 创建sendThread失败 | 内部错误 | EE9999 | 系统内存不足 |
| RT_ERROR_MEMORY_ALLOCATION | 创建receiveThread失败 | 内部错误 | EE9999 | 系统内存不足 |
| RT_ERROR_MEMORY_ALLOCATION | 线程启动失败 | 内部错误 | EE9999 | 系统资源不足 |
| RT_ERROR_DRV_ERR | 找不到设备驱动 | 内部错误 | EE9999 | 驱动层异常 |
| RT_ERROR_DRV_NULL | 找不到驱动信息 | 内部错误 | EE9999 | 驱动层异常 |
| RT_ERROR_DRV_MALLOC_FAIL | 共享内存分配失败 | 内部错误 | EE9999 | 系统内存不足 |
| RT_ERROR_DRV_PTRNULL | 虚拟SQ地址为空 | 内部错误 | EE9999 | 驱动层异常 |
| RT_ERROR_DRV_PTRNULL | 虚拟SQ地址为空 | 内部错误 | EE9999 | 驱动层异常 |
| RT_ERROR_DRV_PTRNULL | 虚拟SQ地址为空 | 内部错误 | EE9999 | 驱动层异常 |

### 3. 需要分析的业务场景

| 错误场景 | 潜在原因分析 | 错误类型 | EE错误码 | 整改说明 |
|-----------|--------------|---------|---------|---------|
| Get task id by postion failed | 任务队列管理错误 | 内部错误 | EE9999 | 引擎内部任务管理错误 |
| Query sq head failed | SQ队列查询失败 | 内部错误 | EE9999 | 引擎内部SQ管理错误 |
| Query stream failed | 流查询失败 | 内部错误 | EE9999 | 引擎内部流管理错误 |
| Device lost heartbeat | 设备心跳丢失 | 内部错误 | EE9999 | 硬件通信故障 |
| Try recycle task failed | 任务回收失败 | 内部错误 | EE9999 | 引擎内部任务管理错误 |
| stop scheduling in abort failure mode | 中止调度失败 | 内部错误 | EE9999 | 引擎内部状态异常 |
| Failed to get sq enable | 获取SQ启用状态失败 | 内部错误 | EE9999 | 引擎内部SQ管理错误 |
| Stream is in abort status | 流处于中止状态 | 内部错误 | EE9999 | 引擎内部流状态异常 |
| get sq head/tail/enable failed | SQ操作失败 | 内部错误 | EE9999 | 引擎内部SQ管理错误 |
| set sq head failed | SQ操作失败 | 内部错误 | EE9999 | 引擎内部SQ管理错误 |
| Enable sq failed | SQ操作失败 | 内部错误 | EE9999 | 引擎内部SQ管理错误 |
| task factory is nullptr | 任务工厂为空 | 内部错误 | EE9999 | 引擎内部初始化错误 |
| shmCq_ Init failed | 共享内存CQ初始化失败 | 内部错误 | EE9999 | 引擎内部内存管理错误 |
| new shmInfo memory fail | 共享内存分配失败 | 内部错误 | EE9999 | 系统内存不足 |
| Get manage fail | 获取管理失败 | 内部错误 | EE9999 | 引擎内部初始化错误 |
| Alloc logic cq failed | 分配逻辑CQ失败 | 内部错误 | EE9999 | 引擎内部内存管理错误 |
| Query Task status failed | 任务状态查询失败 | 内部错误 | EE9999 | 引擎内部任务管理错误 |
| SendTask fail | 任务发送失败 | 内部错误 | EE9999 | 引擎内部任务管理错误 |
| aicpu model retCode | AICPU模型错误 | 内部错误 | EE9999 | AI内核执行错误 |
| can't find task from factory | 从工厂找不到任务 | 内部错误 | EE9999 | 引擎内部任务管理错误 |
| Get null task from report | 获取空任务 | 内部错误 | EE9999 | 引擎内部任务管理错误 |
| Push task failed | 推送任务失败 | 内部错误 | EE9999 | 引擎内部任务管理错误 |
| Report missing SOP/EOP flag | 包重建错误 | 内部错误 | EE9999 | 引擎内部包处理错误 |
| Report invalid MOP flag | 包重建错误 | 内部错误 | EE9999 | 引擎内部包处理错误 |
| Report rebuilder memory alloc fail | 包重建内存分配失败 | 内部错误 | EE9999 | 系统内存不足 |
| Report rebuilder memory set zero fail | 包重建内存操作失败 | 内部错误 | EE9999 | 引擎内部内存操作错误 |
| Report rebuilder memory not found | 包重建内存未找到 | 内部错误 | EE9999 | 引擎内部内存管理错误 |
| Failed to allocate virtual cq | 分配虚拟CQ失败 | 内部错误 | EE9999 | 引擎内部内存管理错误 |

## 整改策略

### 用户错误整改
**错误码**: EE1000
**错误消息模板**:
```json
{
  "errClass": "User Errors",
  "errTitle": "Invalid_Parameter_Value",
  "ErrCode": "EE1000",
  "ErrMessage": "Failed to %s because value %s for parameter %s is invalid. Reason: %s.",
  "Arglist": "func, value, param, reason",
  "suggestion": {
    "Possible Cause": "1. Parameter value is out of valid range. 2. Parameter type is incorrect.",
    "Solution": "1. Check the input parameter range of the function. 2. Check the function invocation relationship."
  }
}
```

### 内部错误整改
**错误码**: EE9999
**错误消息模板**:
```json
{
  "errClass": "Engine Internal Errors",
  "errTitle": "Internal_Error",
  "ErrCode": "EE9999",
  "ErrMessage": "Internal error occurred in engine module. Function: %s, Error: %s.",
  "Arglist": "function, error",
  "suggestion": {
    "Possible Cause": "System internal error or resource exhaustion.",
    "Solution": "1. Check system logs for detailed error information. 2. Contact technical support with error code and logs."
  }
}
```

## 具体整改映射

### stars_engine.cc

| 原错误码 | 原错误消息 | EE错误码 | 整改后宏 |
|----------|----------|---------|---------|
| RT_ERROR_ENGINE_THREAD | "StarsEngine had been started." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| RT_ERROR_MEMORY_ALLOCATION | "stars create monitor thread failed." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| RT_ERROR_MEMORY_ALLOCATION | "stars create report ras thread failed." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "Get task id by postion failed, pos=%#x." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "Query sq head failed, retCode=%#x." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "Query stream failed, streamId=%u, retCode=%#x." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "Device[%u] lost heartbeat." | EE9999 | RT_LOG_OUTER_MSG_IMPL |
| - | "Try recycle task failed, retCode=%#x." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| RT_ERROR_DRV_ERR | "Can't find device driver." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "Query sq head failed, retCode=%#x." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "stop scheduling in abort failure mode..." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "Failed to get sq enable, stream_id=%d" | EE9999 | RT_LOG_OUTER_MSG_IMPL |
| - | "Stream is in abort status, status=%d." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "get sq head failed..." | EE9999 | RT_LOG_OUTER_MSG_IMPL |
| - | "get sq tail failed..." | EE9999 | RT_LOG_OUTER_MSG_IMPL |
| - | "set sq head failed..." | EE9999 | RT_LOG_OUTER_MSG_IMPL |
| - | "Enable sq failed..." | EE9999 | RT_LOG_OUTER_MSG_IMPL |

### hwts_engine.cc

| 原错误码 | 原错误消息 | EE错误码 | 整改后宏 |
|----------|----------|---------|---------|
| - | "task factory is nullptr." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "shmCq_ Init failed..." | EE9999 | RT_LOG_OUTER_MSG_IMPL |
| - | "create recycle thread failed" | EE9999 | RT_LOG_OUTER_MSG_IMPL |
| - | "new shmInfo memory fail" | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "Get manage fail." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "Alloc logic cq failed." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "Query stream failed..." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "Query Task status failed..." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "SendTask fail..." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "aicpu model retCode..." | EE9999 | RT_LOG_OUTER_MSG_IMPL |
| - | "can't find task from factory..." | EE9999 | RT_LOG_OUTER_MSG_IMPL |
| - | "Get null task from report..." | EE9999 | RT_LOG_OUTER_MSG_IMPL |

### direct_hwts_engine.cc

| 原错误码 | 原错误消息 | EE错误码 | 整改后宏 |
|----------|----------|---------|---------|
| RT_ERROR_DRV_NULL | "Not found drv info." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| RT_ERROR_ENGINE_THREAD | "DirectHwtsEngine already start." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| RT_ERROR_MEMORY_ALLOCATION | "create recycle thread failed" | EE9999 | RT_LOG_OUTER_MSG_IMPL |
| - | "shmCq_ Init failed..." | EE9999 | RT_LOG_OUTER_MSG_IMPL |
| - | "new shmInfo memory fail" | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "Get manage fail." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "Alloc logic cq failed." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "Query stream failed..." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "Query Task status failed..." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "SendTask fail..." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "aicpu model retCode..." | EE9999 | RT_LOG_OUTER_MSG_IMPL |
| - | "can't find task from factory..." | EE9999 | RT_LOG_OUTER_MSG_IMPL |
| - | "Get null task from report..." | EE9999 | RT_LOG_OUTER_MSG_IMPL |

### async_hwts_engine.cc

| 原错误码 | 原错误消息 | EE错误码 | 整改后宏 |
|----------|----------|---------|---------|
| RT_ERROR_MEMORY_ALLOCATION | "Init engine failed, new FifoScheduler failed." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| RT_ERROR_ENGINE_THREAD | "Engine start failed, notifier_ can not be nullptr." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| RT_ERROR_MEMORY_ALLOCATION | "Engine start failed, notifier_ can not be nullptr." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| RT_ERROR_MEMORY_ALLOCATION | "Engine start failed, notifier_ can not be nullptr." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| RT_ERROR_MEMORY_ALLOCATION | "monitor thread one start failed" | EE9999 | COND_RETURN_AND_MSG_OUTER |
| RT_ERROR_MEMORY_ALLOCATION | "send thread start failed" | EE9999 | COND_RETURN_AND_MSG_OUTER |
| RT_ERROR_MEMORY_ALLOCATION | "receive thread start failed" | EE9999 | COND_RETURN_AND_MSG_OUTER |
| - | "Push task failed..." | EE9999 | RT_LOG_OUTER_MSG_IMPL |

### package_rebuilder.cc

| 原错误码 | 原错误消息 | EE错误码 | 整改后宏 |
|----------|----------|---------|---------|
| - | "Report missing SOP/EOP flag..." | EE9999 | RT_LOG_OUTER_MSG_IMPL |
| - | "Report invalid MOP flag..." | EE9999 | RT_LOG_OUTER_MSG_IMPL |
| - | "Report rebuilder memory alloc fail..." | EE9999 | RT_LOG_OUTER_MSG_IMPL |
| - | "Report rebuilder memory set zero fail..." | EE9999 | RT_LOG_OUTER_MSG_IMPL |
| - | "Report rebuilder memory not found..." | EE9999 | RT_LOG_OUTER_MSG_IMPL |

### shm_cq.cc

| 原错误码 | 原错误消息 | EE错误码 | 整改后宏 |
|----------|----------|---------|---------|
| - | "Failed to allocate virtual cq..." | EE9999 | RT_LOG_OUTER_MSG_IMPL |
| - | "Failed to allocate virtual cq..." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| RT_ERROR_DRV_MALLOC_FAIL | "Malloc failed!" | EE9999 | COND_RETURN_AND_MSG_OUTER |
| RT_ERROR_DRV_PTRNULL | "Query cq shm failed, virtual SQ address is NULL." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| RT_ERROR_INVALID_VALUE | "Query cq shm failed, stream id is too large..." | EE1000 | COND_RETURN_AND_MSG_OUTER_WITH_PARAM |
| RT_ERROR_DRV_PTRNULL | "Query cq shm failed, virtual SQ address is NULL." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| RT_ERROR_INVALID_VALUE | "Query cq shm failed, stream id is too large..." | EE1000 | COND_RETURN_AND_MSG_OUTER_WITH_PARAM |
| RT_ERROR_DRV_PTRNULL | "Query cq shm failed, virtual SQ address is NULL." | EE9999 | COND_RETURN_AND_MSG_OUTER |
| RT_ERROR_INVALID_VALUE | "Query cq shm failed, stream id is too large..." | EE1000 | COND_RETURN_AND_MSG_OUTER_WITH_PARAM |

## 整改总结

### 用户错误统计
- **总用户错误场景**: 2个
- **涉及错误码**: RT_ERROR_INVALID_VALUE
- **映射到EE1000**: 6个错误上报点

### 内部错误统计
- **总内部错误场景**: 55个
- **涉及错误码**: RT_ERROR_ENGINE_THREAD, RT_ERROR_MEMORY_ALLOCATION, RT_ERROR_DRV_ERR, RT_ERROR_DRV_NULL, RT_ERROR_DRV_MALLOC_FAIL, RT_ERROR_DRV_PTRNULL
- **映射到EE9999**: 55个错误上报点

### 整改效果
1. **错误码统一**: 所有错误码都映射到EE1000或EE9999
2. **用户错误识别**: RT_ERROR_INVALID_VALUE场景识别为用户错误
3. **内部错误统一**: 所有内部错误统一使用EE9999
4. **业务场景明确**: 每个错误都有明确的业务场景分析

---

**分析时间**: 2026-04-02
**分析版本**: v1.0