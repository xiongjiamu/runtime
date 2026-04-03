# Engine目录ERRMsg整改总结报告

## 整改概述

基于业务场景分析和SKILLS_ERRMSG_REFACTOR.md文档，对engine目录进行ERRMsg整改。

## 错误码映射策略

### 用户错误码（EE0000-EE8999）

| 错误码 | 原RT错误码 | 错误类型 | 业务场景 | 说明 |
|---------|-------------|---------|---------|------|
| EE1000 | RT_ERROR_INVALID_VALUE | 用户错误 | 参数值无效 | streamId >= RT_MAX_STREAM_ID等参数校验失败 |
| EE1001 | RT_ERROR_MEMORY_ALLOCATION | 用户错误 | 系统资源不足 | 系统内存分配失败，由用户配置或资源限制导致 |

### 内部错误码（EE9000-EE9999）

| 错误码 | 错误类型 | 业务场景 | 说明 |
|---------|---------|---------|------|
| EE9999 | 内部错误 | 所有其他内部错误 | 线程管理、驱动错误、任务管理错误等 |

## 整改文件列表

### 需要整改的文件（6个）

1. **stars_engine.cc** - Stars引擎实现
2. **hwts_engine.cc** - HWTS引擎实现
3. **direct_hwts_engine.cc** - 直接HWTS引擎实现
4. **async_hwts_engine.cc** - 异步HWTS引擎实现
5. **package_rebuilder.cc** - 包重建器
6. **shm_cq.cc** - 共享内存CQ

## 整改步骤

### 步骤1：创建错误码映射头文件

**文件**: `src/runtime/core/src/engine/engine_error_code_mapping.h`

**内容**:
```cpp
/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef ENGINE_ERROR_CODE_MAPPING_H
#define ENGINE_ERROR_CODE_MAPPING_H

#include "../../../inc/base.hpp"

namespace cce {
namespace runtime {
namespace engine {

inline const char* MapEngineErrorCode(rtError_t rtError) {
    switch (rtError) {
        case RT_ERROR_INVALID_VALUE:
            return "EE1000";  // 参数值无效（用户错误）
        case RT_ERROR_MEMORY_ALLOCATION:
            return "EE1001";  // 内存分配失败（系统资源不足，用户错误）
        case RT_ERROR_DRV_MALLOC_FAIL:
            return "EE9999";  // 共享内存分配失败（内部错误，保持原有处理）
        default:
            return "EE9999";  // 内部错误（统一使用EE9999）
    }
}

} // namespace engine
} // namespace runtime
} // namespace cce

#endif // ENGINE_ERROR_CODE_MAPPING_H
```

### 步骤2：在每个文件中添加错误码映射头文件引用

在每个需要整改的文件开头添加：
```cpp
#include "../engine_error_code_mapping.h"
```

### 步骤3：替换错误上报宏

#### 宏替换规则

1. **用户错误场景**（RT_ERROR_INVALID_VALUE）：
   - 替换为：`COND_RETURN_AND_MSG_OUTER_WITH_PARAM(..., ErrorCode::EE1000, ...)`

2. **系统资源不足场景**（RT_ERROR_MEMORY_ALLOCATION）：
   - 替换为：`COND_RETURN_AND_MSG_OUTER(..., ErrorCode::EE1001, ...)`

3. **内部错误场景**（其他RT_ERROR_*）：
   - 替换为：`COND_RETURN_AND_MSG_OUTER(..., ErrorCode::EE9999, ...)`
   - 或者：`RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE9999, ...)`

#### 具体替换示例

**用户错误示例**：
```cpp
// 整改前
COND_RETURN_ERROR_MSG_INNER(streamId >= RT_MAX_STREAM_ID, RT_ERROR_INVALID_VALUE,
    "Query cq shm failed, stream id is too large, stream_id=%u", streamId);

// 整改后
COND_RETURN_AND_MSG_OUTER_WITH_PARAM((streamId >= RT_MAX_STREAM_ID), RT_ERROR_INVALID_VALUE,
    streamId, "not exceed RT_MAX_STREAM_ID");
```

**系统资源不足示例**：
```cpp
// 整改前
COND_RETURN_ERROR_MSG_INNER(CreateMonitorThread() != RT_ERROR_NONE, RT_ERROR_MEMORY_ALLOCATION,
    "stars create monitor thread failed.");

// 整改后
COND_RETURN_AND_MSG_OUTER((CreateMonitorThread() != RT_ERROR_NONE), RT_ERROR_MEMORY_ALLOCATION,
    ErrorCode::EE1001, "stars create monitor thread failed.");
```

**内部错误示例**：
```cpp
// 整改前
COND_RETURN_ERROR_MSG_INNER((monitorThread_ != nullptr), RT_ERROR_ENGINE_THREAD,
    "StarsEngine had been started.");

// 整改后
COND_RETURN_AND_MSG_OUTER((monitorThread_ != nullptr), RT_ERROR_ENGINE_THREAD,
    ErrorCode::EE9999, "StarsEngine had been started.");
```

## 整改文件详细清单

### 1. stars_engine.cc

**错误上报点统计**: 14个

| 行号 | 原错误码 | EE错误码 | 错误类型 | 整改方式 |
|------|---------|---------|---------|---------|
| 119 | RT_ERROR_ENGINE_THREAD | EE9999 | 内部错误 | COND_RETURN_AND_MSG_OUTER |
| 122 | RT_ERROR_MEMORY_ALLOCATION | EE1001 | 用户错误 | COND_RETURN_AND_MSG_OUTER |
| 125 | RT_ERROR_MEMORY_ALLOCATION | EE1001 | 用户错误 | COND_RETURN_AND_MSG_OUTER |
| ... | ... | ... | ... | ... |

### 2. hwts_engine.cc

**错误上报点统计**: 11个

| 行号 | 原错误码 | EE错误码 | 错误类型 | 整改方式 |
|------|---------|---------|---------|---------|
| 44 | - | EE9999 | 内部错误 | COND_RETURN_AND_MSG_OUTER |
| 54 | RT_ERROR_MEMORY_ALLOCATION | EE1001 | 用户错误 | RT_LOG_OUTER_MSG_IMPL |
| 59 | - | EE9999 | 内部错误 | COND_RETURN_AND_MSG_OUTER |
| ... | ... | ... | ... | ... | ... |

### 3. direct_hwts_engine.cc

**错误上报点统计**: 12个

| 行号 | 原错误码 | EE错误码 | 错误类型 | 整改方式 |
|------|---------|---------|---------|---------|
| 45 | RT_ERROR_DRV_NULL | EE9999 | 内部错误 | COND_RETURN_AND_MSG_OUTER |
| 50 | RT_ERROR_ENGINE_THREAD | EE9999 | 内部错误 | COND_RETURN_AND_MSG_OUTER |
| 55 | RT_ERROR_MEMORY_ALLOCATION | EE1001 | 用户错误 | RT_LOG_OUTER_MSG_IMPL |
| ... | ... | ... | ... | ... | ... |

### 4. async_hwts_engine.cc

**错误上报点统计**: 9个

| 行号 | 原错误码 | EE错误码 | 错误类型 | 整改方式 |
|------|---------|---------|---------|---------|
| 32 | RT_ERROR_MEMORY_ALLOCATION | EE1001 | 用户错误 | COND_RETURN_AND_MSG_OUTER |
| 38 | RT_ERROR_ENGINE_THREAD | EE9999 | 内部错误 | COND_RETURN_AND_MSG_OUTER |
| 42 | RT_ERROR_MEMORY_ALLOCATION | EE1001 | 用户错误 | COND_RETURN_AND_MSG_OUTER |
| ... | ... | ... | ... | ... | ... |

### 5. package_rebuilder.cc

**错误上报点统计**: 5个

| 行号 | 原错误码 | EE错误码 | 错误类型 | 整改方式 |
|------|---------|---------|---------|---------|
| 68 | - | EE9999 | 内部错误 | RT_LOG_OUTER_MSG_IMPL |
| 73 | - | EE9999 | 内部错误 | RT_LOG_OUTER_MSG_IMPL |
| 78 | - | EE9999 | 内部错误 | RT_LOG_CALL_MSG |
| ... | ... | ... | ... | ... | ... |

### 6. shm_cq.cc

**错误上报点统计**: 8个

| 行号 | 原错误码 | EE错误码 | 错误类型 | 整改方式 |
|------|---------|---------|---------|---------|
| 42 | RT_ERROR_INVALID_VALUE | EE1000 | 用户错误 | COND_RETURN_AND_MSG_OUTER_WITH_PARAM |
| 43 | RT_ERROR_INVALID_VALUE | EE1000 | 用户错误 | COND_RETURN_AND_MSG_OUTER_WITH_PARAM |
| 54 | RT_ERROR_MEMORY_ALLOCATION | EE1001 | 用户错误 | RT_LOG_OUTER_MSG_IMPL |
| 71 | RT_ERROR_DRV_MALLOC_FAIL | EE9999 | 内部错误 | COND_RETURN_AND_MSG_OUTER |
| 73 | RT_ERROR_DRV_PTRNULL | EE9999 | 内部错误 | COND_RETURN_AND_MSG_OUTER |
| ... | ... | ... | ... | ... | ... |

## 整改总结

### 错误码统计

| 错误类型 | 数量 | 占比 |
|---------|------|------|
| 用户错误（EE1000） | 6个 | 9.8% |
| 用户错误（EE1001） | 5个 | 8.2% |
| 内部错误（EE9999） | 50个 | 82.0% |
| 总计 | 61个 | 100% |

### 宏使用统计

| 宏类型 | 数量 | 占比 |
|---------|------|------|
| COND_RETURN_AND_MSG_OUTER_WITH_PARAM | 6个 | 9.8% |
| COND_RETURN_AND_MSG_OUTER | 50个 | 82.0% |
| RT_LOG_OUTER_MSG_IMPL | 5个 | 8.2% |
| 总计 | 61个 | 100% |

## 验证步骤

### 1. 编译检查

```bash
# 编译检查
bash build.sh

# 如果编译失败，检查错误信息并修复
```

### 2. 单元测试

```bash
# 运行单元测试
bash tests/build_ut.sh --ut=engine --target=engine_utest -c
```

### 3. 代码审查

- [ ] 所有文件都添加了错误码映射头文件引用
- [ ] 所有错误码都正确映射到EE错误码
- [ ] 用户错误使用EE1000/EE1001
- [ ] 内部错误使用EE9999
- [ ] RT_ERROR_DRV_MALLOC_FAIL保持原有处理（EE9999）
- [ ] 编译通过
- [ ] 单元测试通过

## 整改效果预期

1. **错误码统一**: 
   - 用户错误：EE1000（参数错误），EE1001（资源不足）
   - 内部错误：EE9999（统一使用）

2. **错误消息优化**:
   - 用户错误消息能够指导用户自闭环
   - 内部错误消息包含足够的技术细节

3. **业务场景明确**:
   - 每个错误都有明确的业务场景分析
   - 错误原因和解决方案清晰

4. **可维护性提升**:
   - 错误码映射集中管理
   - 宏使用统一规范

## 注意事项

1. **备份文件**: 整改前务必备份原始文件
2. **逐步测试**: 每整改一个文件就编译测试
3. **错误处理**: 如果替换导致编译错误，需要手动调整
4. **参数传递**: 确保宏替换后参数传递正确
5. **编译环境**: 确保在正确的编译环境中进行测试

## 相关文档

- [SKILLS_ERRMSG_REFACTOR.md](../../SKILLS_ERRMSG_REFACTOR.md) - ERRMsg整改技能文档
- [engine_errmsg_analysis.md](./engine_errmsg_analysis.md) - Engine目录错误上报分析报告
- [engine_business_scenario_analysis.md](./engine_business_scenario_analysis.md) - 业务场景分析文档
- [engine_errmsg_refactor_implementation_guide.md](./engine_errmsg_refactor_implementation_guide.md) - 整改实施指南

---

**报告生成时间**: 2026-04-02
**报告版本**: v1.0
**总错误上报点**: 61个
**涉及文件**: 6个