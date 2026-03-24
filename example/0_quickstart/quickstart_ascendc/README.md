# Quick Start — 自定义核函数路径

## 概述

本示例是使用 Runtime 接口的快速入门示例，展示了**自定义核函数路径**的完整流程：编写 AscendC 核函数 → 编译为二进制 → Runtime 加载并执行。

与 [aclnn 预置算子 quickstart](../quickstart_aclnn/) 不同，本示例不依赖预置算子库，而是直接加载用户编写的核函数二进制，适用于需要定制计算逻辑的场景。

本示例使用一个简单的 Add 核函数（`z = x + y`，逐元素半精度加法）作为演示。

## 两种计算路径对比

| | aclnn 预置算子路径 | 自定义核函数路径（本示例） |
|---|---|---|
| **适用场景** | 所需算子已在 aclnn 库中预置 | 需要定制计算逻辑，或算子未预置 |
| **是否需要写核函数** | 不需要 | 需要，使用 AscendC 编程 |
| **调用方式** | 两段式：GetWorkspaceSize → Execute | 加载二进制 → 组装参数 → LaunchKernel |
| **链接库** | libnnopbase.so + libopapi.so | host_intf_pub + libascendcl.so |
| **quickstart 示例** | [quickstart_aclnn/](../quickstart_aclnn/) | 本目录 |

## 自定义核函数开发流程

```
┌─────────────────┐     ┌──────────────────┐     ┌─────────────────────┐
│ 1. 编写核函数     │     │ 2. 编译为二进制     │     │ 3. Host 加载并执行   │
│ (AscendC C++)   │ ──► │ (CMake + ascendc) │ ──► │ (Runtime API)       │
│                 │     │                  │     │                     │
│ add_custom.cpp  │     │ add_custom.o     │     │ main.cpp            │
└─────────────────┘     └──────────────────┘     └─────────────────────┘
```

### 步骤详解

**步骤 1：编写核函数（AscendC）**

核函数源码位于 [../../kernel_func/add_custom.cpp](../../kernel_func/add_custom.cpp)，核心逻辑：

```cpp
// 核函数入口：逐元素加法 z = x + y
extern "C" __global__ __aicore__ void add_custom(GM_ADDR x, GM_ADDR y, GM_ADDR z)
{
    KernelAdd op;
    op.Init(x, y, z);   // 绑定全局内存地址，初始化流水线
    op.Process();        // CopyIn → Compute(Add) → CopyOut
}
```

关键概念：
- `__global__ __aicore__`：标记为在 AI Core 上执行的核函数
- `GM_ADDR`：全局内存地址（Global Memory Address）
- 流水线模式：CopyIn（搬入） → Compute（计算） → CopyOut（搬出），配合双缓冲提高吞吐

**步骤 2：编译为二进制**

通过 CMake 和 AscendC 编译框架，将核函数编译为 `.o` 二进制文件：

```cmake
include(${ASCENDC_CMAKE_DIR}/ascendc.cmake)
ascendc_fatbin_library(add_custom ${KERNEL_FILES})
```

编译输出：`add_custom.o`（fatbin 格式，包含目标芯片的二进制代码）

**步骤 3：Host 侧加载并执行（Runtime API）**

```cpp
// 1) 加载核函数二进制
aclrtBinaryLoadFromFile("add_custom.o", nullptr, &binHandle);

// 2) 获取核函数句柄
aclrtBinaryGetFunction(binHandle, "add_custom", &funcHandle);

// 3) 组装参数（输入 x、y 和输出 z 的设备内存地址）
aclrtKernelArgsInit(funcHandle, &argsHandle);
aclrtKernelArgsAppend(argsHandle, &xDevice, sizeof(uintptr_t), &paramX);
aclrtKernelArgsAppend(argsHandle, &yDevice, sizeof(uintptr_t), &paramY);
aclrtKernelArgsAppend(argsHandle, &zDevice, sizeof(uintptr_t), &paramZ);
aclrtKernelArgsFinalize(argsHandle);

// 4) 下发计算任务到 Stream
aclrtLaunchKernelWithConfig(funcHandle, blockDim, stream, nullptr, argsHandle, nullptr);

// 5) 同步等待完成
aclrtSynchronizeStream(stream);
```

## 功能说明

该样例演示了使用 Runtime 基础 API 加载并执行自定义 Add 核函数的流程：
1. 初始化 ACL 和设置计算设备
2. 在 Host 侧准备输入数据（x 和 y 均填充为 half(1.0)）
3. 分配 Device 内存，将数据从 Host 拷贝到 Device
4. 加载预编译的核函数二进制文件
5. 获取核函数句柄，组装参数
6. 下发核函数计算任务到 Stream
7. 同步等待计算完成
8. 将结果从 Device 拷贝回 Host，验证 z[i] == 2.0
9. 释放所有资源

## 支持的产品型号

- Atlas A3 训练系列产品/Atlas A3 推理系列产品
- Atlas A2 训练系列产品/Atlas 800I A2 推理产品/A200I A2 Box 异构组件
- Atlas 200I/500 A2 推理产品
- Atlas 推理系列产品
- Atlas 训练系列产品

## 编译运行

环境安装详情以及运行详情请见 example 目录下的 [README](../../README.md)。

额外环境变量要求：

```bash
# 指定昇腾AI处理器版本
export SOC_VERSION=Ascendxxxyy
# 配置AscendC编译器路径
export ASCENDC_CMAKE_DIR=/usr/local/Ascend/cann/compiler/tikcpp/ascendc_kernel_cmake
# CANN toolkit 安装路径
export ASCEND_INSTALL_PATH=/usr/local/Ascend/cann
```

运行：

```bash
cd example/0_quickstart/quickstart_ascendc
bash run.sh
```

## 相关 API

| API | 说明 |
|-----|------|
| `aclInit` | 初始化 ACL |
| `aclrtSetDevice` | 设置设备 |
| `aclrtCreateStream` | 创建 Stream |
| `aclrtMallocHost` | 申请 Host 内存 |
| `aclrtMalloc` | 分配 Device 内存 |
| `aclrtMemcpy` | 内存拷贝（Host ↔ Device） |
| `aclrtBinaryLoadFromFile` | 从文件加载核函数二进制 |
| `aclrtBinaryGetFunction` | 获取核函数句柄 |
| `aclrtKernelArgsInit` | 初始化参数列表 |
| `aclrtKernelArgsAppend` | 追加参数 |
| `aclrtKernelArgsFinalize` | 完成参数组装 |
| `aclrtLaunchKernelWithConfig` | 下发核函数计算任务 |
| `aclrtSynchronizeStream` | 同步 Stream |
| `aclrtBinaryUnLoad` | 卸载核函数二进制 |
| `aclrtFree` | 释放 Device 内存 |
| `aclrtFreeHost` | 释放 Host 内存 |
| `aclrtDestroyStreamForce` | 销毁 Stream |
| `aclrtResetDeviceForce` | 重置设备 |
| `aclFinalize` | 释放 ACL 资源 |

## 示例输出

```
ACL init successfully
Set device 0 successfully
Create stream successfully
Input data prepared: x[i] = 1.0, y[i] = 1.0 (16384 elements)
Data copied to device
Kernel binary loaded from ./add_custom.o
Kernel function handle obtained
Kernel arguments assembled
Kernel launched (blockDim=8)
Stream synchronized

Verification PASSED: all 16384 elements equal 2.0 (x + y = 1.0 + 1.0)

Sample run successfully!
```

## 已知 issue

暂无
