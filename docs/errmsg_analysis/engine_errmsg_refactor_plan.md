# Engine目录ERRMsg整改计划

## 整改概述

基于SKILLS_ERRMSG_REFACTOR.md和engine_errmsg_analysis.md，对src/runtime/core/src/engine目录下的61个错误上报点进行系统性整改。

## 整改策略

### 1. 错误码映射策略

#### RT_ERROR_* 到 EE错误码映射

| RT_ERROR_* | EE错误码 | 错误类型 | 整改说明 |
|------------|-----------|---------|---------|
| RT_ERROR_ENGINE_THREAD | EE9100 | 内部错误 | 线程管理错误 |
| RT_ERROR_MEMORY_ALLOCATION | EE9000 | 内部错误 | 内存分配失败 |
| RT_ERROR_DRV_ERR | EE9300 | 内部错误 | 驱动错误 |
| RT_ERROR_DRV_NULL | EE9310 | 内部错误 | 驱动未找到 |
| RT_ERROR_DRV_MALLOC_FAIL | EE9500 | 内部错误 | 共享内存分配失败 |
| RT_ERROR_DRV_PTRNULL | EE9510 | 内部错误 | 共空指针错误 |
| RT_ERROR_INVALID_VALUE | EE1000 | 用户错误 | 参数值无效 |

#### 新增EE错误码定义

| EE错误码 | 错误名称 | 错误类型 | 整改说明 |
|----------|----------|---------|---------|
| EE9200 | ENGINE_TASK_QUERY_FAILED | 内部错误 | 任务查询失败 |
| EE9201 | ENGINE_STREAM_QUERY_FAILED | 内部错误 | 流查询失败 |
| EE9202 | ENGINE_SQ_OPERATION_FAILED | 内部错误 | SQ操作失败 |
| EE9203 | ENGINE_TASK_SEND_FAILED | 内部错误 | 任务发送失败 |
| EE9204 | ENGINE_HEARTBEAT_LOST | 内部错误 | 设备心跳丢失 |
| EE9205 | ENGINE_TASK_RECYCLE_FAILED | 内部错误 | 任务回收失败 |
| EE9206 | ENGINE_ENABLE_SQ_FAILED | 内部错误 | 启用SQ失败 |
| EE9207 | ENGINE_ABORT_STATUS | 内部错误 | 流中止状态 |
| EE9208 | ENGINE_GET_SQ_ENABLE_FAILED | 内部错误 | 获取SQ启用状态失败 |
| EE9209 | ENGINE_DEVICE_LOST_HEARTBEAT | 内部错误 | 设备丢失心跳 |
| EE9210 | ENGINE_PACKAGE_REBUILDER_ERROR | 内部错误 | 包重建错误 |
| EE9211 | ENGINE_SHM_CQ_ALLOCATE_FAILED | 内部错误 | 共享内存CQ分配失败 |
| EE9212 | ENGINE_ALLOC_LOGIC_CQ_FAILED | 内部错误 | 分配逻辑CQ失败 |
| EE9213 | ENGINE_GET_MANAGE_FAILED | 内部错误 | 获取管理失败 |
| EE9214 | ENGINE_PUSH_TASK_FAILED | 内部错误 | 推送任务失败 |
| EE9215 | ENGINE_AICPU_MODEL_ERROR | 内部错误 | AICPU模型错误 |
| EE9216 | ENGINE_TASK_FACTORY_NULL | 内部错误 | 任务工厂为空 |

### 2. 错误消息模板优化

#### 用户错误消息模板（EE0000-EE8999）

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

#### 内部错误消息模板（EE9000-EE9999）

```json
{
  "errClass": "Engine Internal Errors",
  "errTitle": "Memory_Allocation_Failed",
  "ErrCode": "EE9000",
  "ErrMessage": "Internal error occurred in engine module. Function: %s, Error: %s.",
  "Arglist": "function, error",
  "suggestion": {
    "Possible Cause": "System memory exhausted or internal logic error.",
    "Solution": "1. Check system memory usage. 2. Check system logs for detailed error information. 3. Contact technical support with error code and logs."
  }
}
```

## 整改实施步骤

### 阶段一：错误码定义（Week 1）

#### 1.1 创建错误码映射头文件

**文件**: `src/runtime/core/src/engine/engine_error_code_mapping.h`

```cpp
#ifndef ENGINE_ERROR_CODE_MAPPING_H
#define ENGINE_ERROR_CODE_MAPPING_H

#include "base.hpp"

namespace cce {
namespace runtime {
namespace engine {

// 错误码映射：RT_ERROR_* -> EE错误码
static inline const char_t* MapEngineErrorCode(rtError_t rtError) {
    switch (rtError) {
        case RT_ERROR_ENGINE_THREAD:
            return "EE9100";  // 线程管理错误
        case RT_ERROR_MEMORY_ALLOCATION:
            return "EE9000";  // 内存分配失败
        case RT_ERROR_DRV_ERR:
            return "EE9300";  // 驱动错误
        case RT_ERROR_DRV_NULL:
            return "EE9310";  // 驱动未找到
        case RT_ERROR_DRV_MALLOC_FAIL:
            return "EE9500";  // 共享内存分配失败
        case RT_ERROR_DRV_PTRNULL:
            return "EE9510";  // 空指针错误
        case RT_ERROR_INVALID_VALUE:
            return "EE1000";  // 参数值无效
        default:
            return "EE9999";  // 未知内部错误
    }
}

// 引擎内部错误码定义
enum EngineErrorCode {
    ENGINE_TASK_QUERY_FAILED = 9200,      // 任务查询失败
    ENGINE_STREAM_QUERY_FAILED = 9201,     // 流查询失败
    ENGINE_SQ_OPERATION_FAILED = 9202,     // SQ操作失败
    ENGINE_TASK_SEND_FAILED = 9203,        // 任务发送失败
    ENGINE_HEARTBEAT_LOST = 9204,         // 设备心跳丢失
    ENGINE_TASK_RECYCLE_FAILED = 9205,     // 任务回收失败
    ENGINE_ENABLE_SQ_FAILED = 9206,        // 启用SQ失败
    ENGINE_ABORT_STATUS = 9207,             // 流中止状态
    ENGINE_GET_SQ_ENABLE_FAILED = 9208,    // 获取SQ启用状态失败
    ENGINE_DEVICE_LOST_HEARTBEAT = 9209,   // 设备丢失心跳
    ENGINE_PACKAGE_REBUILDER_ERROR = 9210,  // 包重建错误
    ENGINE_SHM_CQ_ALLOCATE_FAILED = 9211,   // 共享内存CQ分配失败
    ENGINE_ALLOC_LOGIC_CQ_FAILED = 9212,    // 分配逻辑CQ失败
    ENGINE_GET_MANAGE_FAILED = 9213,        // 获取管理失败
    ENGINE_PUSH_TASK_FAILED = 9214,         // 推送任务失败
    ENGINE_AICPU_MODEL_ERROR = 9215,        // AICPU模型错误
    ENGINE_TASK_FACTORY_NULL = 9216          // 任务工厂为空
};

} // namespace engine
} // namespace runtime
} // namespace cce

#endif // ENGINE_ERROR_CODE_MAPPING_H
```

#### 1.2 更新error_code.json

需要在error_code.json中添加以下错误码定义：

```json
[
  {
    "errClass": "Engine Internal Errors",
    "errTitle": "Memory_Allocation_Failed",
    "ErrCode": "EE9000",
    "ErrMessage": "Internal error occurred in engine module. Function: %s, Error: %s.",
    "Arglist": "function, error",
    "suggestion": {
      "Possible Cause": "System memory exhausted or internal logic error.",
      "Solution": "1. Check system memory usage. 2. Check system logs for detailed error information. 3. Contact technical support with error code and logs."
    }
  },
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
  },
  {
    "errClass": "Engine Internal Errors",
    "errTitle": "Thread_Management_Error",
    "ErrCode": "EE9100",
    "ErrMessage": "Internal error occurred in engine thread management. Function: %s, Error: %s.",
    "Arglist": "function, error",
    "suggestion": {
      "Possible Cause": "Thread creation or management failed.",
      "Solution": "1. Check system thread limits. 2. Check system logs for detailed error information. 3. Contact technical support with error code and logs."
    }
  },
  {
    "errClass": "Engine Internal Errors",
    "errTitle": "Task_Query_Failed",
    "ErrCode": "EE9200",
    "ErrMessage": "Internal error occurred in engine task query. Position: %s, Error code: %s.",
    "Arglist": "position, error_code",
    "suggestion": {
      "Possible Cause": "Task queue management error or invalid position.",
      "Solution": "1. Check system logs for detailed error information. 2. Contact technical support with error code and logs."
    }
  },
  {
    "errClass": "Engine Internal Errors",
    "errTitle": "Stream_Query_Failed",
    "ErrCode": "EE9201",
    "ErrMessage": "Internal error occurred in engine stream query. Stream ID: %s, Error code: %s.",
    "Arglist": "stream_id, error_code",
    "suggestion": {
      "Possible Cause": "Stream management error or invalid stream ID.",
      "Solution": "1. Check system logs for detailed error information. 2. Contact technical support with error code and logs."
    }
  },
  {
    "errClass": "Engine Internal Errors",
    "errTitle": "SQ_Operation_Failed",
    "ErrCode": "EE9202",
    "ErrMessage": "Internal error occurred in engine SQ operation. Stream ID: %s, SQ ID: %s, Device ID: %s, Error code: %s.",
    "Arglist": "stream_id, sq_id, device_id, error_code",
    "suggestion": {
      "Possible Cause": "SQ management error or hardware issue.",
      "Solution": "1. Check system logs for detailed error information. 2. Contact technical support with error code and logs."
    }
  },
  {
    "errClass": "Engine Internal Errors",
    "errTitle": "Device_Heartbeat_Lost",
    "ErrCode": "EE9204",
    "ErrMessage": "Internal error occurred in engine. Device heartbeat lost. Device ID: %s.",
    "Arglist": "device_id",
    "suggestion": {
      "Possible Cause": "Device communication failure or hardware issue.",
      "Solution": "1. Check device status. 2. Check network connections. 3. Contact technical support with error code and logs."
    }
  }
]
```

### 阶段二：代码整改（Week 2-3）

#### 2.1 stars_engine.cc整改

**整改前**:
```cpp
COND_RETURN_ERROR_MSG_INNER((monitorThread_ != nullptr), RT_ERROR_ENGINE_THREAD,
    "StarsEngine had been started.");
```

**整改后**:
```cpp
#include "engine_error_code_mapping.h"

COND_RETURN_AND_MSG_OUTER((monitorThread_ != nullptr), RT_ERROR_ENGINE_THREAD, 
    ErrorCode::EE9100, "StarsEngine had been started.");
```

**整改前**:
```cpp
COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error, 
    "Get task id by postion failed, pos=%#x.", pos);
```

**整改后**:
```cpp
COND_RETURN_AND_MSG_OUTER((error != RT_ERROR_NONE), error, 
    ErrorCode::EE9200, "Get task id by postion failed, pos=%#x.", pos);
```

#### 2.2 hwts_engine.cc整改

**整改前**:
```cpp
COND_RETURN_VOID(taskGenerator == nullptr, "task factory is nullptr.");
```

**整改后**:
```cpp
COND_RETURN_AND_MSG_OUTER((taskGenerator == nullptr), RT_ERROR_INVALID_VALUE,
    ErrorCode::EE9216, "task factory is nullptr.");
```

**整改前**:
```cpp
RT_LOG_INNER_MSG(RT_LOG_ERROR, "aicpu model retCode=%#x,[%s], task_id=%u, stream_id=%u, kernel_name=%s.",
    static_cast<uint32_t>(rtErrCode), retDes, exceptionInfo.taskid, exceptionInfo.streamid, kernelNameStr.c_str());
```

**整改后**:
```cpp
RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9215, 
    "aicpu model retCode=%#x,[%s], task_id=%u, stream_id=%u, kernel_name=%s.",
    static_cast<uint32_t>(rtErrCode), retDes, exceptionInfo.taskid, exceptionInfo.streamid, kernelNameStr.c_str());
```

#### 2.3 direct_hwts_engine.cc整改

**整改前**:
```cpp
COND_RETURN_ERROR_MSG_INNER((devDrv == nullptr), RT_ERROR_DRV_NULL, "Not found drv info.");
```

**整改后**:
```cpp
COND_RETURN_AND_MSG_OUTER((devDrv == nullptr), RT_ERROR_DRV_NULL,
    ErrorCode::EE9310, "Not found drv info.");
```

#### 2.4 async_hwts_engine.cc整改

**整改前**:
```cpp
COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM, scheduler_ == nullptr, RT_ERROR_MEMORY_ALLOCATION,
    "Init engine failed, new FifoScheduler failed.");
```

**整改后**:
```cpp
COND_RETURN_AND_MSG_OUTER((scheduler_ == nullptr), RT_ERROR_MEMORY_ALLOCATION,
    ErrorCode::EE9000, "Init engine failed, new FifoScheduler failed.");
```

#### 2.5 package_rebuilder.cc整改

**整改前**:
```cpp
RT_LOG_INNER_MSG(RT_LOG_ERROR, "Report missing SOP/EOP flag, "
    "SOP=%hu,MOP=%hu,EOP=%hu,packType=%hu,stream_id=%hu,task_id=%hu,"
    "payLoad=0x%x,sq_id=%hu,phase=%hu,sq_head=%hu", ...);
```

**整改后**:
```cpp
RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9210, 
    "Report missing SOP/EOP flag, "
    "SOP=%hu,MOP=%hu,EOP=%hu,packType=%hu,stream_id=%hu,task_id=%hu,"
    "payLoad=0x%x,sq_id=%hu,phase=%hu,sq_head=%hu", ...);
```

#### 2.6 shm_cq.cc整改

**整改前**:
```cpp
COND_RETURN_ERROR_MSG_INNER(streamShmTaskId_ == nullptr, RT_ERROR_DRV_MALLOC_FAIL, "Malloc failed!");
```

**整改后**:
```cpp
COND_RETURN_AND_MSG_OUTER((streamShmTaskId_ == nullptr), RT_ERROR_DRV_MALLOC_FAIL,
    ErrorCode::EE9500, "Malloc failed!");
```

**整改前**:
```cpp
COND_RETURN_ERROR_MSG_INNER(streamId >= RT_MAX_STREAM_ID, RT_ERROR_INVALID_VALUE,
    "Query cq shm failed, stream id is too large, stream_id=%u", streamId);
```

**整改后**:
```cpp
COND_RETURN_AND_MSG_OUTER_WITH_PARAM((streamId >= RT_MAX_STREAM_ID), RT_ERROR_INVALID_VALUE,
    streamId, "not exceed RT_MAX_STREAM_ID");
```

### 阶段三：测试验证（Week 4）

#### 3.1 单元测试

为每个整改的错误码创建单元测试：

```cpp
TEST(EngineErrorCodeMappingTest, MapEngineErrorCode) {
    EXPECT_STREQ("EE9000", MapEngineErrorCode(RT_ERROR_MEMORY_ALLOCATION));
    EXPECT_STREQ("EE9100", MapEngineErrorCode(RT_ERROR_ENGINE_THREAD));
    EXPECT_STREQ("EE9300", MapEngineErrorCode(RT_ERROR_DRV_ERR));
    EXPECT_STREQ("EE9310", MapEngineErrorCode(RT_ERROR_DRV_NULL));
    EXPECT_STREQ("EE9500", MapEngineErrorCode(RT_ERROR_DRV_MALLOC_FAIL));
    EXPECT_STREQ("EE9510", MapEngineErrorCode(RT_ERROR_DRV_PTRNULL));
    EXPECT_STREQ("EE1000", MapEngineErrorCode(RT_ERROR_INVALID_VALUE));
}
```

#### 3.2 集成测试

测试错误信息在模块间的传递和格式化：

```cpp
TEST(EngineErrorMessageTest, ErrorMessageFormatting) {
    // 测试错误消息格式化
    // 测试错误码映射
    // 测试错误信息获取
}
```

### 阶段四：文档更新（Week 5）

#### 4.1 更新错误码文档

更新`docs/error_codes.md`，添加新的EE错误码定义。

#### 4.2 更新整改报告

更新`docs/errmsg_analysis/engine_errmsg_analysis.md`，记录整改结果。

## 整改检查清单

### 错误码定义
- [ ] 创建了engine_error_code_mapping.h
- [ ] 更新了error_code.json
- [ ] 所有错误码在正确范围内
- [ ] 错误码唯一无重复

### 错误消息
- [ ] 消息模板清晰准确
- [ ] 参数占位符正确
- [ ] 提供了详细的suggestion
- [ ] 用户错误消息能够指导自闭环
- [ ] 内部错误消息包含足够的调试信息

### 代码实现
- [ ] 所有文件都包含了engine_error_code_mapping.h
- [ ] 使用了标准错误上报宏
- [ ] 宏使用符合优先级规范
- [ ] 错误参数传递正确

### 测试验证
- [ ] 单元测试覆盖
- [ ] 错误场景测试
- [ ] 消息格式验证
- [ ] 集成测试通过

## 整改时间估算

- **错误码定义**: 3-5天
- **错误消息模板创建**: 2-3天
- **代码整改**: 7-10天
- **测试验证**: 3-4天
- **文档更新**: 1-2天
- **总计**: 16-24天

## 风险和缓解措施

### 风险1：错误码冲突
**缓解措施**: 
- 使用grep搜索确认错误码唯一性
- 建立错误码分配登记表

### 风险2：向后兼容性
**缓解措施**:
- 保留RT_ERROR_*错误码的使用
- 建立RT_ERROR_*到EE错误码的映射
- 分阶段迁移，先测试后上线

### 风险3：性能影响
**缓解措施**:
- 性能测试对比整改前后
- 优化错误码映射函数性能
- 使用缓存机制

## 相关文档

- [SKILLS_ERRMSG_REFACTOR.md](../../SKILLS_ERRMSG_REFACTOR.md) - ERRMsg整改技能文档
- [engine_errmsg_analysis.md](./engine_errmsg_analysis.md) - Engine目录错误上报分析报告
- [error_code.json](../../src/dfx/error_manager/error_code.json) - 错误码定义文件

---

**计划制定时间**: 2026-04-02
**计划版本**: v1.0
**预计完成时间**: 2026-05-15
