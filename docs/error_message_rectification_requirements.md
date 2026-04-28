# Error Message 整改需求规范

## 需求背景

CANN异常场景下返回的Error Msg信息内容可读性较差，导致用户难以理解，需要对返回的错误信息进行优化。

## 需求定义

errTitle按照新的错误码分类，按照Error msg规范整改error Code，并优化Error Msg的具体描述：
1、用户类错误码errTitle重分类：按照新的错误码分类修改errorTitle
2、根据以下要求排查并优化error msg的具体描述

## 整改要求

### (a) 用户类错误非EX9XXX
用户类错误采用非EX9XXX的错误码，Error Msg的描述要能指导用户自闭环问题，语言言简意赅，不能存在语法错误。

### (b) 用户原因→非EX9XXX
可能由用户使用不当引起的错误，要上报用户类错误，即非EX9XXX的错误码；排查上报EX9XXX错误码的场景是否可能是用户原因导致的，若是则整改为用户类错误。
目前在`src/dfx/error_manager/error_code.json`已经定义的用户错误有EE1002、EE1003、EE1004、EE1005、EE1006、EE1007、EE1008、EE1009、EE1010、EE1011、EE1012、EE1013、EE1017、EE1018、EE2002、EE4001、EE4002、EE4004，如果是用户类错误，优先使用已定义的错误码，如果已定义的错误码不适合，考虑新增错误码。

### (b-2) RTS输入参数非法整改原则
当前RTS输入参数非法有多个Error Code,有EE1001、EE1003、EE1004、EE1011、EE1012、EE1017，整改原则如下：
（1）EE1001只在兜底场景下使用，整改完成后原则上Runtime模块的报错不应该触发上报EE1001。
 (2) EE1004 Invalid_Argument_Null_Pointer空指针属于特定场景，若场景匹配则优先使用。
 (3) 通用的输入参数非法场景：优先使用EE1003,输出输入的非法值及期望的正确值；其次使用EE1011,无法给出期望值，通过Reason描述参数非法的原因（新增Reason描述要评审和翻译）；再其次使用EE1012,无法直接给出期望值，EE1012相比EE1011，格式中第3个arg前没有parameter字样，用于第3个arg前加parameter反而语句不通的场景；最后使用EE1017，无法给出参数的具体输入值及期望值，比如对外参数的某个属性非法，此属性外部无法直接设置。
 (4) 请根据上下文（输入值、期望值）重新审视使用EE1003、EE1011、EE1012、EE1017哪个更适合当前场景。


### (c) 内部错误→EX9XXX
非用户使用不当引起的错误，要上报内部错误，即EX9XXX的错误码，内部错误码分类由模块自己定义。

### (d) 宏合理性
检查使用的宏是否合理，优先使用专用的宏来替换，如果没有合适的专用宏，也不要强制手动拆分，首先要先分析当前宏的合理性，如果不合理且没有替代的宏可用，需要给出建议。
请参考Runtime错误处理宏的使用说明文档： docs\errorMacro.md 来检查使用的宏是否合理。hok

### (e) memcpy_s 等安全函数
对于memcpy_s等安全函数，若入参全部为内部参数，上报内部错误，若入参有任意一个为用户传入的参数，上报用户错误。
（1）对于memcpy_s安全函数，若上报内部错误，错误信息为：
`Failed to call memcpy_s to copy paramBufDesc.bufInfo, src=%p, dest=%p, dest_max=%u, count=%u, retCode=%#x.`
（2）对于memcpy_s安全函数，若上报用户错误，使用EE1020错误码，错误信息为：
`%s failed. Reason: 标准函数 %s failed, [Errno %s] %s. %s`
其中，第一个%s为当前执行报错的函数，第二个%s为当前的安全函数，即memcpy_s，第三个%s为memcpy_s的返回码，类型为errno，第四个%s为strerror(errno错误码)，第五个%s为`src=%p, dest=%p, dest_max=%u, count=%u.`
（3）对于strcpy_s安全函数，若上报内部错误，错误信息为：
`Falied to call strcpy_s to copy %s, size=%zu,reCode=%d.`
（4）对于sprintf_s安全函数，若上报内部错误，错误信息为：
`Failed to call sprintf_s, count=%d.`
注：其他安全函数同上，"调用XX失败，XX参数为%u,返回值为%d"



### (f) 驱动接口内部已上报结构化错误时外部不重复上报
驱动接口内部通过 `DRV_MALLOC_ERROR_PROCESS`、`COND_RETURN_ERROR_MSG_INNER`、`COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_DRV, ...)` 等方式上报结构化错误时，外部调用只能使用 `RT_LOG()` 或 `COND_RETURN_ERROR` 打印日志，不要重复通过 error_manager 上报结构化错误。

### (g) new/malloc→EE1013
new/malloc失败，统一按照用户错误打印，使用错误码EE1013（`Failed to allocate %s host memory for RTS.`）。
其中 %s 参数填写申请的内存大小，例如 "1024"。

### (h) 不需上报→RT_LOG
不需要错误信息上报的，修改为使用RT_LOG()日志。

### (i) 不修改返回值与业务逻辑
不能修改函数的返回值与业务逻辑。

### (j) 第一现场打印错误日志
如果上报的是内部错误，要分析上下文调用链，找到上报的源头，并打印日志，即第一现场需要打印错误日志。

### (j-2) 流同步超时→EE1002
流同步超时的场景需要上报结构化错误码 EE1002（`Stream synchronize timeout. %s.`），使用 `COND_RETURN_AND_MSG_OUTER(COND, RTERRCODE, ErrorCode::EE1002, "reason描述")` 宏。
注意：不能使用 `RT_LOG_OUTER_MSG_WITH_FUNC`（会额外注入 `__func__` 导致模板参数不匹配，EE1002 只有1个 %s）。

### (k) 队列满/任务投递失败→EE1018
任务投递到流失败的场景（如流任务队列满）需要上报结构化错误码 EE1018（`%s (for delivering tasks to the stream) failed. Reason: %s.`），
使用 `RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1018, "reason描述")` 宏。
此规则是规则(l)的特例，队列满等负荷过高场景优先使用本规则，归为用户类错误。

### (l) 资源不足→内部错误
资源不足（包括OS系统资源、NPU芯片资源）、网络连接异常归为内部错误；(g)是(l)的特例，优先使用(g)

### (m) 日志描述合理性
关注打印的日志描述信息以及错误信息是否合理，是否有语法、单词拼写和标点符号使用的错误。日志描述需遵循以下规范：
- 错误日志以 `"Failed to ..."` 开头，例如 `"Failed to bind SQ and CQ, ..."`。
- 使用完整动词形式，例如 `configure` 而非 `config`，`allocate` 而非 `alloc`。
- 技术缩写统一大写，例如 `SQ`、`CQ`、`SQE`、`CQE`、`NPU`。
- 末尾标点统一使用句号 `.`，不使用感叹号 `!`。

### (n) 参数值无效→EE1003
用户传入的参数值不在合法范围内时（非空指针问题），需要上报结构化错误码 EE1003（`%s failed because value %s for parameter %s is invalid. Expected value: %s.`），优先使用专用宏 `COND_RETURN_AND_MSG_OUTER_WITH_PARAM(COND, RTERRCODE, param, expect)`。当无法使用该宏时（如需要 if/else 判断不同参数），可使用 `RT_LOG_OUTER_MSG_INVALID_PARAM(param, expect)` 替代。典型场景包括：参数值超范围、参数值为0（不允许）、枚举值越界、flag值不合法、参数大小不匹配等。EE1003 关注参数值的取值范围/合法性，与 EE1004（null pointer）互补。
根据上下文和错误场景认真审视一下是否有比使用EE1003更适合的错误码，比如EE1011、EE1012或EE1017。

### (o) 特性不支持→EE1006
特性或功能不支持的场景(以错误码RT_ERROR_FEATURE_NOT_SUPPORT为准)需要上报结构化错误码 EE1006（`%s execution failed because %s is not supported.`），使用 `RT_LOG_OUTER_MSG_WITH_FUNC(ErrorCode::EE1006, description)` 宏。

### (p) 空指针参数→EE1004
用户传入的指针参数为null时，需要上报结构化错误码 EE1004（`%s failed because %s cannot be a NULL pointer.`），使用专用宏 `NULL_PTR_RETURN_MSG_OUTER(PTR, RET_CODE)` 或 `PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE(PTR, RET_CODE)`。EE1004 仅用于用户参数边界校验，不用于内部指针检查。
防御性编程判断优先于空指针参数→EE1004。

### (q) 不重复上报结构化错误，但是不需考虑EE9999重复上报问题
需要分析每个函数的完整调用链，不要重复通过error_manager上报结构化错误。但是如果内部函数先上报了用户类错误或EE9999，上层函数又上报了内部错误EE9999，这种场景不需要整改

### (r) 检查用户类错误非EX9XXX使用的合理性
参考规则b 和规则b-2

### (s) ACL Graph大小写规范
Error Msg日志中涉及aclgraph的描述，统一使用"ACL Graph"大小写格式

### (t) 枚举值参数打印描述
用户错误码上报时，如果参数是枚举值，需要打印枚举的描述信息，而不是直接打印枚举值，以提高错误信息的可读性。

## 备注信息

### error_code.json
`src/dfx/error_manager/error_code.json`中维护error Code、Error Msg。

### 专用宏

以下宏可用于替换不合理的宏：

- COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER_WITH_PARAM
- COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER
- COND_RETURN_EXT_ERRCODE_AND_MSG_INNER
- PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE
- COND_RETURN_AND_MSG_OUTER_WITH_PARAM
- COND_RETURN_AND_MSG_OUTER
- COND_RETURN_AND_MSG_INNER
- ZERO_RETURN_AND_MSG_OUTER

以下宏会上报结构化错误（通过 error_manager）：

- `ERROR_RETURN_MSG_INNER` / `COND_RETURN_ERROR_MSG_INNER` / `ERROR_PROC_RETURN_MSG_INNER` — 上报 EE9999 内部错误
- `NULL_PTR_RETURN_MSG` — 上报 EE9999 内部错误（用于内部空指针检查）

以下宏仅打印日志，不上报结构化错误：

- `ERROR_RETURN` / `COND_RETURN_ERROR` — 仅日志，不上报结构化错误

## Error Message 规则

Error Message是通过aclGetRecentErrMsg()接口获取当前所有的错误信息，相对API的返回值而言，包括最近所有的错误信息，含错误码、问题描述、可能原因及解决方案等。

### 错误分类

Error Message分为用户错误和内部错误，每类用户错误有独立的Error Code，用户错误的Error Message必须能指导用户能自闭环用户问题。

- **用户错误**：Error Code分段 0000~8999
- **内部错误**：Error Code分段 9000~9999

### Error Code 格式

Error Code以6位字符形式体现，例如E10035：

- **第1位**：级别
  - E：错误
  - W：警告
  - I：提示类
- **第2位**：模块
  - 1：GE
  - 2：FE
  - 3：AI CPU
  - 4：TE Fusion
  - 5：Cube算子插件
  - 6：Cube算子
  - 7：Vector算子插件
  - 8：Vector算子
  - B：TBE Pass编译工具
  - C：Auto Tune
  - D：RLTune
  - E：Runtime
  - F：LxFusion
  - G：AOE
  - H：ACL
  - I：HCCL
  - J：HCCP
  - K：Profiling
  - L：Driver
  - M：队列调度
  - N：DVPP
  - O：AMCT
  - P：Dump
  - Z：算子公共错误码和算子API执行接口错误码（例如aclnn类算子API）
- **后4位**：错误码编号
  - 0000~8999：用户类错误
  - 9000~9999：内部错误码

### 用户类错误定义

用户类错误是指由用户使用不当引起的错误，以及用户可感知的错误，包括：

1. **参数错误**：环境变量配置不正确、权限问题等
2. **特性不支持**：包括算子规格（算子类型、format/Dtype/shape/attr）不支持、芯片不支持某特性等
3. **负荷过高**：造成的临时可恢复的异常，例如队列满
4. **混合原因**：某类错误既可能是用户原因也可能是CANN内部原因造成，报独立的用户错误码，solution要给出排查流程或对应的资料链接

### 内部错误定义

内部错误包括：

1. **资源不足**：包括OS系统资源、NPU芯片资源
2. **网络连接异常**
3. **创建资源失败**

### 特殊规则

从device上报的内部错误如果无法从device上报具体的Error Message描述，可以定义独立的9XXX错误码，以便Error Manager根据Error Code映射出预定义的Error Message。
