# aclrtKernelArgsFinalize

## 产品支持情况


| 产品 | 是否支持 |
| --- | --- |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

## 功能说明

在所有参数追加完成后，调用本接口以标识参数组装完毕。

## 函数原型

```
aclError aclrtKernelArgsFinalize(aclrtArgsHandle argsHandle)
```

## 参数说明


| 参数名 | 输入/输出 | 说明 |
| --- | --- | --- |
| argsHandle | 输入 | 参数列表句柄。 |

## 返回值说明

返回0表示成功，返回其他值表示失败，请参见[aclError](aclError.md)。

## 约束说明

-   调用本接口后，也支持继续调用[aclrtKernelArgsParaUpdate](aclrtKernelArgsParaUpdate.md)接口更新参数值，更新之后，需要再调用一次本接口。

## 调用示例

```cpp
#include "acl/acl.h"

// 前置步骤：
// 1. 已通过 aclrtKernelArgsInit 初始化参数列表 argsHandle
// 2. 已通过 aclrtKernelArgsAppend 按顺序追加所有参数

// 标识参数组装完毕
aclError ret = aclrtKernelArgsFinalize(argsHandle);

// 后续可调用 aclrtLaunchKernelWithConfig 启动计算任务
```

> 完整的端到端示例请参见 [example/kernel/0_launch_kernel](../../example/kernel/0_launch_kernel/)。
> 参数组装完整流程请参见 [概念及使用说明](概念及使用说明.md)。

