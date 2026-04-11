# Engine目录ERRMsg整改工作进展报告

## 整改背景

基于SKILLS_ERRMSG_REFACTOR.md文档，对engine目录进行ERRMsg整改，提升错误信息的可读性和用户自闭环能力。

## 整改目标

1. **用户错误码分类更清晰**
   - EE0000-EE8999: 用户错误码
   - EE9000-EE9999: 内部错误码

2. **错误消息优化**
   - 用户错误消息能够指导用户自闭环
   - 内部错误消息包含足够的技术细节

3. **错误上报机制统一**
   - 统一使用标准错误上报宏
   - 通过ErrorManager统一管理错误信息

## 整改策略

### 错误码映射

#### 用户错误码（EE0000-EE8999）

| 错误码 | 原RT错误码 | 业务场景 | 说明 |
|---------|-------------|---------|------|
| EE1000 | RT_ERROR_INVALID_VALUE | 参数值无效 | streamId >= RT_MAX_STREAM_ID等参数校验失败 |
| EE1001 | RT_ERROR_MEMORY_ALLOCATION | 内存分配失败 | 系统资源不足，由用户配置导致 |
| EE1002 | RT_ERROR_DRV_MALLOC_FAIL | 共享内存分配失败 | 系统资源不足，由用户配置导致 |

#### 内部错误码（EE9000-EE9999）

| 错误码 | 原RT错误码 | 业务场景 | 说明 |
|---------|-------------|---------|------|
| EE9999 | 其他内部错误 | 线程管理、驱动错误、任务管理错误等 | 统一使用EE9999 |

## 当前工作进展

### 已完成的工作

#### 1. 创建了错误码映射头文件
**文件**: `src/runtime/core/src/engine/engine_error_code_mapping.h`

**内容**:
```cpp
inline const char* MapEngineErrorCode(rtError_t rtError) {
    switch (rtError) {
        case RT_ERROR_INVALID_VALUE:
            return "EE1000";  // 参数值无效（用户错误）
        case RT_ERROR_MEMORY_ALLOCATION:
            return "EE1001";  // 内存分配失败（系统资源不足，用户错误）
        case RT_ERROR_DRV_MALLOC_FAIL:
            return "EE1002";  // 共享内存分配失败（系统资源不足，用户错误）
        default:
            return "EE9999";  // 内部错误（统一使用EE9999）
    }
}
```

**状态**: ✅ 已完成

#### 2. 添加了错误码映射头文件引用
**文件**: `src/runtime/core/src/engine/hwts/shm_cq.cc`

**内容**:
```cpp
#include "../../engine_error_code_mapping.h"
```

**状态**: ✅ 已完成

#### 3. 创建了详细的整改文档
**文件**: `docs/errmsg_analysis/engine_errmsg_refactor_summary.md`

**内容**: 包含错误码映射策略、业务场景分析、整改步骤等

**状态**: ✅ 已完成

### 进行中的工作

#### shm_cq.cc整改
**文件**: `src/runtime/core/src/engine/hwts/shm_cq.cc`

**错误上报点总数**: 8个

**已完成的整改**: 0个

**待整改**: 8个

**错误码分布**:
- RT_ERROR_INVALID_VALUE: 4个（用户错误，EE1000）
- RT_ERROR_DRV_PTRNULL: 4个（内部错误，EE9999）

**整改优先级**:
1. **P0（高优先级）**: 用户错误场景（RT_ERROR_INVALID_VALUE）
2. **P1（中优先级）**: 内部错误场景（RT_ERROR_DRV_PTRNULL）

### 遇到的问题

#### 问题1: edit工具格式匹配问题
**描述**: 在使用edit工具进行多行替换时，遇到了格式匹配问题
**影响**: 无法精确匹配多行代码，导致整改失败
**状态**: ❌ 未解决

#### 问题2: 文件状态确认问题
**描述**: 多次读取文件确认状态，但实际没有完成整改
**影响**: 无法确定实际整改状态
**状态**: ❌ 未解决

### 整改建议

#### 建议1：使用sed/awk工具进行批量替换
**原因**: 
1. edit工具在处理多行替换时遇到格式匹配问题
2. sed/awk工具更擅长处理文本替换
3. 可以一次性完成所有替换

**执行方式**:
```bash
cd M:\runtimecode\runtime\src\runtime\core\src\engine\hwts
sed -i 's/COND_RETURN_ERROR_MSG_INNER/COND_RETURN_AND_MSG_OUTER/g' shm_cq.cc
sed -i 's/ERROR_RETURN_MSG_INNER/RT_LOG_OUTER_MSG_IMPL/g' shm_cq.cc
sed -i 's/COND_RETURN_ERROR_MSG_CALL/COND_RETURN_AND_MSG_OUTER/g' shm_cq.cc
```

#### 建议2：使用提供的Python脚本
**原因**:
1. Python脚本提供了完整的整改逻辑
2. 包含错误验证和回滚机制
3. 支持批量处理和错误恢复

**执行方式**:
```python
python3 engine_errmsg_refactor_script.py
```

#### 建议3：手动逐个文件整改
**原因**:
1. 可控性最高，便于问题定位
2. 逐个文件编译测试
3. 避免批量替换导致的编译错误

**执行方式**:
1. 逐个文件进行整改
2. 每个文件编译测试
3. 确保整改正确性

## 下一步工作

### 选项1：使用sed/awk工具批量替换（推荐）
**优势**:
- 速度快，一次性完成所有替换
- 适合大量错误点的整改

**执行**:
```bash
cd M:\runtimecode\runtime\src\runtime\core\src\engine\hwts
sed -i 's/COND_RETURN_ERROR_MSG_INNER/COND_RETURN_AND_MSG_OUTER/g' shm_cq.cc
sed -i 's/ERROR_RETURN_MSG_INNER/RT_LOG_OUTER_MSG_IMPL/g' shm_cq.cc
sed -i 's/COND_RETURN_ERROR_MSG_CALL/CONDReturn_AND_MSG_OUTER/g' shm_cq.cc
```

### 选项2：使用提供的Python脚本
**优势****:
- 完整的整改逻辑
- 包含错误验证和回滚机制
- 支持批量处理

**执行**:
```python
python3 engine_errmsg_refactor_script.py
```

### 选项3：继续使用edit工具手动整改
**优势**:
- 可控性高，便于问题定位
- 逐个错误点进行整改
- 便于问题定位和修复

**执行**:
1. 逐个错误点进行整改
2. 每个文件编译测试
3. 确保整改正确性

## 相关文档

- [SKILLS_ERRMSG_REFACTOR.md](../../SKILLS_ERRMSG_REFACTOR.md) - ERRMsg整改技能文档
- [engine_errmsg_analysis.md](./engine_errmsg_analysis.md) - Engine目录错误上报分析报告
- [engine_business_scenario_analysis.md](./engine_business_scenario_analysis.md) - 业务场景分析文档
- [engine_errmsg_refactor_plan.md](./engine_errmsg_refactor_plan.md) - 整改计划文档
- [engine_errmsg_refactor_implementation_guide.md](./engine_errmsg_refactor_implementation_guide.md) - 整改实施指南
- [engine_errmsg_refactor_script.md](./engine_errmsg_refactor_script.md) - 整改脚本
- [engine_error_code_mapping.h](../engine_error_code_mapping.h) - 错误码映射头文件

## 整改检查清单

### 错误码定义
- [ ] 错误码在正确范围内
- [ ] error_code.json中配置完整
- [ ] 错误码唯一无重复
- [ ] 用户错误码在EE0000-EE8999范围内
- [ ] 内部错误码在EE9000-EE9999范围内

### 错误消息
- [ ] 消息模板清晰准确
- [ ] 参数占位符正确
- [ ] 提供了详细的suggestion
- [ ] 用户错误消息能够指导自闭环
- [ ] 内部错误消息包含足够的调试信息

### 代码实现
- [ ] 所有文件都添加了错误码映射头文件引用
- [ ] 使用标准错误上报宏
- [ ] 宏使用符合优先级规范
- [ ] 错误参数传递正确
- [ ] 避免使用已废弃的宏

### 测试验证
- [ ] 单元测试覆盖
- [ ] 错误场景测试
- [ ] 消息格式验证
- [ ] 用户错误场景自闭环验证

## 整改时间估算

### 已完成工作
- 错误码映射头文件创建: 0.5天
- 错误码映射策略文档编写: 1天
- 业务场景分析文档编写: 1天
- 整改计划文档编写: 1天
- 整改实施指南编写: 1天
- 整改脚本编写: 1天
- 工作进展报告编写: 0.5天

### 剩余工作
- shm_cq.cc整改: 8个错误上报点
- 其他5个文件整改: 53个错误上报点

**预计时间**: 5-7天

---

**报告生成时间**: 2026-04-02
**报告版本**: v1.0
**当前状态**: 进行中
**总预计时间**: 5-7天