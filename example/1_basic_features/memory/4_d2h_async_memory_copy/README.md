# 4_d2h_async_memory_copy

## 描述
本样例展示了Device到Host的内存复制，使用aclrtMemcpyAsync内存复制接口。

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
    - 调用aclInit接口初始化AscendCL配置。
    - 调用aclFinalize接口实现AscendCL去初始化。
- Device管理
    - 调用aclrtSetDevice接口指定用于运算的Device。
    - 调用aclrtResetDeviceForce接口强制复位当前运算的Device，回收Device上的资源。
- Stream管理
    - 调用aclrtCreateStream接口创建Stream。
    - 调用aclrtSynchronizeStream可以阻塞等待Stream上任务的完成。
    - 调用aclrtDestroyStreamForce接口强制销毁Stream，丢弃所有任务。
- 内存管理
    - 调用aclrtMallocHost接口申请Host上的内存。
    - 调用aclrtMalloc接口申请Device上的内存。
    - 调用aclrtFreeHost接口释放Host上的内存。
    - 调用aclrtFree接口释放Device上的内存。
- 数据传输
    - 调用aclrtMemcpyAsync接口通过内存复制的方式实现Device-to-Host数据传输。

## 示例输出

```text
[INFO]  Allocate memory on the host memory 0x... successfully
[INFO]  Allocate memory on the device memory 0x... successfully
[INFO]  Write the data 123 to the virtual memory 0x...
[INFO]  Copy memory from memory 0x... to memory 0x...
[INFO]  Destination data: 123
CANN Version: 1.0.0, TimeStamp: ...
Source data: 123
```

## 已知 issue

暂无。
