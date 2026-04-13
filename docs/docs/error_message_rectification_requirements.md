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

### (c) 内部错误→EX9XXX
内部原因导致的错误上报EX9XXX的错误码，内部错误码分类由模块自己定义。

### (d) 宏合理性
检查使用的宏是否合理，如果不合理，使用专用的宏来替换，如果没有合适的专用宏，也不要强制手动拆分，首先要先分析当前宏的合理性，如果不合理且没有替待的宏可用，需要给出建议。

### (e) memcpy_s 安全函数
对于memcpy_s等安全函数，若入参为内部参数，上报内部错误，若入参为用户传入的错误，使用EE1001错误码。

### (f) 驱动接口 DRV_MALLOC_ERROR_PROCESS
驱动接口报错调用 DRV_MALLOC_ERROR_PROCESS，外部调用只能使用RT_LOG()打印日志。

### (g) new/malloc→EE1012
new/malloc失败，统一按照外部错误打印，使用错误码EE1012。

### (h) 不需上报→RT_LOG
不需要错误信息上报的，修改为使用RT_LOG()日志。

### (i) 不修改返回值与业务逻辑
不能修改函数的返回值与业务逻辑。

### (j) 第一现场打印错误日志
上报内部错误的源头需要打印日志，即第一现场需要打印错误日志。

### (k) 防御性编程判断
根据整个上下文调用链确认是不是防御性编程，所谓防御性编程是指上层已经拦截了该异常，理论上不会出现的场景，如果是防御性编程，不需要上报结构化错误，只需要使用RT_LOG()打印错误日志。

### (l) 资源不足→内部错误
资源不足（包括OS系统资源、NPU芯片资源）、网络连接异常、创建资源失败归为内部错误。

### (m) 日志描述合理性
关注打印的日志描述信息是否合理。

### (n) 不重复上报结构化错误
需要分析每个函数的完整调用链，不要重复通过error_manager上报结构化错误。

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
- COND_RETURN_AND_MSG_OUTER
- ZERO_RETURN_AND_MSG_OUTER
- COND_RETURN_AND_MSG_INNER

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
