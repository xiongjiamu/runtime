# ERRMsg整改需求Skill

## 概述

本Skill用于指导在CANN Runtime项目中进行错误消息（ERRMsg）的整改工作，包括错误码定义、错误消息模板、错误上报机制的优化和规范化。

## 整改背景

CANN在异常场景下返回的ERRMSG信息内容可读性较差，导致用户难以理解错误原因和解决方法。为了提升用户体验和问题排查效率，需要对返回的错误信息进行全面优化，确保：

1. **错误信息可读性强**: 用户能够快速理解错误原因
2. **错误描述准确**: 清晰指出问题所在
3. **解决方案明确**: 提供可操作的解决步骤
4. **错误码分类清晰**: 区分用户错误和内部错误

## 整改目标

### 1. 用户类错误码分类更清晰

#### 1.1 错误码范围划分
- **EE0000-EE8999**: 用户错误码（User Errors）
  - 由用户输入参数、配置、调用方式不当引起的错误
  - 错误信息应指导用户自闭环问题
  - 错误描述面向用户，语言通俗易懂

- **EE9000-EE9999**: 内部错误码（Internal Errors）
  - 由系统内部原因、资源不足、驱动异常等引起的错误
  - 错误信息面向开发人员，包含技术细节
  - 内部错误码分类由各模块自行定义

#### 1.2 错码分类原则
- **用户错误判断标准**:
  - 参数校验失败（空指针、越界、类型不匹配等）
  - 配置错误（环境变量、配置文件等）
  - 调用顺序错误（API调用顺序不当）
  - 资源不足（内存、设备等，但由用户配置导致）
  - 权限问题（文件权限、设备访问权限等）

- **内部错误判断标准**:
  - 系统资源耗尽（无法通过用户配置解决）
  - 驱动层异常、硬件故障
  - 内部逻辑错误、状态异常
  - 第三方组件调用失败

### 2. 按照ErrorMsg规范优化errmsg的具体描述

#### 2.1 用户错误消息规范（EE0000-EE8999）

**基本要求**:
- **自闭环指导**: 错误描述要能够指导用户自行解决问题
- **语言言简意赅**: 避免冗长描述，直击问题核心
- **无语法错误**: 确保英文语法正确，用词准确
- **用户友好**: 避免技术术语，使用用户能理解的语言

**错误消息结构**:
```json
{
  "ErrCode": "EE1001",
  "ErrMessage": "Failed to %s because value %s for parameter %s is invalid. Reason: %s.",
  "Arglist": "func, value, param, reason",
  "suggestion": {
    "Possible Cause": "1. Parameter value is out of valid range. 2. Parameter type is incorrect.",
    "Solution": "1. Check the input parameter range of the function. 2. Check the function invocation relationship."
  }
}
```

**示例对比**:
```json
// 整改前（不可读）
{
  "ErrMessage": "error: param is null"
}

// 整改后（可读且可自闭环）
{
  "ErrMessage": "Failed to execute model because value null for parameter model_id is invalid. Reason: Model ID cannot be null.",
  "suggestion": {
    "Possible Cause": "Model ID parameter was not provided or set to null.",
    "Solution": "1. Ensure model_id is properly initialized before calling execute. 2. Check that model_id is not null."
  }
}
```

#### 2.2 错误码分类整改规则

**规则**:
- **排查EE9XXX场景**: 检查所有使用EE9XXX错误码的场景
- **用户原因识别**: 如果错误可能由用户使用不当引起，则整改为用户类错误码（EE0000-EE8999）
- **内部错误保留**: 如果错误确实由内部原因导致，保留EE9XXX错误码
- **错误码迁移**: 将符合条件的EE9XXX错误码迁移到EE0000-EE8999范围

**整改检查清单**:
```
对于每个EE9XXX错误码：
1. 分析错误触发场景
2. 判断是否可能由用户使用不当引起
3. 如果是用户错误：
   - 分配新的用户错误码（EE0000-EE8999）
   - 优化错误消息描述
   - 更新所有引用该错误码的代码
4. 如果是内部错误：
   - 保留原错误码
   - 确保错误消息包含足够的调试信息
```

#### 2.3 内部错误消息规范（EE9000-EE9999）

**基本要求**:
- **技术细节充分**: 包含足够的技术信息用于调试
- **模块标识明确**: 标识出错的模块和函数
- **上下文信息完整**: 包含相关的上下文信息
- **堆栈信息**: 在适当场景包含调用堆栈

**错误消息结构**:
```json
{
  "ErrCode": "EE9999",
  "ErrMessage": "Internal error occurred in %s module. Function: %s, Line: %d. Error: %s.",
  "Arglist": "module, function, line, error",
  "suggestion": {
    "Possible Cause": "Internal system error or resource exhaustion.",
    "Solution": "1. Check system logs for detailed error information. 2. Contact technical support with error code and logs."
  }
}
```

#### 2.4 错误消息质量标准

**用户错误消息质量标准**:
- [ ] 错误描述能够指导用户自闭环问题
- [ ] 语言言简意赅，不超过200字符
- [ ] 无语法错误，英文表达准确
- [ ] 避免技术术语，使用用户友好语言
- [ ] Solution字段提供可操作的解决步骤
- [ ] Possible Cause字段提供1-3个可能原因

**内部错误消息质量标准**:
- [ ] 包含模块、函数、行号等技术信息
- [ ] 描述内部错误的具体原因
- [ ] 提供足够的调试上下文
- [ ] Solution字段指导收集日志和联系支持
- [ ] 标注是否需要上报给技术支持

## 整改规则

### 1. 错误码定义规则

#### 1.1 错误码格式规范
- **格式要求**: 必须采用 `XX####` 格式（2位字母前缀 + 4位数字）
- **字母前缀规范**:
  - `EE`: Runtime System (RTS) Errors
  - `EH`: ACL Errors  
  - `EL`: Driver Errors
  - `EK`: Profiling Errors
  - `EI`: HCCL Errors
  - `EJ`: HCCP Errors
  - `EO`: AMCT Errors
  - `EP`: DUMP Errors
  - `EM`: Queue Schedule Errors
  - `EF`: MdatDeploy Errors
  - `E2`: FE Errors
  - `E3`: AI CPU Errors
  - `E4`: TE Fusion Errors
  - `E7`: Vector Operator Plugin Errors

#### 1.2 错误码分配规则
- **EE系列用户错误**: EE0000-EE8999（用户可解决的错误）
- **EE系列内部错误**: EE9000-EE9999（系统内部错误）
- **EH系列**: EH0001-EH9999（ACL错误）
- **EL系列**: EL0001-EL9999（Driver错误）
- **EK系列**: EK0001-EK9999（Profiling错误）
- **EI系列**: EI0001-EI9999（HCCL错误）

#### 1.3 错误码命名规则
- 错误码必须在error_code.json中定义
- 错误码必须唯一，不能重复
- 新增错误码需在对应模块范围内按顺序分配
- 废弃错误码需在文档中标注，保留兼容性

### 2. 错误消息模板规则

#### 2.1 消息内容规范
- **语言要求**: 错误消息必须使用英文
- **格式要求**: 使用 `%s` 作为参数占位符
- **长度限制**: 单条错误消息不超过1024字符
- **描述要求**: 
  - 错误描述清晰准确，避免歧义
  - 避免使用技术术语，使用用户友好语言
  - 提供具体的错误上下文信息

#### 2.2 参数占位符规则
- 占位符数量必须与Arglist字段一致
- 参数名应具有描述性，如 `device_id`, `file_name` 等
- 占位符顺序应与Arglist中的参数顺序一致

#### 2.3 Suggestion字段规范
- **Possible Cause**: 
  - 提供至少1个可能的原因
  - 原因分析应具体且有帮助
  - 避免使用"N/A"，尽量提供具体信息

- **Solution**: 
  - 提供可操作的解决方案
  - 解决方案应步骤清晰
  - 包含相关的文档链接或命令示例

### 3. 错误上报规则

#### 3.1 宏使用规范
- **内部错误**: 使用 `REPORT_INNER_ERROR` 或 `RT_LOG_INNER_MSG`
- **外部错误**: 使用 `REPORT_INPUT_ERROR`, `REPORT_ENV_ERROR` 或 `RT_LOG_OUTER_MSG*`
- **参数校验错误**: 使用 `RT_LOG_OUTER_MSG_INVALID_PARAM`
- **空指针错误**: 使用 `RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1004, #PTR)`

#### 3.2 错误码选择规范
- **EE1001**: 通用参数无效错误
- **EE1003**: 参数值无效错误（需要提供期望值）
- **EE1004**: 空指针错误
- **EE9999**: 内部未知错误
- 根据具体错误场景选择最合适的错误码

#### 3.3 错误信息传递规范
- 使用ErrorManager传递错误信息
- 参数通过map传递，key与Arglist对应
- 避免在错误消息中包含敏感信息
- 详细信息记录到日志中，错误消息只包含摘要

### 4. 代码实现规则

#### 4.1 错误检查规则
- 在函数入口处进行参数校验
- 使用标准宏进行错误检查和上报
- 错误检查后立即返回错误码
- 避免在错误路径上执行不必要的操作

#### 4.2 错误处理规则
- 区分错误级别（ERROR/WARNING/INFO）
- 确保错误处理的幂等性
- 避免在错误处理中产生新的错误
- 及时清理资源，防止内存泄漏

#### 4.3 日志记录规则
- 错误信息同时记录到日志和ErrorManager
- 日志中包含详细的上下文信息
- 使用结构化日志格式
- 确保日志级别的正确使用

### 5. 测试验证规则

#### 5.1 单元测试规则
- 每个错误码都应有对应的测试用例
- 测试覆盖所有错误分支
- 验证错误消息的格式和内容
- 测试ErrorManager的线程安全性

#### 5.2 集成测试规则
- 测试错误信息在模块间的传递
- 验证错误码的唯一性和正确性
- 测试错误处理的性能影响
- 验证多语言支持

## 整改流程

### 阶段一：错误码分析和分类（Week 1-2）

1. **全面扫描现有错误码**
   ```bash
   # 扫描所有EE9XXX错误码使用情况
   grep -r "EE9[0-9][0-9][0-9]" src/ --include="*.cpp" --include="*.c" --include="*.h" --include="*.hpp"
   
   # 生成错误码使用报告
   ./scripts/generate_error_code_report.sh
   ```

2. **分析每个EE9XXX错误码**
   - 读取错误码在error_code.json中的定义
   - 搜索代码中所有使用该错误码的位置
   - 分析错误触发场景和原因
   - 判断是否可能由用户使用不当引起

3. **制定错误码迁移计划**
   - 列出需要迁移到用户错误码的EE9XXX
   - 分配新的用户错误码（EE0000-EE8999）
   - 制定迁移时间表和责任人

### 阶段二：错误消息优化（Week 3-4）

1. **优化用户错误消息（EE0000-EE8999）**
   - 重写错误描述，确保用户可自闭环
   - 检查语法和用词准确性
   - 优化Solution字段，提供可操作步骤
   - 验证错误消息质量标准

2. **优化内部错误消息（EE9000-EE9999）**
   - 增加模块、函数、行号等技术信息
   - 提供足够的调试上下文
   - 优化Solution字段，指导日志收集和支持联系

3. **错误消息质量验证**
   ```bash
   # 检查错误消息格式
   ./scripts/check_error_message_format.sh
   
   # 验证错误消息质量
   ./scripts/validate_error_message_quality.sh
   ```

### 阶段三：代码整改（Week 5-6）

1. **迁移错误码引用**
   - 更新代码中错误码引用
   - 替换EE9XXX为新的用户错误码
   - 确保参数传递正确

2. **替换错误上报宏**
   - 识别直接使用printf/fprintf的代码
   - 替换为标准错误上报宏
   - 验证宏使用正确性

3. **代码审查和测试**
   - 执行代码审查清单
   - 运行单元测试
   - 进行集成测试

### 阶段四：测试和验证（Week 7-8）

1. **单元测试**
   ```bash
   # 运行错误管理器单元测试
   bash tests/build_ut.sh --ut=error_manager --target=error_manager_utest -c
   
   # 运行运行时单元测试
   bash tests/build_ut.sh --ut=runtime --target=runtime_utest -c
   ```

2. **集成测试**
   - 测试错误信息在模块间的传递
   - 验证错误码的唯一性和正确性
   - 测试错误处理的性能影响

3. **用户场景测试**
   - 模拟用户错误场景，验证错误消息可读性
   - 验证用户能够根据错误信息自闭环问题
   - 收集用户反馈并优化

### 阶段五：文档和发布（Week 9-10）

1. **更新文档**
   - 更新错误码规范文档
   - 编写错误码迁移说明
   - 更新API文档中的错误处理章节

2. **发布准备**
   - 生成错误码变更报告
   - 准备版本发布说明
   - 制定用户迁移指南

## 整改目录

### 优先整改目录（P0）

```
src/runtime/
├── api/                    # 运行时API层
├── core/src/               # 运行时核心实现
│   ├── common/            # 通用错误处理
│   ├── device/            # 设备管理
│   ├── stream/            # 流管理
│   ├── model/             # 模型管理
│   ├── memory/            # 内存管理
│   └── task/              # 任务管理
├── inc/                   # 运行时头文件
│   └── common/            # 错误消息管理宏
└── driver/                # 驱动接口层
```

### 次要整改目录（P1）

```
src/acl/
├── aclrt/                 # ACL运行时API
├── aclrt_impl/            # ACL运行时实现
├── common/                # ACL通用模块
└── acl_tdt_queue/         # TDT队列管理

src/dfx/
├── error_manager/         # 错误管理器（核心）
├── log/                   # 日志模块
├── msprof/                # 性能分析模块
├── adump/                 # Dump模块
└── trace/                 # Trace模块
```

### 补充整改目录（P2）

```
src/tsd/                   # TSD客户端
src/aicpu_sched/           # AI CPU调度
src/queue_schedule/         # 队列调度
src/runtime_compact/        # 运行时紧凑版本
```

### 排除目录

```
tests/                     # 测试目录（不整改）
stub/                     # 打桩目录（不整改）
example/                   # 示例代码（不整改）
docs/                      # 文档目录（不整改）
```

## 项目结构

### 错误管理相关核心文件

```
src/dfx/error_manager/
├── error_manager.h          # 错误管理器主头文件
├── error_manager.cc         # 错误管理器实现
└── error_code.json          # 错误码定义和消息模板

src/runtime/inc/common/
└── error_message_manage.hpp  # 运行时错误消息管理宏定义

src/runtime/core/src/common/
├── error_code.h             # 运行时错误码定义
└── error_code.cc            # 运行时错误码实现
```

### 错误码分类

错误码按模块分类，格式为 `XX####`：

#### EE系列：RTS (Runtime System) Errors

**用户错误码（EE0000-EE8999）**:
- **EE1001**: 参数无效
- **EE1002**: 流同步超时
- **EE1003**: 参数值无效
- **EE1004**: 空指针
- **EE1005-EE1012**: 其他运行时用户错误
- **EE1000-EE8999**: 其他用户类错误

**内部错误码（EE9000-EE9999）**:
- **EE9000-EE9999**: 运行时内部错误
  - 由模块自行定义子分类
  - 用于系统内部异常、资源耗尽等场景

#### 其他模块错误码

- **EH####**: ACL Errors
  - EH0001-EH0006: ACL相关错误

- **EL####**: Driver Errors
  - EL0001-EL0015: 驱动层错误

- **EK####**: Profiling Errors
  - EK0001-EK0201: 性能分析错误

- **EI####**: HCCL Errors
  - EI0001-EI0017: 集合通信错误

## 整改工作流程

### 1. 错误码定义整改

#### 检查项
- [错误码是否符合格式规范]
- [错误码是否在正确范围内]
- [错误码是否唯一]
- [错误码是否有对应的JSON配置]

#### 操作步骤

1. **定位错误码定义位置**
   ```bash
   # 搜索错误码使用情况
   grep -r "EE1001" src/
   ```

2. **检查error_code.json配置**
   ```json
   {
     "errClass": "RTS Errors",
     "errTitle": "Invalid_Argument",
     "ErrCode": "EE1001",
     "ErrMessage": "The argument is invalid.Reason: %s",
     "Arglist": "extend_info",
     "suggestion": {
       "Possible Cause": "N/A",
       "Solution": "1.Check the input parameter range of the function. 2.Check the function invocation relationship."
     }
   }
   ```

3. **验证错误码唯一性**
   - 确保同一错误码在error_code.json中只出现一次
   - 确保错误码范围与模块对应

### 2. 错误消息模板整改

#### 检查项
- [消息模板是否清晰准确]
- [参数占位符是否正确]
- [是否提供了详细的解决方案]
- [是否遵循国际化规范]

#### 操作步骤

1. **审查错误消息模板**
   - 消息应简洁明了
   - 避免技术术语，使用用户友好语言
   - 参数占位符使用 %s 格式

2. **优化suggestion字段**
   - "Possible Cause": 提供可能的原因分析
   - "Solution": 提供可操作的解决方案

3. **检查参数列表（Arglist）**
   - 确保Arglist与消息模板中的占位符数量一致
   - 参数名应具有描述性

### 3. 错误上报宏整改

#### 3.1 核心错误上报函数

**ErrorManager核心接口**（在 `src/dfx/error_manager/error_manager.h` 中定义）：

##### 外部错误上报接口
```cpp
// 外部错误上报（用户错误）
ErrorManager::GetInstance().ATCReportErrMessage(error_code, key, value)

// 参数说明：
// - error_code: 错误码（字符串格式，如"EE1001"）
// - key: 参数名列表（vector<string>）
// - value: 参数值列表（vector<string>）
// 
// 功能：
// - 用于上报用户可见的错误信息
// - 错误码在error_code.json中定义
// - 通过key-value对填充错误消息模板
// - 错误信息存储在ErrorManager中，可通过GetErrorMessage()获取
//
// 调用示例：
std::vector<std::string> keys = {"device_id"};
std::vector<std::string> values = {"0"};
ErrorManager::GetInstance().ATCReportErrMessage("EE1003", keys, values);
```

##### 内部错误上报接口
```cpp
// 内部错误上报（系统错误）
error_message::ReportInnerError(__FILE__, &__FUNCTION__[0], __LINE__, (error_code), (fmt), ##__VA_ARGS__)

// 参数说明：
// - __FILE__: 源文件名（自动获取）
// - &__FUNCTION__[0]: 函数名（自动获取）
// - __LINE__: 行号（自动获取）
// - error_code: 错误码（字符串格式）
// - fmt: 错误消息格式字符串
// - ##__VA_ARGS__: 可变参数
//
// 功能：
// - 用于上报系统内部错误信息
// - 自动记录源文件位置信息（文件名、函数名、行号）
// - 错误信息用于调试和问题定位
// - 错误信息记录到日志系统
//
// 调用示例：
error_message::ReportInnerError(__FILE__, &__FUNCTION__[0], __LINE__, "EE9999", 
    "Memory allocation failed, size=%u", size);
```

#### 3.2 基础错误上报宏

**底层错误上报宏**（在 `src/dfx/error_manager/error_manager.h` 中定义）：

##### 外部错误上报宏
```cpp
// 输入参数错误上报
#define REPORT_INPUT_ERROR(error_code, key, value)
// 调用链：-> ErrorManager::GetInstance().ATCReportErrMessage(error_code, key, value)
// 用途：上报用户输入参数错误
// 示例：REPORT_INPUT_ERROR("EE1003", {"device_id"}, {"0"});

// 环境错误上报
#define REPORT_ENV_ERROR(error_code, key, value)
// 调用链：-> ErrorManager::GetInstance().ATCReportErrMessage(error_code, key, value)
// 用途：上报环境配置错误
// 示例：REPORT_ENV_ERROR("EE2002", {"env", "value"}, {"ASCEND_PATH", "/invalid/path"});
```

##### 内部错误上报宏
```cpp
// 内部错误上报
#define REPORT_INNER_ERROR(error_code, fmt, ...)
// 调用链：-> error_message::ReportInnerError(__FILE__, &__FUNCTION__[0], __LINE__, (error_code), (fmt), ##__VA_ARGS__)
// 用途：上报系统内部错误
// 示例：REPORT_INNER_ERROR("EE9999", "Memory allocation failed, size=%u", size);

// 调用错误上报（等同于REPORT_INNER_ERROR）
#define REPORT_CALL_ERROR REPORT_INNER_ERROR
// 调用链：-> error_message::ReportInnerError(__FILE__, &__FUNCTION__[0], __LINE__, (error_code), (fmt), ##__VA_ARGS__)
// 用途：上报其他模块调用错误
// 示例：REPORT_CALL_ERROR("EE9999", "Driver call failed, ret=%d", ret);
```

#### 3.3 宏调用链分析

##### 外部错误上报调用链
```
用户代码
  ↓
REPORT_INPUT_ERROR("EE1003", {"device_id"}, {"0"})
  ↓
ErrorManager::GetInstance().ATCReportErrMessage("EE1003", {"device_id"}, {"0"})
  ↓
ErrorManager::ReportErrMessage(error_code, args_map)
  ↓
从error_code.json读取错误消息模板
  ↓
用args_map填充模板
  ↓
存储到ErrorManager的错误信息容器
  ↓
用户可通过GetErrorMessage()获取格式化后的错误信息
```

##### 内部错误上报调用链
```
用户代码
  ↓
RT_LOG_INNER_MSG(RT_LOG_ERROR, "Memory allocation failed, size=%u", size)
  ↓
RT_LOG(RT_LOG_ERROR, "Memory allocation failed, size=%u", size)  // 输出到日志
  ↓
REPORT_INNER_ERROR(RT_LOG_LEVEL_TO_ERR_MSG[level], "Memory allocation failed, size=%u", size)
  ↓
error_message::ReportInnerError(__FILE__, &__FUNCTION__[0], __LINE__, "EE9999", 
    "Memory allocation failed, size=%u", size)
  ↓
格式化错误消息（包含文件名、函数名、行号）
  ↓
记录到日志系统
  ↓
存储到ErrorManager的错误信息容器
```

##### 外部错误消息调用链（带ErrorCode枚举）
```
用户代码
  ↓
RT_LOG_OUTER_MSG_INVALID_PARAM(deviceId, "not equal to 0")
  ↓
RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1003, deviceId, #deviceId, "not equal to 0")
  ↓
RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1003, __func__, deviceId, #deviceId, "not equal to 0")
  ↓
ErrorCodeProcess(ErrorCode::EE1003, __FILE__, __LINE__, &__func__[0], deviceId, #deviceId, "not equal to 0")
  ↓
处理参数，转换为key-value对
  ↓
ErrorManager::GetInstance().ATCReportErrMessage("EE1003", keys, values)
  ↓
后续同外部错误上报调用链
```

#### 3.2 运行时错误消息宏

**核心错误消息宏**（在 `src/runtime/inc/base.hpp` 中定义）：

##### 内部错误消息宏
```cpp
// 内部错误消息上报（最常用）
#define RT_LOG_INNER_MSG(level, format, ...)
// 
// 调用链：
// 1. RT_LOG(level, format, ...) - 输出到日志系统
// 2. REPORT_INNER_ERROR(RT_LOG_LEVEL_TO_ERR_MSG[level], format, ...)
//    -> error_message::ReportInnerError(__FILE__, &__FUNCTION__[0], __LINE__, error_code, fmt, ...)
//
// 用途：用于上报运行时内部错误，需要error_manager库支持
// 参数：level-日志级别（RT_LOG_ERROR/RT_LOG_WARNING等），format-消息格式
// 示例：RT_LOG_INNER_MSG(RT_LOG_ERROR, "Memory allocation failed, size=%u", size);
//
// 实际调用过程：
// RT_LOG_INNER_MSG(RT_LOG_ERROR, "Memory allocation failed, size=%u", 1024)
// ↓
// RT_LOG(RT_LOG_ERROR, "Memory allocation failed, size=%u", 1024)  // 输出到日志
// ↓
// REPORT_INNER_ERROR(RT_INNER_ERROR, "Memory allocation failed, size=%u", 1024)
// ↓
// error_message::ReportInnerError(__FILE__, "function_name", __LINE__, "RT_INNER_ERROR", 
//    "Memory allocation failed, size=%u", 1024)
// ↓
// 格式化错误消息并记录到日志系统
```

##### 外部错误消息宏
```cpp
// 外部错误消息上报（通用）
#define RT_LOG_OUTER_MSG(error_code, format, ...)
// 
// 调用链：
// 1. RT_LOG(RT_LOG_ERROR, format, ...) - 输出到日志系统
// 2. FormatErrorMessage(...) - 格式化错误消息
// 3. ReportErrMsg(error_code, value_string) - 上报错误消息
//
// 用途：上报外部错误，如参数无效等
// 参数：error_code-错误码（ErrorCode枚举），format-消息格式
// 示例：RT_LOG_OUTER_MSG(ErrorCode::EE1001, "Invalid parameter");

// 外部错误消息上报（带函数名）
#define RT_LOG_OUTER_MSG_WITH_FUNC(error_code, ...)
// 
// 调用链：
// RT_LOG_OUTER_MSG_WITH_FUNC -> RT_LOG_OUTER_MSG_IMPL -> ErrorCodeProcess
// -> ErrorManager::GetInstance().ATCReportErrMessage(error_code, key, value)
//
// 用途：上报外部错误，自动包含函数名信息
// 参数：error_code-错误码（ErrorCode枚举）
// 示例：RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1001, "Invalid parameter");

// 外部错误消息上报（实现层）
#define RT_LOG_OUTER_MSG_IMPL(error_code, ...)
// 
// 调用链：
// 1. ErrorCodeProcess(error_code, __FILE__, __LINE__, &__func__[0], ...)
// 2. ErrorManager::GetInstance().ATCReportErrMessage(error_code, key, value)
//
// 用途：外部错误消息上报的实现层，由ErrorCodeProcess处理
// 参数：error_code-错误码（ErrorCode枚举）
// 示例：RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1001, "param", value);

// 参数无效错误消息上报（EE1003专用）
#define RT_LOG_OUTER_MSG_INVALID_PARAM(param, ...)
// 
// 调用链：
// RT_LOG_OUTER_MSG_INVALID_PARAM -> RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1003, ...)
// -> ErrorManager::GetInstance().ATCReportErrMessage("EE1003", keys, values)
//
// 用途：专门用于参数值无效的错误（EE1003错误码）
// 参数：param-参数名，可变参数-期望值等
// 示例：RT_LOG_OUTER_MSG_INVALID_PARAM(deviceId, "not equal to 0");
//
// 实际调用过程：
// RT_LOG_OUTER_MSG_INVALID_PARAM(deviceId, "not equal to 0")
// ↓
// RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1003, deviceId, "deviceId", "not equal to 0")
// ↓
// RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1003, __func__, deviceId, "deviceId", "not equal to 0")
// ↓
// ErrorCodeProcess(ErrorCode::EE1003, __FILE__, __LINE__, "function_name", 
//                deviceId, "deviceId", "not equal to 0")
// ↓
// 处理参数，转换为key-value对：keys={"func", "value", "param"}, 
//                                values={"function_name", "0", "deviceId"}
// ↓
// ErrorManager::GetInstance().ATCReportErrMessage("EE1003", keys, values)
// ↓
// 从error_code.json读取EE1003的模板，用key-value填充
// 模板："Failed to %s because value %s for parameter %s is invalid. Expected value: %s."
// 填充后："Failed to function_name because value 0 for parameter deviceId is invalid. Expected value: not equal to 0."
```

##### 调用错误消息宏
```cpp
// 调用其他模块错误消息
#define RT_LOG_CALL_MSG(module_type, format, ...)
// 
// 调用链：
// 1. RT_LOG(RT_LOG_ERROR, format, ...) - 输出到日志系统
// 2. REPORT_CALL_ERROR(RT_MODULE_TYPE_TO_ERR_MSG[module_type], format, ...)
//    -> error_message::ReportInnerError(__FILE__, &__FUNCTION__[0], __LINE__, error_code, fmt, ...)
//
// 用途：上报其他模块的错误消息
// 参数：module_type-模块类型，format-消息格式
// 示例：RT_LOG_CALL_MSG(ERR_MODULE_DRV, "Driver call failed");
//
// 实际调用过程：
// RT_LOG_CALL_MSG(ERR_MODULE_DRV, "Driver call failed, ret=%d", ret)
// ↓
// RT_LOG(RT_LOG_ERROR, "Driver call failed, ret=%d", ret)  // 输出到日志
// ↓
// REPORT_CALL_ERROR(RT_DRV_INNER_ERROR, "Driver call failed, ret=%d", ret)
// ↓
// error_message::ReportInnerError(__FILE__, "function_name", __LINE__, "RT_DRV_INNER_ERROR", 
//    "Driver call failed, ret=%d", ret)
```

#### 3.3 条件检查错误宏

**基础条件检查宏**（在 `src/runtime/inc/base.hpp` 中定义）：

##### 空指针检查宏
```cpp
// 空指针检查并返回错误（带处理）
#define NULL_PTR_PROC_RETURN_ERROR(PTR, ERR, PROC)
// 用途：检查指针是否为空，执行PROC后返回错误
// 示例：NULL_PTR_PROC_RETURN_ERROR(ptr, RT_ERROR_INVALID_PARAM, freeResource());

// 空指针检查并返回错误（无日志）
#define NULL_PTR_RETURN_NOLOG(PTR, ERRCODE)
// 用途：检查指针是否为空，无日志直接返回错误
// 示例：NULL_PTR_RETURN_NOLOG(ptr, RT_ERROR_INVALID_PARAM);

// 空指针检查并直接返回
#define NULL_PTR_RETURN_DIRECTLY(PTR)
// 用途：检查指针是否为空，记录日志后返回
// 示例：NULL_PTR_RETURN_DIRECTLY(ptr);

// 空指针检查并返回错误（标准）
#define NULL_PTR_RETURN(PTR, ERRCODE)
// 用途：检查指针是否为空，记录错误并返回
// 示例：NULL_PTR_RETURN(ptr, RT_ERROR_INVALID_PARAM);
```

##### 错误码检查宏
```cpp
// 错误码检查并返回错误
#define ERROR_RETURN(ERRCODE, format, ...)
// 用途：检查错误码，非零时记录错误并返回
// 示例：ERROR_RETURN(ret, "Call failed, ret=%d", ret);

// 错误码检查并跳转到标签
#define ERROR_GOTO(ERRCODE, LABEL, format, ...)
// 用途：检查错误码，非零时记录错误并跳转
// 示例：ERROR_GOTO(ret, ERROR_LABEL, "Call failed, ret=%d", ret);
```

##### 条件返回宏
```cpp
// 条件满足时返回（无错误码）
#define COND_RETURN_VOID(COND, format, ...)
// 用途：条件满足时记录日志并返回
// 示例：COND_RETURN_VOID(ptr == nullptr, "ptr is null");

// 条件满足时返回警告（无错误码）
#define COND_RETURN_VOID_WARN(COND, format, ...)
// 用途：条件满足时记录警告日志并返回
// 示例：COND_RETURN_VOID_WARN(ptr == nullptr, "ptr is null");

// 条件满足时返回信息（无错误码）
#define COND_RETURN_NORMAL(COND, format, ...)
// 用途：条件满足时记录信息日志并返回
// 示例：COND_RETURN_NORMAL(ptr == nullptr, "ptr is null");

// 条件满足时返回错误（无日志）
#define COND_RETURN_WITH_NOLOG(COND, ERRCODE)
// 用途：条件满足时无日志直接返回错误
// 示例：COND_RETURN_WITH_NOLOG(ptr == nullptr, RT_ERROR_INVALID_PARAM);

// 条件满足时返回错误（错误日志）
#define COND_RETURN_ERROR(COND, ERRCODE, format, ...)
// 用途：条件满足时记录错误日志并返回
// 示例：COND_RETURN_ERROR(ptr == nullptr, RT_ERROR_INVALID_PARAM, "ptr is null");

// 条件满足时返回错误（调试日志）
#define COND_RETURN_DEBUG(COND, ERRCODE, format, ...)
// 用途：条件满足时记录调试日志并返回
// 示例：COND_RETURN_DEBUG(ptr == nullptr, RT_ERROR_INVALID_PARAM, "ptr is null");

// 条件满足时返回错误（警告日志）
#define COND_RETURN_WARN(COND, ERRCODE, format, ...)
// 用途：条件满足时记录警告日志并返回
// 示例：COND_RETURN_WARN(ptr == nullptr, RT_ERROR_INVALID_PARAM, "ptr is null");

// 条件满足时执行处理并返回错误
#define COND_PROC_RETURN_ERROR(COND, ERRCODE, PROC, format, ...)
// 用途：条件满足时执行PROC，记录错误并返回
// 示例：COND_PROC_RETURN_ERROR(ptr == nullptr, RT_ERROR_INVALID_PARAM, freeResource(), "ptr is null");

// 条件满足时执行处理并返回警告
#define COND_PROC_RETURN_WARN(COND, ERRCODE, PROC, format, ...)
// 用途：条件满足时执行PROC，记录警告并返回
// 示例：COND_PROC_RETURN_WARN(ptr == nullptr, RT_ERROR_INVALID_PARAM, freeResource(), "ptr is null");

// 条件满足时返回错误（事件日志）
#define COND_RETURN_EVENT(COND, ERRCODE, format, ...)
// 用途：条件满足时记录事件日志并返回
// 示例：COND_RETURN_EVENT(ptr == nullptr, RT_ERROR_INVALID_PARAM, "ptr is null");

// 条件满足时返回错误（信息日志）
#define COND_RETURN_INFO(COND, ERRCODE, format, ...)
// 用途：条件满足时记录信息日志并返回
// 示例：COND_RETURN_INFO(ptr == nullptr, RT_ERROR_INVALID_PARAM, "ptr is null");
```

##### 条件跳转宏
```cpp
// 条件满足时跳转到标签
#define COND_GOTO_ERROR(COND, LABEL, ERROR, ERRCODE, format, ...)
// 用途：条件满足时记录错误，设置ERROR变量并跳转
// 示例：COND_GOTO_ERROR(ptr == nullptr, ERROR_LABEL, ret, RT_ERROR_INVALID_PARAM, "ptr is null");
```

##### 条件日志宏
```cpp
// 条件满足时记录警告日志
#define COND_LOG(COND, format, ...)
// 用途：条件满足时记录警告日志
// 示例：COND_LOG(ptr == nullptr, "ptr is null");

// 条件满足时记录调试日志
#define COND_LOG_DEBUG(COND, format, ...)
// 用途：条件满足时记录调试日志
// 示例：COND_LOG_DEBUG(ptr == nullptr, "ptr is null");

// 条件满足时记录错误日志
#define COND_LOG_ERROR(COND, format, ...)
// 用途：条件满足时记录错误日志
// 示例：COND_LOG_ERROR(ptr == nullptr, "ptr is null");

// 条件满足时执行处理
#define COND_PROC(COND, PROC)
// 用途：条件满足时执行处理
// 示例：COND_PROC(ptr == nullptr, freeResource());
```

#### 3.4 扩展错误消息宏

**扩展错误消息宏**（在 `src/runtime/inc/common/error_message_manage.hpp` 中定义）：

##### 内部错误消息宏
```cpp
// 空指针检查并返回错误（内部消息）
#define NULL_PTR_PROC_RETURN_ERROR_MSG_INNER(PTR, ERR, PROC)
// 用途：检查指针是否为空，执行PROC后返回错误（内部消息）
// 示例：NULL_PTR_PROC_RETURN_ERROR_MSG_INNER(ptr, RT_ERROR_INVALID_PARAM, freeResource());

// 条件满足时执行处理并返回错误（内部消息）
#define COND_PROC_RETURN_ERROR_MSG_INNER(COND, ERRCODE, PROC, format, ...)
// 用途：条件满足时执行PROC，记录内部错误并返回
// 示例：COND_PROC_RETURN_ERROR_MSG_INNER(ptr == nullptr, RT_ERROR_INVALID_PARAM, freeResource(), "ptr is null");

// 错误码检查并执行处理返回错误（内部消息）
#define ERROR_PROC_RETURN_MSG_INNER(ERRCODE, PROC, format, ...)
// 用途：检查错误码，执行PROC后返回错误（内部消息）
// 示例：ERROR_PROC_RETURN_MSG_INNER(ret, freeResource(), "Call failed, ret=%d", ret);

// 错误码检查并跳转（内部消息）
#define ERROR_GOTO_MSG_INNER(ERRCODE, LABEL, format, ...)
// 用途：检查错误码，记录内部错误并跳转
// 示例：ERROR_GOTO_MSG_INNER(ret, ERROR_LABEL, "Call failed, ret=%d", ret);

// 错误码检查并执行处理跳转（内部消息）
#define ERROR_PROC_GOTO_MSG_INNER(ERRCODE, LABEL, PROC, format, ...)
// 用途：检查错误码，执行PROC后记录内部错误并跳转
// 示例：ERROR_PROC_GOTO_MSG_INNER(ret, ERROR_LABEL, freeResource(), "Call failed, ret=%d", ret);

// 条件满足时执行处理并跳转（内部消息）
#define COND_PROC_GOTO_MSG_INNER(COND, LABEL, PROC, format, ...)
// 用途：条件满足时执行PROC，记录内部错误并跳转
// 示例：COND_PROC_GOTO_MSG_INNER(ptr == nullptr, ERROR_LABEL, freeResource(), "ptr is null");

// 条件满足时返回错误（内部消息）
#define COND_RETURN_ERROR_MSG_INNER(COND, ERRCODE, format, ...)
// 用途：条件满足时记录内部错误并返回
// 示例：COND_RETURN_ERROR_MSG_INNER(ptr == nullptr, RT_ERROR_INVALID_PARAM, "ptr is null");

// 条件满足时跳转并设置错误（内部消息）
#define COND_GOTO_ERROR_MSG_AND_ASSIGN_INNER(COND, LABEL, ERROR, ERRCODE, format, ...)
// 用途：条件满足时记录内部错误，设置ERROR变量并跳转
// 示例：COND_GOTO_ERROR_MSG_AND_ASSIGN_INNER(ptr == nullptr, ERROR_LABEL, ret, RT_ERROR_INVALID_PARAM, "ptr is null");

// 空指针检查并跳转（内部消息）
#define NULL_PTR_GOTO_MSG_INNER(PTR, LABEL, ERROR, ERRCODE)
// 用途：检查指针是否为空，记录内部错误并跳转
// 示例：NULL_PTR_GOTO_MSG_INNER(ptr, ERROR_LABEL, ret, RT_ERROR_INVALID_PARAM);

// 错误码检查并返回错误（内部消息）
#define ERROR_RETURN_MSG_INNER(ERRCODE, format, ...)
// 用途：检查错误码，记录内部错误并返回
// 示例：ERROR_RETURN_MSG_INNER(ret, "Call failed, ret=%d", ret);
```

##### 外部错误消息宏
```cpp
// 空指针检查并返回错误（外部消息）
#define NULL_PTR_RETURN_MSG(PARAM, ERROR_CODE)
// 用途：检查指针是否为空，记录外部错误并返回
// 示例：NULL_PTR_RETURN_MSG(ptr, RT_ERROR_INVALID_PARAM);

// 空指针检查并返回错误（外部消息，带函数名）
#define NULL_PTR_RETURN_MSG_OUTER(PTR, RET_CODE)
// 用途：检查指针是否为空，记录外部错误（EE1004）并返回
// 示例：NULL_PTR_RETURN_MSG_OUTER(ptr, RT_ERROR_INVALID_PARAM);

// 参数为零检查并返回错误（调用消息）
#define ZERO_RETURN_MSG(PARAM)
// 用途：检查参数是否为零，记录调用错误并返回
// 示例：ZERO_RETURN_MSG(deviceId);

// 参数为零检查并返回错误（外部消息，整改后删除）
#define ZERO_RETURN_MSG_OUTER(PARAM)
// 用途：检查参数是否为零，记录外部错误并返回（整改后删除此宏）
// 示例：ZERO_RETURN_MSG_OUTER(deviceId);

// 参数为零检查并返回错误（外部消息，带参数）
#define ZERO_RETURN_AND_MSG_OUTER(PARAM)
// 用途：检查参数是否为零，记录外部错误并返回
// 示例：ZERO_RETURN_AND_MSG_OUTER(deviceId);
```

##### 参数错误消息宏
```cpp
// 条件满足时返回错误（EE1001003专用，外部消息）
#define COND_RETURN_AND_MSG_OUTER_WITH_PARAM(COND, RTERRCODE, param, ...)
// 用途：条件满足时记录参数无效错误（EE1003）并返回
// 参数：COND-条件，RTERRCODE-返回错误码，param-参数名，可变参数-期望值
// 示例：COND_RETURN_AND_MSG_OUTER_WITH_PARAM(deviceId == 0, RT_ERROR_INVALID_VALUE, deviceId, "not equal to 0");

// 条件满足时返回错误（除EE1003、EE1001外的其他外部错误码）
#define COND_RETURN_AND_MSG_OUTER(COND, RTERRCODE, ERRCODE, ...)
// 用途：条件满足时记录外部错误并返回
// 参数：COND-条件，RTERRCODE-返回错误码，ERRCODE-错误码枚举
// 示例：COND_RETURN_AND_MSG_OUTER(ptr == nullptr, RT_ERROR_INVALID_PARAM, ErrorCode::EE1004);

// 条件满足时返回错误（EE9999专用，内部消息）
#define COND_RETURN_AND_MSG_INNER(COND, RTERRCODE, format, ...)
// 用途：条件满足时记录内部错误（EE9999）并返回
// 示例：COND_RETURN_AND_MSG_INNER(ret != RT_ERROR_NONE, ret, "Call failed, ret=%d", ret);
```

##### 调用错误消息宏
```cpp
// 空指针检查并返回错误（调用消息）
#define NULL_PTR_PROC_RETURN_ERROR_MSG_CALL(MODULE_TYPE, PTR, ERR, PROC)
// 用途：检查指针是否为空，执行PROC后记录调用错误并返回
// 示例：NULL_PTR_PROC_RETURN_ERROR_MSG_CALL(ERR_MODULE_DRV, ptr, RT_ERROR_INVALID_PARAM, freeResource());

// 条件满足时执行处理并返回错误（调用消息）
#define COND_PROC_RETURN_ERROR_MSG_CALL(MODULE_TYPE, COND, ERRCODE, PROC, format, ...)
// 用途：条件满足时执行PROC，记录调用错误并返回
// 示例：COND_PROC_RETURN_ERROR_MSG_CALL(ERR_MODULE_DRV, ptr == nullptr, RT_ERROR_INVALID_PARAM, freeResource(), "ptr is null");

// 错误码检查并跳转（调用消息）
#define ERROR_GOTO_MSG_CALL(MODULE_TYPE, ERRCODE, LABEL, format, ...)
// 用途：检查错误码，记录调用错误并跳转
// 示例：ERROR_GOTO_MSG_CALL(ERR_MODULE_DRV, ret, ERROR_LABEL, "Call failed, ret=%d", ret);

// 错误码检查并执行处理跳转（调用消息）
#define ERROR_PROC_GOTO_MSG_CALL(MODULE_TYPE, ERRCODE, LABEL, PROC, format, ...)
// 用途：检查错误码，并执行处理，记录调用错误并跳转
// 示例：ERROR_PROC_GOTO_MSG_CALL(ERR_MODULE_DRV, ret, ERROR_LABEL, freeResource(), "Call failed, ret=%d", ret);

// 条件满足时执行处理并跳转（调用消息）
#define COND_PROC_GOTO_MSG_CALL(MODULE_TYPE, COND, LABEL, PROC, format, ...)
// 用途：条件满足时执行PROC，记录调用错误并跳转
// 示例：COND_PROC_GOTO_MSG_CALL(ERR_MODULE_DRV, ptr == nullptr, ERROR_LABEL, freeResource(), "ptr is null");

// 条件满足时返回错误（调用消息）
#define COND_RETURN_ERROR_MSG_CALL(MODULE_TYPE, COND, ERRCODE, format, ...)
// 用途：条件满足时记录调用错误并返回
// 示例：COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_DRV, ptr == nullptr, RT_ERROR_INVALID_PARAM, "ptr is null");

// 条件满足时返回错误（EE1001专用，调用消息）
#define COND_RETURN_OUT_ERROR_MSG_CALL(COND, ERRCODE, format, ...)
// 用途：条件满足时记录调用错误（EE1001）并返回
// 示例：COND_RETURN_OUT_ERROR_MSG_CALL(ptr == nullptr, RT_ERROR_INVALID_PARAM, "ptr is null");

// 条件满足时执行处理并返回错误（EE1001专用，调用消息）
#define COND_PROC_RETURN_OUT_ERROR_MSG_CALL(COND, ERRCODE, PROC, format, ...)
// 用途：条件满足时执行PROC，记录调用错误（EE1001）并返回
// 示例：COND_PROC_RETURN_OUT_ERROR_MSG_CALL(ptr == nullptr, RT_ERROR_INVALID_PARAM, freeResource(), "ptr is null");

// 条件满足时跳转并设置错误（调用消息）
#define COND_GOTO_ERROR_MSG_AND_ASSIGN_CALL(MODULE_TYPE, COND, LABEL, ERROR, ERRCODE, format, ...)
// 用途：条件满足时记录调用错误，设置ERROR变量并跳转
// 示例：COND_GOTO_ERROR_MSG_AND_ASSIGN_CALL(ERR_MODULE_DRV, ptr == nullptr, ERROR_LABEL, ret, RT_ERROR_INVALID_PARAM, "ptr is null");

// 空指针检查并跳转（调用消息）
#define NULL_PTR_GOTO_MSG_CALL(MODULE_TYPE, PTR, LABEL, ERROR, ERRCODE)
// 用途：检查指针是否为空，记录调用错误并跳转
// 示例：NULL_PTR_GOTO_MSG_CALL(ERR_MODULE_DRV, ptr, ERROR_LABEL, ret, RT_ERROR_INVALID_PARAM);

// 错误码检查并返回错误（调用消息）
#define ERROR_RETURN_MSG_CALL(MODULE_TYPE, ERRCODE, format, ...)
// 用途：检查错误码，记录调用错误并返回
// 示例：ERROR_RETURN_MSG_CALL(ERR_MODULE_DRV, ret, "Call failed, ret=%d", ret);

// 错误码检查并执行处理返回错误（调用消息）
#define ERROR_PROC_RETURN_MSG_CALL(MODULE_TYPE, ERRCODE, PROC, format, ...)
// 用途：检查错误码，执行PROC后记录调用错误并返回
// 示例：ERROR_PROC_RETURN_MSG_CALL(ERR_MODULE_DRV, ret, freeResource(), "Call failed, ret=%d", ret);
```

##### 其他工具宏
```cpp
// 详细错误消息（用于ErrorMessageUtils）
#define RT_LOG_INNER_DETAIL_MSG (ErrorMessageUtils::RuntimeErrorMessage)
// 用途：定义详细错误消息的处理方式

// 流指针空检查并返回错误
#define NULL_STREAM_PTR_RETURN_MSG(STREAM)
// 用途：检查流指针是否为空，记录错误并返回
// 示例：NULL_STREAM_PTR_RETURN_MSG(stream);
```

#### 3.5 宏使用优先级

**推荐使用顺序**：
1. **用户错误场景**：优先使用 `RT_LOG_OUTER_MSG_INVALID_PARAM`、`COND_RETURN_AND_MSG_OUTER_WITH_PARAM`
2. **内部错误场景**：优先使用 `RT_LOG_INNER_MSG`、`COND_RETURN_AND_MSG_INNER`
3. **参数检查场景**：优先使用 `NULL_PTR_RETURN_MSG_OUTER`、`COND_RETURN_AND_MSG_OUTER`
4. **调用错误场景**：优先使用 `RT_LOG_CALL_MSG`、`ERROR_RETURN_MSG_CALL`
5. **通用错误场景**：优先使用 `COND_RETURN_ERROR`、`ERROR_RETURN`

**不推荐使用的宏**：
- `ZERO_RETURN_MSG_OUTER`：整改后删除
- 直接使用 `printf`/`fprintf`：应使用标准错误上报宏
- 硬编码错误字符串：应使用错误码和模板机制

#### 3.6 宏使用对比示例

##### 示例1：空指针检查

**整改前（直接使用printf）**：
```cpp
if (ptr == nullptr) {
    printf("Error: ptr is NULL\n");
    return RT_ERROR_INVALID_PARAM;
}
```

**整改后（使用标准宏）**：
```cpp
NULL_PTR_RETURN_MSG_OUTER(ptr, RT_ERROR_INVALID_PARAM);
// 展开为：
// if (unlikely((ptr) == nullptr)) {
//     RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1004, #ptr);
//     return RT_ERROR_INVALID_PARAM;
// }
```

##### 示例2：参数值无效检查

**整改前（硬编码错误消息）**：
```cpp
if (deviceId == 0) {
    printf("Error: device id cannot be 0\n");
    return RT_ERROR_INVALID_VALUE;
}
```

**整改后（使用参数错误宏）**：
```cpp
COND_RETURN_AND_MSG_OUTER_WITH_PARAM(deviceId == 0, RT_ERROR_INVALID_VALUE, deviceId, "not equal to 0");
// 展开为：
// if (unlikely(deviceId == 0)) {
//     RT_LOG_OUTER_MSG_INVALID_PARAM(deviceId, "not equal to 0");
//     return RT_ERROR_INVALID_VALUE;
// }
```

##### 示例3：内部错误上报

**整改前（直接使用printf）**：
```cpp
void* ptr = malloc(size);
if (ptr == nullptr) {
    printf("Internal error: Memory allocation failed, size=%u\n", size);
    return RT_ERROR_INTERNAL;
}
```

**整改后（使用内部错误宏）**：
```cpp
void* ptr = malloc(size);
if (ptr == nullptr) {
    RT_LOG_INNER_MSG(RT_LOG_ERROR, "Memory allocation failed, size=%u", size);
    return RT_ERROR_INTERNAL;
}
// 展开为：
// do {
//     RT_LOG(RT_LOG_ERROR, "Memory allocation failed, size=%u", size);
//     REPORT_INNER_ERROR(RT_LOG_LEVEL_TO_ERR_MSG[RT_LOG_ERROR], 
//                      "Memory allocation failed, size=%u", size);
// } while (false);
```

##### 示例4：调用其他模块错误

**整改前（直接使用printf）**：
```cpp
rtError_t ret = drvInterface->Call();
if (ret != RT_ERROR_NONE) {
    printf("Driver call failed, ret=%d\n", ret);
    return ret;
}
```

**整改后（使用调用错误宏）**：
```cpp
rtError_t ret = drvInterface->Call();
ERROR_RETURN_MSG_CALL(ERR_MODULE_DRV, ret, "Driver call failed, ret=%d", ret);
// 展开为：
// if (unlikely((ret) != RT_ERROR_NONE)) {
//     RT_LOG_CALL_MSG(ERR_MODULE_DRV, "Driver call failed, ret=%d", ret);
//     return ret;
;
```

##### 示例5：使用废弃宏

**整改前（使用ZERO_RETURN_MSG_OUTER）**：
```cpp
ZERO_RETURN_MSG_OUTER(deviceId);
// 此宏在整改后需要删除
```

**整改后（使用新宏）**：
```cpp
COND_RETURN_AND_MSG_OUTER_WITH_PARAM(deviceId == 0, RT_ERROR_INVALID_VALUE, deviceId, "not equal to 0");
```

#### 3.7 宏调用链总结

**外部错误完整调用链**：
```
用户代码使用宏
  ↓
RT_LOG_OUTER_MSG_INVALID_PARAM(deviceId, "not equal to 0")
  RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1003, deviceId, #deviceId, "not equal to 0")
    RT_LOG_OUTER_MSG_IMPL(ErrorCode::EE1003, __func__, deviceId, #deviceId, "not equal to 0")
      ErrorCodeProcess(ErrorCode::EE1003, __FILE__, __LINE__, &__func__[0], 
                    deviceId, #deviceId, "not equal to 0")
        ErrorManager::GetInstance().ATCReportErrMessage("EE1003", keys, values)
          ErrorManager::ReportErrMessage("EE1003", args_map)
            从error_code.json读取EE1003模板
            用args_map填充模板
            存储到ErrorManager错误信息容器
  用户调用GetErrorMessage()获取格式化后的错误信息
```

**内部错误完整调用链**：
```
用户代码使用宏
  ↓
RT_LOG_INNER_MSG(RT_LOG_ERROR, "Memory allocation failed, size=%u", size)
  RT_LOG(RT_LOG_ERROR, "Memory allocation failed, size=%u", size)  // 输出到日志
  REPORT_INNER_ERROR(RT_LOG_LEVEL_TO_ERR_MSG[RT_LOG_ERROR], 
                   "Memory allocation failed, size=%u", size)
    error_message::ReportInnerError(__FILE__, &__FUNCTION__[0], __LINE__, 
                                 "RT_INNER_ERROR", 
                                 "Memory allocation failed, size=%u", size)
      格式化错误消息（包含文件名、函数名、行号）
      记录到日志系统
      存储到ErrorManager错误信息容器
```

#### 检查项
- [是否使用了正确的宏]
- [错误码与宏类型匹配]
- [参数格式正确]
- [宏调用位置合理]
- [避免使用已废弃的宏]
- [宏使用符合优先级规范]

#### 操作步骤

1. **识别需要整改的代码**
   ```bash
   # 查找直接使用printf的代码
   grep -r "printf.*error" src/

   # 查找硬编码的错误消息
   grep -r '"error' src/

   # 查找使用已废弃宏的代码
   grep -r "ZERO_RETURN_MSG_OUTER" src/
   ```

2. **替换为标准宏**
   ```cpp
   // 整改前（直接使用printf）
   printf("Error: device id is invalid\n");

   // 整改后（使用标准宏）
   RT_LOG_OUTER_MSG_INVALID_PARAM(deviceId, "not equal to 0");

   // 整改前（使用已废弃宏）
   ZERO_RETURN_MSG_OUTER(deviceId);

   // 整改后（使用新宏）
   COND_RETURN_AND_MSG_OUTER_WITH_PARAM(deviceId == 0, RT_ERROR_INVALID_VALUE, deviceId, "not equal to 0");
   ```

3. **验证宏使用**
   - 确保错误码类型正确（内部/外部）
   - 确保参数与宏定义匹配
   - 检查是否使用了已废弃的宏
   - 验证宏使用符合优先级规范

4. **宏使用场景对照表**
   | 场景 | 推荐宏 | 错误码类型 | 示例 |
   |------|---------|-------------|------|
|
   空指针检查 | `NULL_PTR_RETURN_MSG_OUTER` | EE1004 | `NULL_PTR_RETURN_MSG_OUTER(ptr, RT_ERROR_INVALID_PARAM);` |
   | 参数值无效 | `RT_LOG_OUTER_MSG_INVALID_PARAM` | EE1003 | `RT_LOG_OUTER_MSG_INVALID_PARAM(deviceId, "not equal to 0");` |
   | 通用参数错误 | `COND_RETURN_AND_MSG_OUTER` | EE1001等 | `COND_RETURN_AND_MSG_OUTER(ptr == nullptr, RT_ERROR_INVALID_PARAM, ErrorCode::EE1004);` |
   | 内部错误 | `RT_LOG_INNER_MSG` | EE9999等 | `RT_LOG_INNER_MSG(RT_LOG_ERROR, "Internal error: %s", errorMsg);` |
   | 调用错误 | `RT_LOG_CALL_MSG` | 模块错误码 | `RT_LOG_CALL_MSG(ERR_MODULE_DRV, "Driver call failed");` |
   | 条件检查 | `COND_RETURN_ERROR` | 任意错误码 | `COND_RETURN_ERROR(ret != RT_ERROR_NONE, ret, "Call failed");` |

### 4. 错误管理器调用整改

#### 主要接口

```cpp
class ErrorManager {
public:
    static ErrorManager &GetInstance();
    int32_t Init();
    int32_t ReportErrMessage(const std::string error_code, 
                           const std::map<std::string, std::string> &args_map);
    int32_t ReportErrMsgWithoutTpl(const std::string &error_code, 
                                   const std::string &errmsg);
    std::string GetErrorMessage();
    std::vector<ErrorItem> GetRawErrorMessages();
};
```

#### 检查项
- [是否正确初始化ErrorManager]
- [错误上报参数正确]
- [错误消息获取方式正确]
- [错误信息清理及时]

#### 操作步骤

1. **检查ErrorManager初始化**
   ```cpp
   // 确保在使用前初始化
   ErrorManager::GetInstance().Init();
   ```

2. **规范错误上报**
   ```cpp
   // 使用模板错误消息
   std::map<std::string, std::string> args;
   args["extend_info"] = "device id is out of range";
   ErrorManager::GetInstance().ReportErrMessage("EE1001", args);

   // 使用自定义错误消息
   ErrorManager::GetInstance().ReportErrMsgWithoutTpl("EE9999", "custom error message");
   ```

3. **错误信息清理**
   ```cpp
   // 获取错误信息后会自动清理
   std::string errMsg = ErrorManager::GetInstance().GetErrorMessage();
   ```

## 代码审查清单

### 错误码定义
- [ ] 错误码格式正确（XX####）
- [ ] 错误码在指定范围内
- [ ] error_code.json中配置完整
- [ ] 错误码码唯一无重复
- [ ] 用户错误码在EE0000-EE8999范围内
- [ ] 内部错误码在EE9000-EE9999范围内
- [ ] 错误码分类正确（用户错误/内部错误）

### 错误消息
- [ ] 消息模板清晰准确
- [ ] 参数占位符正确
- [ ] 提供了详细的suggestion
- [ ] 遵循国际化规范
- [ ] 用户错误消息能够指导用户自闭环
- [ ] 用户错误消息言简意赅，无语法错误
- [ ] 用户错误消息避免技术术语
- [ ] 内部错误消息包含足够的调试信息
- [ ] Possible Cause提供合理的原因分析
- [ ] Solution提供可操作的解决步骤

### 代码实现
- [ ] 使用标准错误上报宏
- [ ] ErrorManager正确初始化
- [ ]错误参数传递正确
- [ ] 错误信息及时清理
- [ ] 错误码类型与错误场景匹配
- [ ] 避免使用EE9XXX处理用户错误

### 测试验证
- [ ] 单元测试覆盖
- [ ] 错误场景测试
- [ ] 消息格式验证
- [ ] 多语言支持测试
- [ ] 用户错误场景自闭环验证
- [ ] 内部错误场景调试信息验证

## 常见问题与解决方案

### Q1: 错误码冲突怎么办？
**A:** 检查error_code.json，确保每个错误码只定义一次。使用grep搜索确认代码中无重复定义。

### Q2: 如何判断一个错误应该使用用户错误码还是内部错误码？
**A:** 判断标准如下：
- **使用用户错误码（EE0000-EE8999）**:
  - 参数校验失败（空指针、越界、类型不匹配）
  - 配置错误（环境变量、配置文件）
  - API调用顺序错误
  - 用户可配置的资源不足
  - 权限问题

- **使用内部错误码（EE9000-EE9999）**:
  - 系统资源耗尽（无法通过用户配置解决）
  - 驱动层异常、硬件故障
  - 内部逻辑错误、状态异常
  - 第三方组件调用失败

### Q3: 如何添加新的错误码？
**A:** 
1. 判断错误类型（用户错误/内部错误）
2. 在error_code.json中添加新配置
3. 确保错误码在对应范围内
4. 优化错误消息描述
5. 编写对应的单元测试

### Q4: 如何整改现有的EE9XXX错误码？
**A:** 整改步骤：
1. 搜索所有使用EE9XXX错误码的代码
2. 分析每个错误码的触发场景
3. 判断是否可能由用户使用不当引起
4. 如果是用户错误：
   - 分配新的用户错误码（EE0000-EE8999）
   - 重写错误消息，确保用户可自闭环
   - 更新所有引用该错误码的代码
5. 如果是内部错误：
   - 保留原错误码
   - 优化错误消息，增加调试信息

### Q5: 用户错误消息如何确保可自闭环？
**A:** 用户错误消息应包含：
- **明确的错误原因**: 指出具体哪个参数或操作有问题
- **可操作的解决方案**: 提供1-3个具体的解决步骤
- **避免技术术语**: 使用用户能理解的语言
- **示例和参考**: 提供代码示例或文档链接

**示例**:
```json
{
  "ErrMessage": "Failed to bind stream because value 0 for parameter stream_id is invalid. Reason: Stream ID cannot be 0.",
  "suggestion": {
    "Possible Cause": "Stream ID was not properly initialized or set to 0.",
    "Solution": "1. Create stream using aclrtCreateStream before binding. 2. Ensure stream_id is valid (not 0)."
  }
}
```

### Q6: 错误消息包含敏感信息怎么办？
**A:** 
1. 不要在错误消息中包含敏感数据（如密码、密钥、完整路径等）
2. 使用错误码和通用描述
3. 详细信息记录到日志中
4. 错误消息只包含摘要信息

### Q7: 如何处理多语言错误消息？
**A:** 
1. error_code.json中定义英文模板
2. 通过ErrorManager的本地化机制支持多语言
3. 确保占位符在各语言中一致
4. 用户错误消息优先考虑英文的准确性

### Q8: 如何验证错误消息的质量？
**A:** 验证清单：
- [ ] 错误描述语法正确，无拼写错误
- [ ] 错误描述言简意赅，直击问题核心
- [ ] Solution字段提供可操作的步骤
- [ ] Possible Cause字段提供合理的原因分析
- [ ] 参数占位符与Arglist一致
- [ ] 用户错误消息能够指导自闭环
- [ ] 内部错误消息包含足够的调试信息

## 工具和脚本

### 检查脚本

```bash
# 检查错误码重复
./scripts/check_error_code_duplicates.sh

# 检查错误消息格式
./scripts/check_error_message_format.sh

# 生成错误码报告
./scripts/generate_error_code_report.sh
```

### 验证命令

```bash
# 编译检查
bash build.sh

# 运行单元测试
bash tests/build_ut.sh --ut=error_manager --target=error_manager_utest -c

# 代码格式检查
clang-format -i src/dfx/error_manager/*.cc
```

## 参考资料

- [CANN错误码规范](./docs/03_api_ref/异常处理.md)
- [ErrorManager API文档](./src/dfx/error_manager/error_manager.h)
- [错误码定义文件](./src/dfx/error_manager/error_code.json)
- [运行时错误消息管理](./src/runtime/inc/common/error_message_manage.hpp)

## 注意事项

1. **向后兼容性**: 修改错误码和消息时需考虑兼容性
2. **性能影响**: 错误处理不应影响正常路径性能
3. **线程安全**: ErrorManager是线程安全的，但需注意错误信息的生命周期
4. **日志级别**: 合理使用不同日志级别（ERROR/WARNING/INFO）
5. **测试覆盖**: 所有错误场景都应有对应的测试用例

## 版本历史

- v1.0: 初始版本，定义基本整改流程和规范
