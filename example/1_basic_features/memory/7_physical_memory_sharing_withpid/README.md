# 7_physical_memory_sharing_withpid

## 描述
本样例展示了同一个Device、两个进程间的物理内存共享，但在共享内存时启用进程白名单校验。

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
    - 调用aclrtDestroyStreamForce接口强制销毁Stream，丢弃所有任务。
- 内存管理
    - 调用aclrtMemGetAllocationGranularity查询内存申请粒度。
    - 调用aclrtMallocPhysical申请Device物理内存，并返回一个物理内存handle。
    - 调用aclrtReserveMemAddress预留虚拟内存。
    - 调用aclrtMapMem将虚拟内存映射到物理内存。
    - 调用aclrtMemSetAccess设置虚拟内存的访问权限。
    - 调用aclrtMemExportToShareableHandle将通过aclrtMallocPhysical接口获取到的物理内存handle导出。
    - 调用aclrtMemSetPidToShareableHandle设置共享内存的进程白名单。
    - 调用aclrtUnmapMem取消虚拟内存与物理内存之间的映射关系。
    - 调用aclrtReleaseMemAddress释放通过aclrtReserveMemAddress接口申请的虚拟内存。
    - 调用aclrtFreePhysical释放通过aclrtMallocPhysical接口申请的物理内存。
    - 调用aclrtDeviceGetBareTgid获取当前进程的进程ID。
    - 调用aclrtMemImportFromShareableHandle在本进程中获取shareableHandle里的信息，并返回本进程中的handle。
    - 调用aclrtMallocHost接口申请Host上的内存。
    - 调用aclrtFreeHost接口释放Host上的内存。
- 数据传输
    - 调用aclrtMemcpy接口通过内存复制的方式实现数据传输。

## 示例输出

进程 A 典型输出如下：

```text
[INFO]  Process A: allocate physical memory successfully
[INFO]  Process A: reserve virtual memory successfully
[INFO]  Process A: export a shareable handle successfully, shareable handle = ...
[INFO]  Process A: add Process B to the whitelist successfully
CANN Version: 1.0.0, TimeStamp: ...
Source data: 123
[INFO]  Process A: receive the completion signal from Process B, completion signal = 1
[INFO]  Process A: release the virtual and physical memory successfully
```

进程 B 典型输出如下：

```text
[INFO]  Process B: get Process B's pid successfully
[INFO]  Process B: get a shareable handle successfully, shareable handle = ...
[INFO]  Process B: map virtual memory address to physical memory handle
[INFO]  Process B: copy memory from device address 0x... to host address 0x...
[INFO]  Destination data: 123
[INFO]  Process B: complete physical memory sharing
[INFO]  Process B: release the virtual and physical memory successfully
```

## 已知 issue

暂无。
