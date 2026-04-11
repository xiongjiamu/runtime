# 常量折叠 V2 注册宏（runtime）SRS

## 1 背景

ge 与 opbase 通过 V2 路径解耦后，需要在 runtime 公共头文件中提供 V2 算子注册宏，供 ops 侧实现使用，同时保留与 opbase 端实现一致的展开形态。

## 2 适用范围

- 运行时头文件 `pkg_inc/aicpu_sched/cpu_kernels/cpu_kernel.h`。
- 仅涉及对外宏的同步，不涉及任何运行期可执行代码。

## 3 功能需求

- 在 `namespace aicpu` 内提供两个对外宏：
  - `REGISTER_CPU_KERNEL(op_type, creator)`
  - `REGISTER_CPU_KERNELV2(op_type, creator)`
- 两个宏均通过定义文件级静态注册器对象，于动态库加载阶段写入 opbase 维护的注册表。
- 宏展开后位置必须落在 `namespace aicpu` 内部，避免触发名空间外部静态初始化导致的链接错误。

## 4 非功能需求

- 头文件不得引入新的运行期依赖；只前向声明所需类型。
- 宏展开必须可重复包含（`#pragma once` 或等价保护）。
- 与 opbase 端 `cpu_kernel_register.h` 中宏定义保持字节级一致，避免一侧更新另一侧遗漏。

## 5 约束

- 不在头文件中引入 `extern "C"` 块或可见性属性，所有 C ABI 暴露由 opbase 实现文件负责。
- 不修改任何既有结构体内存布局。

## 6 接口清单

- `REGISTER_CPU_KERNEL(op_type, creator)`：写 V1 注册表。
- `REGISTER_CPU_KERNELV2(op_type, creator)`：写 V2 注册表。

## 7 验收

- 包含本头文件的算子源文件能够同时使用两个宏并正常编译。
- `nm -D ops.so | grep RegisterCpuKernel*` 能看到两类静态注册器符号。
- 与 opbase 端宏定义 diff 为空（除拷贝注释外）。
