# 0_simple_callback

## 描述
本样例展示了如何通过两条独立的 Stream 分别演示 `aclrtLaunchCallback` 与 `aclrtLaunchHostFunc` 的执行行为。其中，Report callback 在用户订阅的线程中执行，HostFunc callback 由 Runtime 管理的回调线程执行。

## 产品支持情况

本样例关键接口在不同产品上的支持情况如下：

| 接口 | Atlas A3 训练系列产品/Atlas A3 推理系列产品 | Atlas A2 训练系列产品/Atlas A2 推理系列产品 |
| --- | --- | --- |
| aclrtSubscribeReport | √ | √ |
| aclrtProcessReport | √ | √ |
| aclrtUnSubscribeReport | √ | √ |
| aclrtLaunchCallback | √ | √ |
| aclrtLaunchHostFunc | √ | √ |

## 说明

`aclrtLaunchCallback` 配套的 `aclrtSubscribeReport` / `aclrtProcessReport` 机制，与 `aclrtLaunchHostFunc` 属于两套不同的 callback 机制。对于同一条 Stream，这两套机制不能混用。

因此本样例使用两条独立 Stream：

- report stream：用于 `aclrtSubscribeReport` + `aclrtLaunchCallback`
- hostfunc stream：用于 `aclrtLaunchHostFunc`

## 编译运行
环境安装详情以及运行详情请见 example 目录下的 [README](../../../README.md)。

运行步骤如下：

```bash
# ${install_root} 替换为 CANN 安装根目录，默认安装在`/usr/local/Ascend`目录
source ${install_root}/cann/set_env.sh
export ASCEND_INSTALL_PATH=${install_root}/cann

# ${ascend_name} 替换为昇腾AI处理器的型号，可通过 npu-smi info 查看 Name 字段并去掉空格获得，例如 ascend910b3
export SOC_VERSION=${ascend_name}

# 部分样例中涉及调用AscendC算子，需配置AscendC编译器ascendc.cmake所在的路径，如 ${install_root}/cann/aarch64-linux/tikcpp/ascendc_kernel_cmake
# 可在CANN包安装路径下查找ascendc_kernel_cmake，例如find ./ -name ascendc_kernel_cmake，并将${cmake_path}替换为ascendc_kernel_cmake所在路径
export ASCENDC_CMAKE_DIR=${cmake_path}

# 编译运行
bash run.sh
```

## CANN RUNTIME API
在该 Sample 中，涉及的关键功能点及其关键接口如下：
- 初始化与资源管理
  - `aclInit` / `aclFinalize`
  - `aclrtSetDevice` / `aclrtResetDeviceForce`
  - `aclrtCreateContext` / `aclrtDestroyContext`
  - `aclrtCreateStream` / `aclrtDestroyStreamForce`
  - `aclrtSetStreamFailureMode`
- 控制回调
  - `aclrtSubscribeReport` / `aclrtProcessReport` / `aclrtUnSubscribeReport`
  - `aclrtLaunchCallback`
  - `aclrtLaunchHostFunc`
- 内存与数据传输
  - `aclrtMalloc` / `aclrtFree`
  - `aclrtMemcpy`
  - `aclrtSynchronizeStream`

## 运行结果

样例会打印主线程、Report 回调线程以及 HostFunc callback 的执行日志。线程 ID 每次运行都会不同，典型输出如下：

```text
[INFO]  The main thread id is 140220456003392
[INFO]  The created report thread id is 140220455773888
[INFO]  The subscribed report callback user thread id is 140220455773888
[INFO]  After begin tasks, launch one hostfunc on the dedicated hostfunc stream and five callbacks on the report stream.
[INFO]  Report callback thread id is 140220455773888
[INFO]  This callback before task, result: user data is: 520.
[INFO]  Hostfunc callback thread id is 140220447381184
[INFO]  Hostfunc executed in runtime-managed callback thread, user data is: 520.
[INFO]  Report callback thread id is 140220455773888
[INFO]  This callback after task and loop five times, result: user data is: 520.
[INFO]  ...
[INFO]  After assigning the hostfunc stream task, the current int is: 1.
[INFO]  After assigning the report stream task, the current int is: 1.
[INFO]  Report callback thread exit
[INFO]  Run the simple_callback sample successfully.
```

## 已知 issue

暂无。
