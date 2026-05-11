# 12_cross_server_physical_memory_sharing_withoutpid

## 描述
本样例展示了 aclrtMemExportToShareableHandleV2 和 aclrtMemImportFromShareableHandleV2 接口实现跨机物理内存共享，在内存共享时关闭进程白名单校验。

## 产品支持情况

本样例支持以下产品：

| 产品 | 是否支持 |
| --- | --- |
| Ascend 950PR/Ascend 950DT | ☓ |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |

## 说明

本样例依赖跨服务器共享句柄能力以及两台服务器之间的网络互通。若当前环境不支持跨服务器共享句柄，`aclrtMemExportToShareableHandleV2` 可能返回 `207000`。

## 编译运行

本样例需在两台已完成环境配置且网络互通的服务器上分别运行。

  1.设置环境变量。

```bash
# ${install_root} 替换为 CANN 安装根目录，默认安装在`/usr/local/Ascend`目录
source ${install_root}/cann/set_env.sh
export ASCEND_INSTALL_PATH=${install_root}/cann

# ${ascend_name} 替换为昇腾AI处理器的型号，查询方法如下：
# 针对Atlas A3 训练系列产品/Atlas A3 推理系列产品，在安装AI处理器的服务器执行npu-smi info -t board -i id -c chip_id命令进行查询，获取Chip Name和NPU Name信息，实际配置值为Chip Name_NPU Name。例如Chip Name取值为Ascendxxx，NPU Name取值为1234，实际配置值为Ascendxxx_1234。其中：
# -id：设备id，通过npu-smi info -l命令查出的NPU ID即为设备id。
# -chip_id：芯片id，通过npu-smi info -m命令查出的Chip ID即为芯片id。
export SOC_VERSION=${ascend_name}
```

  2.下载样例代码并上传至安装CANN软件的环境，切换到样例目录。

```bash
cd ${git_clone_path}/example/1_basic_features/memory/12_cross_server_physical_memory_sharing_withoutpid
```

  3.执行以下命令运行样例。

服务端服务器执行：

```bash
# 执行脚本后按提示输入监听端口，默认端口为8888。
bash run_server.sh
```

客户端服务器执行：

```bash
# 执行脚本后按提示输入服务端IP地址和端口，端口需与服务端监听端口保持一致。
bash run_client.sh
```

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
    - 调用aclrtMemExportToShareableHandleV2将通过aclrtMallocPhysical接口获取到的物理内存handle导出为跨服务器可共享的句柄。
    - 调用aclrtMemImportFromShareableHandleV2在本进程中获取shareableHandle里的信息，并返回本进程中的handle。
    - 调用aclrtUnmapMem取消虚拟内存与物理内存之间的映射关系。
    - 调用aclrtReleaseMemAddress释放通过aclrtReserveMemAddress接口申请的虚拟内存。
    - 调用aclrtFreePhysical释放通过aclrtMallocPhysical接口申请的物理内存。

## 示例输出

服务端典型输出如下：

```text
[INFO]: Current compile soc version is ...
[INFO]: Running server on port ...
[INFO]  Server: get memory allocation granularity successfully, granularity = ...
[INFO]  Server: allocate physical memory successfully
[INFO]  Server: reserve virtual memory successfully
[INFO]  Server: export shareable handle successfully
[INFO]  Server: listening on port ...
[INFO]  Server: send ipc message successfully, size = ...
[INFO]  Server: receive ipc message successfully, flag = 1
[INFO]  Server: ipc close successfully
[INFO]  Server: released memory successfully
[SUCCESS] Server completed successfully.
```

客户端典型输出如下：

```text
[INFO]: Current compile soc version is ...
[INFO]: Running client connecting to ...
[INFO]  Client: send connection message successfully
[INFO]  Client: import shareable handle successfully
[INFO]  Client: reserve virtual memory successfully
[INFO]  Client: map virtual memory address to physical memory handle
[INFO]  Client: released memory successfully
[SUCCESS] Client completed successfully
```

## 已知 issue

暂无。
