---
name: acl-code-analysis
description: |
  ACL代码架构分析skill。用于分析src/acl目录下的代码架构、业务逻辑、CMake编译、API接口对应关系。
  触发场景：分析ACL代码、理解ACL架构、查看API接口对应关系、了解C++与C版本差异、查看aclrt_impl与aclrt_c的差异。
---

# ACL 代码架构分析 Skill

## 一、目录结构概览

```
src/acl/
├── aclrt/              # C++ API入口层 (libacl_rt.so)
├── aclrt_impl/         # C++实现层 (libacl_rt_impl.so)
│   ├── toolchain/      # Profiling/Dump 维测模块
│   └── types/          # 数据类型实现 (fp16)
├── aclrt_c/            # C API入口层 (libascendcl.so / libascendcl.a)
│   ├── common/         # 公共实现
│   └── runtime/        # runtime C接口
├── acl_tdt_queue/      # 数据传输队列 (libacl_tdt_queue.so)
├── acl_tdt_channel/    # Tensor数据传输通道 (libacl_tdt_channel.so)
├── common/             # 公共组件 (日志/错误码/统计)
├── utils/              # 工具类
└── config/             # 配置文件
```

---

## 二、业务逻辑分析

### 1. 核心功能模块

| 模块 | 功能 | 关键文件 |
|------|------|----------|
| **Device** | 设备管理：设置/重置设备、获取设备信息、利用率查询 | `device.cpp` |
| **Stream** | 流管理：创建/销毁流、同步、属性设置 | `stream.cpp` |
| **Event** | 事件管理：记录/查询/同步事件 | `event.cpp` |
| **Memory** | 内存管理：Malloc/Free、Memcpy、Host内存 | `memory.cpp` (2297行) |
| **Context** | 上下文管理：创建/切换上下文 | `context.cpp` |
| **Kernel** | 算子执行：Binary加载、Kernel Launch | `kernel.cpp` |
| **ModelRI** | 模型快速执行接口 | `model_ri.cpp` |

### 2. 初始化流程 (`acl.cpp:393-561`)

```
aclInitImpl 流程:
1. 检查重复初始化 (refCount机制)
2. 解析配置文件
3. ErrorManager初始化
4. 日志模块初始化
5. 回调通知各模块 (acl_model/acl_op_executor/acl_dvpp)
6. Dump配置处理
7. Profiling配置处理
8. StackSize/DefaultDevice配置
9. PlatformInfo初始化
```

### 3. 维测功能

- **Profiling**: 通过 `MsprofRegisterCallback` 注册性能回调
- **Dump**: `AclDump::HandleDumpConfig` 处理精度调试配置
- **资源统计**: `ResourceStatistics` 单例追踪所有资源创建/销毁计数

---

## 三、代码架构分析

### 1. 三层架构设计

```
┌─────────────────────────────────────────────────┐
│  用户调用层                                     │
│  aclrt/acl_rt.cpp (C++转发) 或 aclrt_c (C接口) │
├─────────────────────────────────────────────────┤
│  实现层 (aclrt_impl)                            │
│  acl_rt_impl/*.cpp (业务逻辑实现)               │
├─────────────────────────────────────────────────┤
│  Runtime底层                                    │
│  rtSetDevice/rtStreamCreate/rtMalloc等          │
└─────────────────────────────────────────────────┘
```

### 2. 宏驱动的接口映射机制 (`acl_rt_wrapper.h:15-21`)

```cpp
// 实现函数声明
#define ACL_RT_IMPL_HEADER(ret, name, sig, args) \
    ACL_FUNC_VISIBILITY ret name##Impl sig;

// C++转发函数生成
#define ACL_RT_CPP(ret, name, sig, args) \
    ret name sig { return name##Impl args; }
```

**优点**: 统一管理200+接口，通过宏自动生成转发层，避免手写重复代码。

### 3. 关键设计模式

| 模式 | 应用位置 | 说明 |
|------|----------|------|
| **单例模式** | `QueueManager`, `ResourceStatistics`, `InitCallbackManager` | 全局唯一管理器 |
| **工厂模式** | `QueueProcessor` (queue_process.h) | 不同环境创建不同处理器 |
| **观察者模式** | `InitCallbackManager` | init/finalize回调通知机制 |
| **RAII** | `std::unique_lock<std::recursive_mutex>` | 锁管理 |

---

## 四、CMake编译分析

### 1. 库依赖关系

```
libacl_rt.so ──依赖──> libacl_rt_impl.so ──依赖──> runtime
    │                      │
    │                      ├──> profapi_share
    │                      ├──> ascend_dump
    │                      ├──> platform
    │                      └──> json
    │
libacl_tdt_queue.so ──依赖──> libacl_rt.so + libacl_rt_impl.so
libacl_tdt_channel.so ──依赖──> libacl_rt_impl.so
```

### 2. 编译产物对比

| CMakeLists | 产物 | 类型 | 特点 |
|------------|------|------|------|
| `aclrt_impl/` | `libacl_rt_impl.so` | SHARED | 核心实现库，链接runtime |
| `aclrt/` | `libacl_rt.so` | SHARED | 瘦转发层，仅依赖impl |
| `aclrt_c/` | `libascendcl.so` | SHARED | C接口库，Linux专用 |
| `aclrt_c/` | `libascendcl.a` | STATIC | LiteOS专用，合并多库 |

### 3. LiteOS特殊处理

```cmake
# MRI文件合并静态库
add_custom_command(
    OUTPUT ${ASCENDCL_C_STATIC_LIB_NAME}
    COMMAND ar -M <${ASCENDCL_C_STATIC_LIB_MRI}
    DEPENDS ascendcl_c_static_liteos ge_executor_c_static c_base_static runtime_static
)
```

将多个静态库合并为单一静态库。

---

## 五、形态差异分析 (C vs C++)

### 1. 架构差异

| 维度 | C++版本 (aclrt_impl) | C版本 (aclrt_c) |
|------|---------------------|-----------------|
| **语言** | C++11+ | 纯C |
| **接口模式** | xxxImpl后缀 | 直接实现 |
| **依赖** | runtime直接调用 | ge_executor依赖 |
| **初始化** | 复杂流程(配置解析/回调) | 简化流程(rtInit+GeInitialize) |

### 2. aclInit实现对比

**C++版本** (`acl.cpp`):
- 支持JSON配置解析
- 回调通知机制
- Dump/Profiling配置
- 资源统计

**C版本** (`acl_rt.c`):
- 使用 `RefObj` 引用计数
- 仅调用 `rtInit` + `GeInitialize`

---

## 六、API接口对应关系

### 接口定义规则

**头文件接口** (include/external/acl):
```c
ACL_FUNC_VISIBILITY aclError aclxxx(...)
```

**C++实现** (aclrt_impl):
```cpp
aclError aclxxxImpl(...)
```

**C实现** (aclrt_c):
```c
aclError aclxxx(...)  // 无Impl后缀
```

### 主要接口映射表

#### 设备管理接口

| 头文件接口 | C++实现 | C实现 |
|------------|---------|-------|
| `aclrtSetDevice` | `aclrtSetDeviceImpl` | `aclrtSetDevice` |
| `aclrtResetDevice` | `aclrtResetDeviceImpl` | `aclrtResetDevice` |
| `aclrtGetDevice` | `aclrtGetDeviceImpl` | `aclrtGetDevice` |
| `aclrtGetRunMode` | `aclrtGetRunModeImpl` | `aclrtGetRunMode` |

#### 流管理接口

| 头文件接口 | C++实现 | C实现 |
|------------|---------|-------|
| `aclrtCreateStream` | `aclrtCreateStreamImpl` | - |
| `aclrtDestroyStream` | `aclrtDestroyStreamImpl` | `aclrtDestroyStream` |
| `aclrtSynchronizeStream` | `aclrtSynchronizeStreamImpl` | `aclrtSynchronizeStream` |
| `aclrtCreateStreamV2` | - | `aclrtCreateStreamV2` |

#### 内存管理接口

| 头文件接口 | C++实现 | C实现 |
|------------|---------|-------|
| `aclrtMalloc` | `aclrtMallocImpl` | `aclrtMalloc` |
| `aclrtFree` | `aclrtFreeImpl` | `aclrtFree` |
| `aclrtMemcpy` | `aclrtMemcpyImpl` | `aclrtMemcpy` |
| `aclrtMemset` | `aclrtMemsetImpl` | `aclrtMemset` |
| `aclrtGetMemInfo` | `aclrtGetMemInfoImpl` | `aclrtGetMemInfo` |

#### 上下文管理接口

| 头文件接口 | C++实现 | C实现 |
|------------|---------|-------|
| `aclrtCreateContext` | `aclrtCreateContextImpl` | `aclrtCreateContext` |
| `aclrtDestroyContext` | `aclrtDestroyContextImpl` | `aclrtDestroyContext` |
| `aclrtSetCurrentContext` | `aclrtSetCurrentContextImpl` | `aclrtSetCurrentContext` |
| `aclrtGetCurrentContext` | `aclrtGetCurrentContextImpl` | `aclrtGetCurrentContext` |

#### 回调管理接口

| 头文件接口 | C++实现 | C实现 |
|------------|---------|-------|
| `aclrtSubscribeReport` | `aclrtSubscribeReportImpl` | `aclrtSubscribeReport` |
| `aclrtLaunchCallback` | `aclrtLaunchCallbackImpl` | `aclrtLaunchCallback` |
| `aclrtProcessReport` | `aclrtProcessReportImpl` | `aclrtProcessReport` |
| `aclrtUnSubscribeReport` | `aclrtUnSubscribeReportImpl` | `aclrtUnSubscribeReport` |

#### 初始化接口

| 头文件接口 | C++实现 | C实现 |
|------------|---------|-------|
| `aclInit` | `aclInitImpl` | `aclInit` |
| `aclFinalize` | `aclFinalizeImpl` | `aclFinalize` |
| `aclrtGetVersion` | `aclrtGetVersionImpl` | `aclrtGetVersion` |
| `aclGetRecentErrMsg` | `aclGetRecentErrMsgImpl` | `aclGetRecentErrMsg` |

---

## 七、统计信息

| 项目 | 数量 |
|------|------|
| 头文件接口总数 | ~408 |
| Impl实现函数 | ~344 |
| C直接实现函数 | ~28 |
| 宏定义接口 | ~200+ |

### 接口覆盖情况

| 分类 | C++实现数量 | C实现数量 |
|------|------------|-----------|
| Device | 22 | 5 |
| Stream | 15 | 4 |
| Event | 15 | 0 |
| Memory | 30+ | 5 |
| Context | 11 | 4 |
| Callback | 4 | 4 |

---

## 八、关键设计亮点

1. **宏驱动的接口管理**: 200+接口通过 `ACL_RT_FUNC_MAP(_)` 宏统一管理
2. **资源泄漏追踪**: `ResourceStatistics` 完整统计所有资源生命周期
3. **回调机制**: `InitCallbackManager` 支持模块初始化联动
4. **多环境适配**: `QueueProcessor` 子类支持Host/Device不同环境
5. **版本管理**: 完整的CANN包版本查询机制

---

## 九、特殊接口说明

### 废弃接口
- `aclsysGetCANNVersion` → 使用 `aclsysGetVersionStr/aclsysGetVersionNum` 替代
- `aclrtQueryEvent` → 使用 `aclrtQueryEventStatus` 替代

### VXX系列接口
- `aclrtSetDeviceWithoutTsdVXX` / `aclrtResetDeviceWithoutTsdVXX` → 仅支持Ascend910芯片

### 无Impl层接口 (C直接实现)
- `aclrtCreateStreamV2`
- `aclrtDestroyStreamConfigHandle`
- `aclrtSetStreamConfigOpt`
- `aclrtSubscribeHostFunc`
- `aclrtProcessHostFunc`
- `aclrtUnSubscribeHostFunc`

---

## 十、相关文件

### 头文件位置
- `include/external/acl/acl_rt.h` - Runtime接口定义 (5377行)
- `include/external/acl/acl_base.h` - 基础类型定义
- `include/external/acl/acl_tdt_queue.h` - 数据传输队列接口

### 实现文件位置
- `src/acl/aclrt_impl/*.cpp` - C++实现层
- `src/acl/aclrt_c/*.c` - C接口层
- `src/acl/aclrt_impl/acl_rt_wrapper.h` - 宏定义接口映射

### 完整文档
- `docs/docs/ACL_CODE_ANALYSIS.md` - 详细代码分析报告
- `docs/docs/ACL_API_MAPPING.md` - 完整API映射表

---

*Skill创建时间: 2026-04-23*