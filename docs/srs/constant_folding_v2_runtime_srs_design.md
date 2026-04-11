# 常量折叠 V2 注册宏（runtime）设计说明

## 1 总体方案

仅同步 `cpu_kernel.h` 中的 `REGISTER_CPU_KERNELV2` 宏定义，确保展开位置落在 `namespace aicpu` 内部，与 opbase 端实现一一对应。

## 2 修改点

- 在已有 `REGISTER_CPU_KERNEL` 宏后追加 `REGISTER_CPU_KERNELV2` 宏。
- 调整命名空间右大括号 `}` 的位置，让新宏整体处于 `namespace aicpu` 中。

## 3 宏展开形态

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

- 注册器变量带 `_V2` 后缀，避免与 V1 同名冲突。
- 静态初始化通过返回 `bool` 的全局变量触发，与 V1 一致。
- 宏体不引入任何 V2 专属类型，依赖在 opbase 端的同名 `CpuKernelRegister`。

## 4 命名空间布局

修改前 `}` 误闭合在 `REGISTER_CPU_KERNEL` 之后，使 `REGISTER_CPU_KERNELV2` 定义落在全局命名空间，导致包含此头的算子源文件出现 `CpuKernelRegister` 未声明错误。

修改后，先全部宏定义、再 `}  // namespace aicpu`，保证宏在使用点可见 `CpuKernelRegister`。

## 5 兼容性

- 仅追加宏定义、调整大括号位置，不变更已有结构体或函数签名。
- 与 opbase 端 `cpu_kernel_register.h` 中的 V2 宏字面一致，避免双侧漂移。

## 6 测试要点

- 编译验证：构造一个使用 `REGISTER_CPU_KERNELV2` 的最小算子源文件，只引用本头能编译通过。
- 链接验证：通过 ops .so 的 `nm -D` 能看到 `Creator_*_Kernel_V2` / `g_*_Kernel_Creator_V2` 符号。
- 双侧一致性：`diff opbase_4984/.../cpu_kernel_register.h runtime_3519/.../cpu_kernel.h` 中两个 V2 宏差异为零。
