# 9_multistream_sync_memory

## 描述
本样例会触发两个线程，一个线程A等待指定内存中的数据满足一定条件后解除阻塞，一个线程B向指定内存中写入数据，在线程B写入满足条件的数据之前线程A将持续阻塞。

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
    - 调用aclrtValueWait接口等待指定内存中的数据满足一定条件后解除阻塞。
    - 调用aclrtValueWrite接口向指定内存中写数据。
    - 调用aclrtMalloc接口申请Device上的内存。
    - 调用aclrtFree接口释放Device上的内存。
- 数据传输
    - 调用aclrtMemcpy接口通过内存复制的方式实现数据传输。

## 示例输出

```text
[INFO]  Allocate memory on the device successfully
[INFO]  Create Stream A successfully
[INFO]  Create Stream B successfully
[INFO]  Stream A: wait for data at virtual memory = 0x... to meet the condition
[INFO]  Start writing to file/flag.txt
[INFO]  Flag value after the writing thread starts: 123
[INFO]  Stream B: write data at virtual memory = 0x...
[INFO]  Stream B: the data in the specified memory has met the condition, all tasks are complete
[INFO]  Stream A: the data in the specified memory has met the condition, all tasks are complete
[INFO]  Flag value read by the waiting thread: 123
```

## 已知 issue

暂无。
