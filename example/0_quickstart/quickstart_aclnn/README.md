# Quick Start

## 概述

本示例是使用Runtime接口的快速入门示例，展示 **aclnn 预置算子路径**。使用 CANN Runtime 的 `aclnnAdd` API 执行向量加法操作。`aclnnAdd` 是 CANN 神经网络算子库提供的加法算子，实现了 `out = self + alpha * other` 的运算。

> 如果你需要了解**自定义核函数路径**（编写核函数 → 编译 → Runtime 加载执行），请参见 [quickstart_ascendc/](../quickstart_ascendc/)。

## aclnn 算子库概述

### aclnn 算子库是什么

aclnn 算子库是 CANN 提供的**预置神经网络算子库**，封装了常用的数学运算和神经网络操作（如加法、矩阵乘、卷积等）。它构建在 Runtime 之上，开发者无需编写底层核函数，即可直接调用高性能算子完成计算任务。

**与 Runtime 的关系：** Runtime 提供设备管理、内存管理、Stream 管理等基础能力；aclnn 算子库基于这些基础能力，提供开箱即用的算子调用接口。开发者通常会同时使用 Runtime API（初始化、内存分配等）和 aclnn API（算子计算）。

**适用场景：** 当所需算子已在 aclnn 库中预置时，推荐直接使用 aclnn 接口，而非手写核函数。这是最快捷的 CANN 计算开发路径。

### 两段式调用范式

所有 aclnn 算子都遵循统一的**两段式调用范式**：

```
阶段一：GetWorkspaceSize        阶段二：Execute
┌─────────────────────┐      ┌─────────────────────┐
│ aclnn<Op>GetWork-   │      │ aclnn<Op>(          │
│   spaceSize(        │      │   workspace,        │
│   输入参数...,       │ ──►  │   workspaceSize,    │
│   &workspaceSize,   │      │   executor,         │
│   &executor         │      │   stream            │
│ )                   │      │ )                   │
└─────────────────────┘      └─────────────────────┘
  返回所需内存大小和             在 Stream 上异步执行算子
  算子执行器 executor
```

典型调用流程：
1. 调用 `aclnn<Op>GetWorkspaceSize` → 获取 `workspaceSize` 和 `executor`
2. 调用 `aclrtMalloc` 分配 workspace 内存
3. 调用 `aclnn<Op>` 提交计算任务到 Stream
4. 调用 `aclrtSynchronizeStream` 等待执行完成

### 核心概念

- **workspace（工作空间）**：算子执行时所需的临时设备内存。不同算子、不同输入规模所需的 workspace 大小不同，因此需要先通过 GetWorkspaceSize 查询，再按需分配。workspace 在算子执行完成后即可释放或复用。
- **aclOpExecutor（算子执行器）**：GetWorkspaceSize 阶段创建的内部对象，封装了算子的输入参数和计算计划。在 Execute 阶段传入，由算子库内部管理其生命周期，**开发者无需手动释放**。

### 查找可用 aclnn 算子

aclnn 算子的头文件遵循统一命名规则：

```
aclnnop/aclnn_<算子名小写>.h
```

例如：
- `aclnnop/aclnn_add.h` → `aclnnAdd` / `aclnnAddGetWorkspaceSize`
- `aclnnop/aclnn_matmul.h` → `aclnnMatMul` / `aclnnMatMulGetWorkspaceSize`

编译时需链接 `libnnopbase.so` 和 `libopapi.so`，并将 `${INSTALL_DIR}/aclnnop/` 加入 include 路径。具体编译配置可参考本示例的 [CMakeLists.txt](CMakeLists.txt)。

### aclnnAdd 调用示例

本 quickstart 即为完整的 aclnnAdd 调用示例，完整代码见 [main.cpp](main.cpp)。关键调用步骤：

```c
// 阶段一：获取 workspace 大小和 executor
uint64_t workspaceSize = 0;
aclOpExecutor *executor = nullptr;
aclnnAddGetWorkspaceSize(selfTensor, otherTensor, alpha, outTensor,
                         &workspaceSize, &executor);

// 分配 workspace
void *workspace = nullptr;
aclrtMalloc(&workspace, workspaceSize, ACL_MEM_MALLOC_HUGE_FIRST);

// 阶段二：执行算子
aclnnAdd(workspace, workspaceSize, executor, stream);

// 同步等待完成
aclrtSynchronizeStream(stream);
```

## 功能说明

该样例演示了使用Runtime基础API实现向量加法流程：
1. 初始化 ACL 和设置计算设备
2. 创建输入和输出 Tensor
3. 创建 alpha Scalar（缩放因子）
4. 调用 `aclnnAddGetWorkspaceSize` 获取所需 workspace 大小
5. 分配 workspace 内存
6. 调用 `aclnnAdd` 执行向量加法运算
7. 同步等待计算完成并获取结果
8. 释放资源

## 支持的产品型号

- Atlas A3 训练系列产品/Atlas A3 推理系列产品 
- Atlas A2 训练系列产品/Atlas 800I A2 推理产品/A200I A2 Box 异构组件
- Atlas 200I/500 A2 推理产品
- Atlas 推理系列产品
- Atlas 训练系列产品


## 编译运行

环境安装详情以及运行详情请见 example 目录下的 [README](../../README.md)。

## 相关 API

| API | 说明 |
|-----|------|
| `aclInit` | 初始化 ACL |
| `aclrtSetDevice` | 设置设备 |
| `aclrtCreateStream` | 创建 Stream |
| `aclrtMalloc` | 分配 Device 内存 |
| `aclrtMemcpy` | 内存拷贝 |
| `aclCreateTensor` | 创建 Tensor |
| `aclCreateScalar` | 创建 Scalar |
| `aclnnAddGetWorkspaceSize` | 获取加法算子所需 workspace 大小 |
| `aclnnAdd` | 执行加法运算 |
| `aclrtSynchronizeStream` | 同步 Stream |
| `aclDestroyTensor` | 销毁 Tensor |
| `aclDestroyScalar` | 销毁 Scalar |
| `aclrtFree` | 释放 Device 内存 |
| `aclrtDestroyStream` | 销毁 Stream |
| `aclrtResetDeviceForce` | 重置设备 |
| `aclFinalize` | 释放 ACL 资源 |

## 核心 API

### aclnnAdd

```c
aclError aclnnAdd(
    void* workspace,         // workspace 地址
    uint64_t workspaceSize,  // workspace 大小
    aclOpExecutor* executor, // 算子执行器
    aclrtStream stream       // Stream
);
```

### aclnnAddGetWorkspaceSize

```c
aclError aclnnAddGetWorkspaceSize(
    const aclTensor* self,   // 第一个输入张量
    const aclTensor* other,  // 第二个输入张量
    const aclScalar* alpha,  // 缩放因子
    aclTensor* out,          // 输出张量
    uint64_t* workspaceSize, // [输出] workspace 大小
    aclOpExecutor** executor // [输出] 算子执行器
);
```

## 运算公式

```
out = self + alpha * other
```

## 示例输出

```
Input vectors:
  self:   [1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0]
  other:  [0.5, 1.0, 1.5, 2.0, 2.5, 3.0, 3.5, 4.0]
  alpha:  1.0

Vector addition result:
  result[0] = 1.5 (expected: 1.5)
  result[1] = 3.0 (expected: 3.0)
  result[2] = 4.5 (expected: 4.5)
  result[3] = 6.0 (expected: 6.0)
  result[4] = 7.5 (expected: 7.5)
  result[5] = 9.0 (expected: 9.0)
  result[6] = 10.5 (expected: 10.5)
  result[7] = 12.0 (expected: 12.0)
```

## 已知 issue

暂无
