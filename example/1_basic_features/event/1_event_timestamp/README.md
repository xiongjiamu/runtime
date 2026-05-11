# 1_event_timestamp

## 描述
本样例展示了Event计时的功能，既可以记录时间帧，还可以计算时间差。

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
- Context管理
    - 调用aclrtCreateContext接口创建Context。
    - 调用aclrtDestroyContext接口销毁Context。
- Stream管理
    - 调用aclrtCreateStream接口创建Stream。
    - 调用aclrtSynchronizeStream可以阻塞等待Stream上任务的完成。
    - 调用aclrtSetStreamFailureMode可以设置Stream执行任务遇到错误的操作，默认为遇错继续，可以设置为遇错即停。
    - 调用aclrtDestroyStreamForce接口强制销毁Stream。
- Event管理
    - 调用aclrtCreateEvent接口创建Event。
    - 调用aclrtRecordEvent接口记录Event。
    - 调用aclrtEventGetTimestamp接口获取Event记录时的时间戳。
    - 调用aclrtEventElapsedTime接口获取两个记录的Event之间的耗时。
    - 调用aclrtDestroyEvent接口销毁Event。
- 内存管理
    - 调用aclrtMalloc接口申请Device上的内存。
    - 调用aclrtFree接口释放Device上的内存。
- 数据传输
    - 调用aclrtMemcpy接口通过内存复制的方式实现数据传输。

## 示例输出

```text
[INFO]  Begin a short task.
[INFO]  After completing the short task, the answer is 0.
[INFO]  After synchronize, check the time.
[INFO]  Start event timestamp: ...
[INFO]  End event timestamp: ...
[INFO]  The short task consume time ... ms.
[INFO]  Begin a short task.
[INFO]  After completing the long task, the answer is 1.
[INFO]  After synchronize, check the time.
[INFO]  Start event timestamp: ...
[INFO]  End event timestamp: ...
[INFO]  The short task consume time ... ms.
[INFO]  Resource cleanup completed.
```

## 已知 issue

暂无。
