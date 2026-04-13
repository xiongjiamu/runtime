# Error Message 整改需求规范

## 需求背景

CANN异常场景下返回的Error Msg信息内容可读性较差，导致用户难以理解，需要对返回的错误信息进行优化。

## 需求定义

errTitle按照新的错误码分类，按照Error msg规范整改error Code，并优化Error Msg的具体描述：
1、用户类错误码errTitle重分类：按照新的错误码分类修改errorTitle
2、根据以下要求排查并优化error msg的具体描述

## 整改要求

### (a) 用户类错误非EH9999
用户类错误采用非EH9999的错误码，Error Msg的描述要能指导用户自闭环问题，语言言简意赅，不能存在语法错误。

### (b) 用户原因→非EH9999
可能由用户使用不当引起的错误，要上报用户类错误，即非EH9999的错误码；排查上报EH9999错误码的场景是否可能是用户原因导致的，若是则整改为用户类错误。
目前在`src/dfx/error_manager/error_code.json`已经定义的ACL用户错误有EH0001、EH0002、EH0003、EH0004、EH0005、EH0006、EH0007、EH0008、EH0009、EH0010、EH0011、EH0012、EH0013、EH0014，如果是用户类错误，优先使用已定义的错误码，如果已定义的错误码不适合，考虑新增错误码。

### (b-2) ACL输入参数非法整改原则
当前ACL输入参数非法有多个Error Code,有EH0001、EH0007、EH0008、EH0009、EH0013、EH0014，整改原则如下：
（1）EH0001只在兜底场景下使用，整改完成后原则上ACL模块的报错不应该触发上报EH0001。
（2）EH0002/EH0008 Invalid_Argument_Null_Pointer空指针属于特定场景，若场景匹配则优先使用。
（3）通用的输入参数非法场景：优先使用EH0007,输出输入的非法值及期望的正确值；其次使用EH0009,无法给出期望值，通过Reason描述参数非法的原因（新增Reason描述要评审和翻译）；再其次使用EH0013,无法给出参数的具体输入值，通过Reason描述参数非法的原因；最后使用EH0014，用于安全函数失败场景。
（4）请根据上下文（输入值、期望值）重新审视使用EH0007、EH0009、EH0013哪个更适合当前场景。

### (c) 内部错误→EH9999
非用户使用不当引起的错误，要上报内部错误，即EH9999的错误码，内部错误码分类由模块自己定义。

### (d) 宏合理性
检查使用的宏是否合理，优先使用专用的宏来替换，如果没有合适的专用宏，也不要强制手动拆分，首先要先分析当前宏的合理性，如果不合理且没有替代的宏可用，需要给出建议。
请参考ACL错误处理宏的使用说明文档来检查使用的宏是否合理。

### (e) 标准库函数
对于memcpy_s等安全函数，若入参全部为内部参数，上报内部错误，若入参有任意一个为用户传入的参数，上报用户错误。
（1）对于memcpy_s安全函数，若上报内部错误，错误信息为：
`Failed to call memcpy_s to copy paramBufDesc.bufInfo, src=%p, dest=%p, dest_max=%u, count=%u, retCode=%#x.`
（2）对于memcpy_s安全函数，若上报用户错误，使用EH0014错误码，错误信息为：
`%s failed. Reason: standard function %s failed, [Errno %s] %s. %s`
其中，第一个%s为当前执行报错的函数，第二个%s为当前的安全函数，即memcpy_s，第三个%s为memcpy_s的返回码，类型为errno，第四个%s为strerror(errno错误码)，第五个%s为`src=%p, dest=%p, dest_max=%u, count=%u.`
（3）对于strcpy_s安全函数，若上报内部错误，错误信息为：
`Failed to call strcpy_s to copy %s, size=%zu, retCode=%d.`
（4）对于sprintf_s安全函数，若上报内部错误，错误信息为：
`Failed to call sprintf_s, count=%d.`
注：其他安全函数同上，"Failed to call XX, XX参数为%u, retCode=%d."
还有文件类操作比如 mmRealPath is_open等
### (f) 驱动接口内部已上报结构化错误时外部不重复上报
驱动接口内部通过驱动内部方式上报结构化错误时，外部调用只能使用 `ACL_LOG_ERROR()` 打印日志，不要重复通过 error_manager 上报结构化错误。

### (g) new/malloc→EH0010
new/malloc失败，统一按照用户错误打印，使用错误码EH0010（`Failed to allocate %s host memory for ACL.`）。
其中 %s 参数填写申请的内存大小，例如 "1024"。

### (h) 不需上报→ACL_LOG_ERROR
不需要错误信息上报的，修改为使用ACL_LOG_ERROR()日志。

### (i) 不修改返回值与业务逻辑
不能修改函数的返回值与业务逻辑。

### (j) 第一现场打印错误日志
如果上报的是内部错误，要分析上下文调用链，找到上报的源头，并打印日志，即第一现场需要打印错误日志。

### (k) 防御性编程判断
根据整个上下文调用链确认是不是防御性编程，所谓防御性编程是指上层已经拦截了该异常，理论上不会出现的场景，如果是防御性编程，不需要上报结构化错误，只需要使用ACL_LOG_ERROR()打印错误日志。

### (l) 资源不足→内部错误
资源不足（包括OS系统资源、NPU芯片资源）、网络连接异常、创建资源失败归为内部错误；(g)是(l)的特例，优先使用(g)

### (m) 日志描述合理性
关注打印的日志描述信息以及错误信息是否合理，是否有语法、单词拼写和标点符号使用的错误。日志描述需遵循以下规范：
- 错误日志以 `"Failed to ..."` 开头，例如 `"Failed to bind SQ and CQ, ..."`。
- 使用完整动词形式，例如 `configure` 而非 `config`，`allocate` 而非 `alloc`。
- 技术缩写统一大写，例如 `SQ`、`CQ`、`SQE`、`CQE`、`NPU`。
- 末尾标点统一使用句号 `.`，不使用感叹号 `!`。

### (n) 参数值无效→EH0007
用户传入的参数值不在合法范围内时（非空指针问题），需要上报结构化错误码 EH0007（`%s failed because value %s for parameter %s is invalid. Expected value: %s.`）。典型场景包括：参数值超范围、参数值为0（不允许）、枚举值越界、flag值不合法、参数大小不匹配等。EH0007 关注参数值的取值范围/合法性，与 EH0002/EH0008（null pointer）互补。

### (o) 特性不支持→EH0006/EH0011/EH0012
特性或功能不支持的场景需要上报结构化错误码：
- EH0006（`%s is not supported. Reason: %s.`）：用于简单的不支持场景
- EH0011（`The current system or device does not support %s.`）：用于系统或设备不支持场景
- EH0012（`%s execution failed because %s is not supported.`）：用于执行失败且明确不支持类型场景

### (p) 空指针参数→EH0002/EH0008
用户传入的指针参数为null时，需要上报结构化错误码：
- EH0002（`Argument [%s] must not be null.`）：用于简单空指针检查
- EH0008（`%s failed because %s cannot be a NULL pointer.`）：用于函数执行失败且明确空指针场景
EH0002/EH0008 仅用于用户参数边界校验，不用于内部指针检查。
防御性编程判断优先于空指针参数→EH0002/EH0008。

### (q) 不重复上报结构化错误，但是不需考虑EH9999重复上报问题
需要分析每个函数的完整调用链，不要重复通过error_manager上报结构化错误。但是如果内部函数先上报了用户类错误或EH9999，上层函数又上报了内部错误EH9999，这种场景不需要整改

### (r) 检查用户类错误非EH9999使用的合理性
参考规则b 和规则b-2

### (s) ACL Graph大小写规范
Error Msg日志中涉及aclgraph的描述，统一使用"ACL Graph"大小写格式

### (t) 枚举值参数打印描述
用户错误码上报时，如果参数是枚举值，需要打印枚举的描述信息，而不是直接打印枚举值，以提高错误信息的可读性。

### (u) 出错打印的是非Error日志，不做ErrMsg上报
出错时没有打印Error日志，不做ErrMsg整改
## 备注信息

### error_code.json
`src/dfx/error_manager/error_code.json`中维护error Code、Error Msg。

### 专用宏
ACL错误处理宏定义在ACL模块相关头文件中，可用于替换不合理的宏。

以下宏会上报结构化错误（通过 error_manager）：
- ACL_ERROR_RETURN_MSG_INNER — 上报 EH9999 内部错误
- ACL_NULL_PTR_RETURN_MSG — 上报 EH9999 内部错误（用于内部空指针检查）

以下宏仅打印日志，不上报结构化错误：
- ACL_LOG_ERROR — 仅日志，不上报结构化错误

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