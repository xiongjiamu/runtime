# aclrtLaunchKernelWithConfig

## 产品支持情况


| 产品 | 是否支持 |
| --- | --- |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

## 功能说明

指定任务下发的配置信息，并启动对应算子的计算任务。异步接口。

若使用本接口下发AI Core算子的计算任务，需配套使用[aclrtBinaryLoadFromFile](aclrtBinaryLoadFromFile.md)接口加载并解析算子二进制文件。

## 函数原型

```
aclError aclrtLaunchKernelWithConfig(aclrtFuncHandle funcHandle, uint32_t numBlocks, aclrtStream stream, aclrtLaunchKernelCfg *cfg, aclrtArgsHandle argsHandle, void *reserve)
```

## 参数说明


| 参数名 | 输入/输出 | 说明 |
| --- | --- | --- |
| funcHandle | 输入 | 核函数句柄。 |
| numBlocks | 输入 | 指定核函数将会在几个 AI Core 上并行执行。取值范围为 [1, 设备最大 AI Core 数]。<br>设备的 AI Core 数量可通过 [aclrtGetDeviceCapability](aclrtGetDeviceCapability.md) 接口查询。<br>若核函数内部使用 `AscendC::GetBlockIdx()` 进行数据分片，则 numBlocks 应与核函数中的分片逻辑一致。<br>示例中 `numBlocks = 8` 对应核函数将数据平均分配到 8 个 AI Core 上处理。 |
| stream | 输入 | 指定执行任务的Stream。 |
| cfg | 输入 | 任务下发的配置信息。<br>不指定配置时，此处可传NULL。 |
| argsHandle | 输入 | 参数列表句柄。 |
| reserve | 输入 | 预留参数。当前固定传NULL。 |

## 返回值说明

返回0表示成功，返回其他值表示失败，请参见[aclError](aclError.md)。

## 参考资源

下表的几个接口都用于启用对应算子的计算任务，但功能和使用方式有所不同：


| 接口 | 核函数参数值的传入方式 | 核函数参数值的存放位置 | 是否可指定任务下发的配置信息 |
| --- | --- | --- | --- |
| [aclrtLaunchKernel](aclrtLaunchKernel.md) | 在接口中指定存放核函数所有入参数据的Device内存地址指针 | Device内存 | 否 |
| [aclrtLaunchKernelV2](aclrtLaunchKernelV2.md) | 在接口中指定存放核函数所有入参数据的Device内存地址指针 | Device内存 | 是 |
| [aclrtLaunchKernelWithConfig](aclrtLaunchKernelWithConfig.md) | 在接口中指定参数列表句柄aclrtArgsHandle | Host内存 | 是 |
| [aclrtLaunchKernelWithHostArgs](aclrtLaunchKernelWithHostArgs.md) | 在接口中指定存放核函数所有入参数据的Host内存地址指针 | Host内存 | 是 |

## 调用示例

```cpp
#include "acl/acl.h"

// 前置步骤：
// 1. 已通过 aclrtBinaryGetFunction 获取 funcHandle
// 2. 已通过 aclrtKernelArgsInit + aclrtKernelArgsAppend + aclrtKernelArgsFinalize
//    组装参数列表 argsHandle

// 并行核数：需与核函数中的数据分片逻辑一致
// 可通过 aclrtGetDeviceCapability 查询设备的 AI Core 数量
uint32_t blockDim = 8;
aclError ret = aclrtLaunchKernelWithConfig(funcHandle, blockDim, stream,
                                           nullptr, argsHandle, nullptr);

// 等待计算完成
aclrtSynchronizeStream(stream);
```

> 完整的端到端示例请参见 [example/kernel/0_launch_kernel](../../example/kernel/0_launch_kernel/)。
> 参数组装流程请参见 [概念及使用说明](概念及使用说明.md)。

