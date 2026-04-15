## 1_ipc_notify_withoutpid

## 描述
本样例演示两个进程在两个设备之间共享 IPC Notify，并关闭进程白名单校验，实现跨进程任务同步。

## 产品支持情况

本样例在以下产品上的支持情况如下：

| 产品 | 是否支持 |
| --- | --- |
| Atlas A3 训练系列产品/Atlas A3 推理系列产品 | √ |
| Atlas A2 训练系列产品/Atlas A2 推理系列产品 | √ |

## 说明

本样例默认使用当前进程可见设备中的 `device 0` 和 `device 1`。运行前要求：

- 当前环境至少可见 2 张设备。
- `device 0` 与 `device 1` 之间支持 peer access。
- 当前环境支持 IPC Notify 相关能力。

如果当前环境不满足上述条件，样例会打印 `WARN` 并跳过运行；这种场景表示环境前置条件不满足，不表示样例执行成功。

## 编译运行
- 环境准备以及环境变量配置详情请见 `example` 目录下的 [README](../../../README.md)。

运行步骤如下：

```bash
# ${install_root} 替换为 CANN 安装根目录，默认安装在 /usr/local/Ascend 目录
source ${install_root}/cann/set_env.sh
export ASCEND_INSTALL_PATH=${install_root}/cann

# ${ascend_name} 替换为昇腾 AI 处理器的型号，例如 ascend910b3
export SOC_VERSION=${ascend_name}

# ${cmake_path} 替换为 ascendc.cmake 所在目录
export ASCENDC_CMAKE_DIR=${cmake_path}

# 编译运行
bash run.sh
```

## CANN RUNTIME API

在该 Sample 中，涉及的关键功能点及其关键接口如下所示：

- 初始化与资源管理
  - `aclInit` / `aclFinalize`
- Device 管理
  - `aclrtGetDeviceCount`
  - `aclrtSetDevice` / `aclrtResetDeviceForce`
  - `aclrtDeviceCanAccessPeer`
  - `aclrtDeviceEnablePeerAccess` / `aclrtDeviceDisablePeerAccess`
- Stream 管理
  - `aclrtCreateStream` / `aclrtDestroyStreamForce`
  - `aclrtSynchronizeStream`
- 内存与 IPC 共享
  - `aclrtMalloc` / `aclrtFree`
  - `aclrtIpcMemGetExportKey`
  - `aclrtIpcMemImportByKey`
  - `aclrtIpcMemClose`
- Notify 管理
  - `aclrtCreateNotify` / `aclrtDestroyNotify`
  - `aclrtNotifyGetExportKey`
  - `aclrtNotifyImportByKey`
  - `aclrtWaitAndResetNotify`
  - `aclrtRecordNotify`

## 运行结果

当环境满足前置条件时，`run.sh` 会在 `proc_a` 和 `proc_b` 都成功退出、且 `Source data` 与 `Destination data` 一致时打印成功信息，例如：

```text
[SUCCESS] IPC notify for task synchronization is successful. Values at source and destination are equal: 123
```

当环境不满足前置条件时，日志会出现 `Skip ipc_notify_withoutpid sample`，`run.sh` 会输出 `WARN`，表示样例被跳过而不是执行成功。

## 已知issue

暂无。
