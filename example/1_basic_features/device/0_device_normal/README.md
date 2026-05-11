# 0_device_normal

## 描述

本样例展示 CANN Runtime Device 管理的基础使用流程，包括初始化、指定 Device、创建 Stream、执行 `aclnnAdd` 向量加法算子、同步等待任务完成以及释放资源。

## 产品支持情况

本样例支持以下产品：

| 产品 | 是否支持 |
| --- | --- |
| Ascend 950PR/Ascend 950DT | √ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

## 编译运行

环境安装详情以及运行详情请见 example 目录下的 [README](../../../README.md)。

## CANN RUNTIME API

在该 Sample 中，涉及的关键功能点及其关键接口如下所示：

- 初始化
    - 调用 `aclInit` 接口进行初始化配置。
    - 调用 `aclFinalize` 接口实现去初始化。
- Device 管理
    - 调用 `aclrtSetDevice` 接口指定用于运算的 Device。
    - 调用 `aclrtSynchronizeDevice` 接口阻塞等待正在运算中的 Device 完成运算。
    - 调用 `aclrtResetDeviceForce` 接口强制复位当前运算的 Device，回收 Device 上的资源。
- Stream 管理
    - 调用 `aclrtCreateStream` 接口创建 Stream。
    - 调用 `aclrtSynchronizeStream` 接口阻塞等待 Stream 上任务完成。
    - 调用 `aclrtDestroyStream` 接口销毁 Stream。
- 内存管理
    - 调用 `aclrtMalloc` 接口申请 Device 上的内存。
    - 调用 `aclrtFree` 接口释放 Device 上的内存。
- 数据传输
    - 调用 `aclrtMemcpy` 接口通过内存复制的方式实现数据传输。
- 算子执行
    - 调用 `aclnnAddGetWorkspaceSize` 接口获取 `aclnnAdd` 算子执行所需的 workspace 信息。
    - 调用 `aclnnAdd` 接口执行向量加法算子。

## 示例输出

```text
[INFO]: Current compile soc version is ...
...
[INFO]  Start to run device_normal sample.
[INFO]  result[0] is: 1.200000
[INFO]  result[1] is: 2.200000
[INFO]  result[2] is: 3.200000
[INFO]  result[3] is: 5.400000
[INFO]  result[4] is: 6.400000
[INFO]  result[5] is: 7.400000
[INFO]  result[6] is: 9.600000
[INFO]  result[7] is: 10.600000
[INFO]  Run the device_normal sample successfully.
```

## 已知 issue

暂无。
