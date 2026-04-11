# 常量折叠 V2 接口适配 — runtime 仓 SRS

## 1. 背景

legacy 包下线后，opbase 仓引入 V2 注册表与 V2 host cpu 算子链路。算子源码侧需要一组与 V1 平行、可直接落到 V2 注册表的注册宏。runtime 仓负责对外暴露这套宏与依赖的 `CpuKernelContext` 头文件，supply chain 上游于 opbase 与 ge。

## 2. 硬件约束

不区分具体设备形态。

## 3. 特性描述

runtime 仓最终形态：

1. `pkg_inc/aicpu_sched/cpu_kernels/cpu_kernel.h` 暴露 V2 注册宏 `REGISTER_CPU_KERNELV2`，置于 `namespace aicpu` 内。
2. 算子源码以 `REGISTER_CPU_KERNELV2(OpType, ClassName)` 形式静态注册到所属 so 的 V2 表，被 opbase 透传 C ABI 函数读取。
3. 头文件包含路径与历史 V1 接口保持向后兼容；新增内容仅追加，不改动既有公开符号语义。

## 4. 功能需求

### 4.1 注册宏定义

```cpp
namespace aicpu {

#define REGISTER_CPU_KERNELV2(opType, clazz)                                  \
  static const auto registerV2##clazz = []() {                                \
    aicpu::CpuKernelRegister::Instance().RegisterCpuKernelV2(                 \
        opType,                                                                \
        []() -> std::shared_ptr<aicpu::CpuKernel> {                           \
          return std::make_shared<clazz>();                                    \
        });                                                                   \
    return 0;                                                                  \
  }();

}  // namespace aicpu
```

设计要点：

- 宏展开为 `static` 变量，依赖静态初始化期触发注册
- `aicpu::` 前缀显式合格名，规避算子源码出现在自身 namespace 中导致符号查找问题
- `Instance()` 由 `aicpu_context` 静态库提供，每个 so 拥有独立实例，与 opbase per-handle 设计自洽

### 4.2 头文件兼容

- V1 注册宏 `REGISTER_CPU_KERNEL` 保留不变
- V2 宏与 V1 宏可在同一 `.cpp` 文件中并存
- 算子从 V1 迁移到 V2 仅需文本替换 `REGISTER_CPU_KERNEL` → `REGISTER_CPU_KERNELV2`

### 4.3 与 opbase / ge 的对接

- runtime 仓提供宏与类型定义
- opbase 在 `cpu_kernel_register.cc` 内实现 `RegisterCpuKernelV2` 与同名查表/执行函数，并暴露 C ABI 透传
- ge 通过 dlopen + dlsym 调用 opbase 透传函数

合入顺序：runtime → opbase → ge。

## 5. 性能需求

宏展开仅在 so 加载期一次性写入 V2 表。运行期不引入新开销。

## 6. 质量需求

UT 项：

- 算子源码使用 `REGISTER_CPU_KERNELV2` 后，`Instance().IsRegisteredV2(op_type)` 在 so 加载后返 true
- `GetAllRegisteredOpTypesV2()` 列表包含本 so 注册的所有 op_type
- 与 V1 宏并存时互不影响

DFX：宏展开本身无日志；注册成功失败由 opbase 侧 `RegisterCpuKernelV2` 落地日志。

## 7. 异常场景

- 同一 op_type 在同一 so 内重复 `REGISTER_CPU_KERNELV2`：opbase 侧打 WARN 跳过，先到先得
- 不同 so 注册同一 op_type：每 so 自己一份 V2 表，无冲突；ge 侧合并时按先加载先得，WARN 后续命中
- `clazz` 编译期未提供默认构造：lambda 失败编译，问题在编译阶段拦截

## 8. 对外接口

```
namespace aicpu {
  REGISTER_CPU_KERNELV2(op_type_string, KernelClassName)
}
```

类型依赖：

- `aicpu::CpuKernel`（基类）
- `aicpu::CpuKernelRegister::Instance()`（单例）
- `std::shared_ptr` / `std::make_shared`

## 9. 上下游适配

- opbase：`CpuKernelRegister::RegisterCpuKernelV2` 实现需先合入
- ge：dlsym opbase 透传 C ABI 函数获取本仓注册的 op_type 列表
- 算子源码：迁移点仅替换宏名

## 10. 关键函数清单

`pkg_inc/aicpu_sched/cpu_kernels/cpu_kernel.h`：

- `REGISTER_CPU_KERNELV2(opType, clazz)`：V2 注册宏

## 11. 日志要点

宏自身不打日志。注册结果由 opbase 侧落地。

## 12. 多线程

宏展开为静态初始化，由 dlopen 串行化保证。

## 13. 系统函数

无新增系统函数依赖。仅 C++ 标准库。

## 14. 验收

- opbase 与 ge 仓 UT 全量通过
- 算子源码改用 V2 宏后构建无新增告警
- 产物 so 中 `RegisterCpuKernelV2` 调用次数等于源码 V2 注册数
