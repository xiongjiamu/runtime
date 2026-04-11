# 常量折叠 V2 注册宏 — runtime 仓 SRS

## 1. 背景

### 1.1 需求来源

ge 与 opbase 通过 V2 路径解耦后，需要在 runtime 公共头文件中提供 V2 算子注册宏 `REGISTER_CPU_KERNELV2`，供 ops 侧实现使用，同时保留与 opbase 端实现一致的展开形态，避免双侧漂移。

### 1.2 涉及 PR（runtime 仓）

| 仓库 | PR |
| --- | --- |
| runtime | https://gitcode.com/cann/runtime/pull/1522 |

---

## 2. 硬件约束

不涉及。

---

## 3. 特性描述

1. **新增 V2 注册宏**：在 `pkg_inc/aicpu_sched/cpu_kernels/cpu_kernel.h` 中新增 `REGISTER_CPU_KERNELV2(type, clazz)` 宏，与 opbase 端 `cpu_kernel_register.h` 中的同名宏字面一致。
2. **命名空间括号修正**：把 `}  // namespace aicpu` 移到所有宏定义之后，确保 `REGISTER_CPU_KERNELV2` 展开后的 `CpuKernelRegister::Instance()` 引用能找到正确符号。

---

## 4. 功能需求

### 4.1 介绍

runtime 头文件只暴露宏，不引入运行期可执行代码。宏内部依赖 opbase 端定义的 `CpuKernelRegister`，使用方仅需 `#include "cpu_kernel.h"` 即可在 ops 算子源文件中使用注册宏。

### 4.2 修改点汇总

| 编号 | 修改位置 | 修改内容 |
| --- | --- | --- |
| 1 | `pkg_inc/aicpu_sched/cpu_kernels/cpu_kernel.h` | 在已有 `REGISTER_CPU_KERNEL` 宏后追加 `REGISTER_CPU_KERNELV2` 宏 |
| 2 | 同上文件 | 调整 `}  // namespace aicpu` 位置，让两个宏整体落在 `namespace aicpu` 内 |

### 4.3 宏展开形态

```cpp
#define REGISTER_CPU_KERNELV2(type, clazz)                              \
  std::shared_ptr<CpuKernel> Creator_##clazz##_Kernel_V2() {            \
    std::shared_ptr<CpuKernel> ptr = nullptr;                           \
    ptr = ::std::make_shared<clazz>();                                  \
    return ptr;                                                         \
  }                                                                     \
  bool g_##clazz##_Kernel_Creator_V2 =                                  \
      CpuKernelRegister::Instance().RegisterV2(type,                    \
          Creator_##clazz##_Kernel_V2)
```

要点：

- 注册器变量带 `_V2` 后缀，与 V1 同名变量隔离。
- 静态初始化通过返回 `bool` 的全局变量触发，与 V1 一致。
- 宏体不引入任何 V2 专属类型，依赖在 opbase 端的同名 `CpuKernelRegister`。

---

## 5. 性能需求

不涉及。仅头文件宏定义同步。

---

## 6. 质量需求

### 6.1 可测试性

| 测试项 | 方法 |
| --- | --- |
| 编译验证 | 构造一个使用 `REGISTER_CPU_KERNELV2` 的最小算子源文件，只引用本头能编译通过 |
| 链接验证 | 通过 ops .so 的 `nm -D` 能看到 `Creator_*_Kernel_V2` / `g_*_Kernel_Creator_V2` 符号 |
| 双侧一致性 | `diff opbase_4984/.../cpu_kernel_register.h runtime_3519/.../cpu_kernel.h` 中两个 V2 宏差异为零（除拷贝注释外） |

### 6.2 DFX

宏本身不打日志；运行期日志由 opbase 端 `RegisterV2` 提供（INFO/WARN）。

---

## 7. 异常场景

| 场景 | 现象 | 处理 |
| --- | --- | --- |
| 命名空间括号错位 | `REGISTER_CPU_KERNELV2` 落在 namespace 外 | 编译报 `CpuKernelRegister` 未声明 → 修正 `}` 位置 |
| 与 opbase 端宏漂移 | 双侧宏字面不一致 | CI diff 检查 + 评审强制对齐 |

---

## 8. 对外接口

| 接口 | 类型 | 说明 |
| --- | --- | --- |
| `REGISTER_CPU_KERNEL(type, clazz)` | 宏 | 写 V1 注册表（已存在，行为不变） |
| `REGISTER_CPU_KERNELV2(type, clazz)` | 宏 | 写 V2 注册表（新增） |

---

## 9. 其他模块告知 / 适配

| 模块 | 适配内容 |
| --- | --- |
| **opbase 仓** | 同步对齐 `cpu_kernel_register.h` 中 `REGISTER_CPU_KERNELV2` 字面一致 |
| **各 host_cpu 算子仓** | 可在原 `REGISTER_CPU_KERNEL` 基础上同时使用 V2 宏；建议逐步迁移 |

**合入顺序**：**runtime PR #1522** → opbase PR #299 → ge PR #1824

---

## 10. 软件详细设计

### 10.1 命名空间布局

修改前：

```cpp
namespace aicpu {
  // ... CpuKernelRegister forward / RegistCpuKernel ...
  #define REGISTER_CPU_KERNEL(type, clazz) /* ... */
}  // namespace aicpu  ← 误闭合在此

#define REGISTER_CPU_KERNELV2(type, clazz) /* ... */  ← 落在全局命名空间
```

后果：使用 `REGISTER_CPU_KERNELV2` 的算子源文件出现 `CpuKernelRegister` 未声明错误。

修改后：

```cpp
namespace aicpu {
  // ... CpuKernelRegister forward / RegistCpuKernel / RegistCpuKernelV2 ...
  #define REGISTER_CPU_KERNEL(type, clazz)   /* ... */
  #define REGISTER_CPU_KERNELV2(type, clazz) /* ... */
}  // namespace aicpu
```

保证两个宏在使用点都能解析到 `aicpu::CpuKernelRegister`。

### 10.2 与 opbase 端的对齐

opbase `cpu_kernel_register.h` 中的 `REGISTER_CPU_KERNELV2` 必须与本 header 字节级一致；任何一侧改动都需要双 PR 同步合入，避免静态构造行为分裂。

---

## 11. 日志设计

宏本身无日志。运行期日志：

| 级别 | 日志 | 触发位置 |
| --- | --- | --- |
| INFO | `op type [{type}] register success in v2.` | opbase `CpuKernelRegister::RegisterV2` |
| WARN | `op type [{type}] creator already exist in v2.` | opbase 重复注册 |

---

## 12. 函数描述

不涉及函数。仅头文件宏定义同步。

---

## 13. 多线程多模块时序

宏展开后形成的全局变量初始化由 dlopen 阶段串行触发，与 opbase 端 V2 注册时序保持一致。

---

## 14. 系统函数使用

不涉及系统函数；仅依赖 C++11 编译特性。

### 14.1 兼容性

- 旧版本 ops 算子仅使用 `REGISTER_CPU_KERNEL` 时，新增 V2 宏不影响其编译与链接。
- 同一算子可在不同源文件分别使用 V1/V2 宏并存。
