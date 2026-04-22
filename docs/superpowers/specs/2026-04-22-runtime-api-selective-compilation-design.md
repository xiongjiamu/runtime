# Runtime API 选择性编译架构设计说明书

## 1. 背景与问题

### 1.1 当前架构分析

`src/runtime/api` 目录包含 Runtime 对外暴露的 C API 实现，当前文件分布：

| 文件 | 功能类别 | 大小 |
|------|---------|------|
| api_c.cc | 核心入口、通用API | 170KB |
| api_c_device.cc | 设备管理 | 35KB |
| api_c_stream.cc | 流管理 | 31KB |
| api_c_memory.cc | 内存管理 | 37KB |
| api_c_kernel.cc | 算子/Kernel | 22KB |
| api_c_model.cc | 模型管理 | 7KB |
| api_c_event.cc | 事件管理 | 7KB |
| api_c_context.cc | 上下文管理 | 3KB |
| api_c_mbuf.cc | 内存缓冲区 | 10KB |
| api_c_standard_soc.cc | 标准 SoC 实现 | 67KB |
| api_c_tiny_stub.cc | Tiny 芯片打桩 | 28KB |
| api_c_soma.cc | SOMA API | 6KB |
| api_c_uvm.cc | UVM 内存 | 4KB |
| api_c_snapshot.cc | 快照 API | 4KB |
| api_c_dqs.cc | DQS API | 3KB |
| api_c_xpu.cc | XPU API | 2KB |
| api_c_task.cc | 任务管理 | 3KB |
| api_c_soc.cc | SoC 相关 | 5KB |
| api_david.cc | David 芯片 | 10KB |

### 1.2 现有问题

**当前打桩方式（api_c_tiny_stub.cc）存在以下问题：**

1. **手动维护成本高**：每次新增 API，需要在多处修改：
   - `runtime.cmake`：添加源文件到 `libruntime_api_src_files`
   - `tiny.cmake`：添加到 `libruntime_api_src_files_exclude_for_tiny`（如果 tiny 不支持）
   - `api_c_tiny_stub.cc`：手动编写打桩函数返回 `ACL_ERROR_RT_FEATURE_NOT_SUPPORT`

2. **容易遗漏**：开发者新增 API 时可能忘记添加打桩，导致 tiny 编译失败或链接错误

3. **代码冗余**：打桩函数大多是重复的模板代码：
```cpp
VISIBILITY_DEFAULT
rtError_t rtSomeApi(...)
{
    (void)param1;
    (void)param2;
    return ACL_ERROR_RT_FEATURE_NOT_SUPPORT;
}
```

4. **缺乏分类**：API 未按功能类别组织，难以按需裁剪

## 2. API 类别划分

### 2.1 功能类别定义

根据 API 功能和硬件依赖，划分为以下类别：

| 类别 ID | 类别名称 | 包含文件 | 适用场景 |
|---------|---------|---------|---------|
| `API_CAT_CORE` | 核心 API | api_c.cc, api_c_context.cc | 所有芯片 |
| `API_CAT_DEVICE` | 设备管理 | api_c_device.cc | 所有芯片 |
| `API_CAT_STREAM` | 流管理 | api_c_stream.cc | 所有芯片 |
| `API_CAT_MEMORY` | 内存管理 | api_c_memory.cc, api_c_mbuf.cc | 所有芯片 |
| `API_CAT_EVENT` | 事件管理 | api_c_event.cc | 所有芯片 |
| `API_CAT_KERNEL` | 算子/Kernel | api_c_kernel.cc | 所有芯片 |
| `API_CAT_MODEL` | 模型管理 | api_c_model.cc | 所有芯片 |
| `API_CAT_TASK` | 任务管理 | api_c_task.cc | 所有芯片 |
| `API_CAT_STANDARD_SOC` | 标准 SoC | api_c_standard_soc.cc | 标准 SoC 芯片 |
| `API_CAT_SOMA` | SOMA | api_c_soma.cc | 支持 SOMA 的芯片 |
| `API_CAT_UVM` | UVM 内存 | api_c_uvm.cc | 支持 UVM 的芯片 |
| `API_CAT_SNAPSHOT` | 快照 | api_c_snapshot.cc | 支持快照的芯片 |
| `API_CAT_DQS` | DQS | api_c_dqs.cc | 支持 DQS 的芯片 |
| `API_CAT_XPU` | XPU | api_c_xpu.cc | 支持 XPU 的芯片 |
| `API_CAT_DAVID` | David 芯片 | api_david.cc | David 芯片 |
| `API_CAT_PRELOAD` | 预加载任务 | api_preload_task.cc | 特定场景 |

### 2.2 类别依赖关系

```
API_CAT_CORE (基础，所有类别依赖)
    ├── API_CAT_DEVICE
    ├── API_CAT_STREAM
    ├── API_CAT_MEMORY
    │       └── API_CAT_MBUF
    ├── API_CAT_EVENT
    ├── API_CAT_KERNEL
    ├── API_CAT_MODEL
    │       └── API_CAT_TASK
    └── API_CAT_STANDARD_SOC
            ├── API_CAT_SOMA
            ├── API_CAT_UVM
            ├── API_CAT_SNAPSHOT
            ├── API_CAT_DQS
            ├── API_CAT_XPU
            └── API_CAT_DAVID
```

### 2.3 芯片类型与 API 类别映射

| 芯片类型 | 启用的 API 类别 |
|---------|----------------|
| ascend031 (Tiny) | CORE, DEVICE, STREAM, MEMORY, EVENT, KERNEL, MODEL, TASK |
| 标准 SoC | 全部类别 |
| David | CORE + David 特定类别 |

## 3. 新方案设计

### 3.1 方案一：宏自动生成打桩（推荐）

**核心思想**：通过宏定义，在编译时自动生成打桩函数，无需手动维护。

#### 3.1.1 设计实现

**新建文件**：`src/runtime/api/api_stub_generator.h`

```cpp
#ifndef API_STUB_GENERATOR_H
#define API_STUB_GENERATOR_H

#include "error_code.h"

#ifdef __cplusplus
extern "C" {
#endif

// API 函数签名注册宏
#define API_SIGNATURE(ret_type, func_name, params) \
    typedef ret_type (*func_name##_sig) params

// 打桩函数生成宏
#define API_STUB_FUNC(ret_type, func_name, params, param_names) \
    VISIBILITY_DEFAULT \
    ret_type func_name params { \
        API_STUB_IGNORE_PARAMS(param_names); \
        return ACL_ERROR_RT_FEATURE_NOT_SUPPORT; \
    }

// 参数忽略宏（支持 0-10 个参数）
#define API_STUB_IGNORE_PARAMS_0()
#define API_STUB_IGNORE_PARAMS_1(p1) (void)p1
#define API_STUB_IGNORE_PARAMS_2(p1, p2) (void)p1; (void)p2
#define API_STUB_IGNORE_PARAMS_3(p1, p2, p3) (void)p1; (void)p2; (void)p3
#define API_STUB_IGNORE_PARAMS_4(p1, p2, p3, p4) (void)p1; (void)p2; (void)p3; (void)p4
#define API_STUB_IGNORE_PARAMS_5(p1, p2, p3, p4, p5) (void)p1; (void)p2; (void)p3; (void)p4; (void)p5
#define API_STUB_IGNORE_PARAMS_6(p1, p2, p3, p4, p5, p6) (void)p1; (void)p2; (void)p3; (void)p4; (void)p5; (void)p6
#define API_STUB_IGNORE_PARAMS_7(p1, p2, p3, p4, p5, p6, p7) API_STUB_IGNORE_PARAMS_6(p1, p2, p3, p4, p5, p6); (void)p7
#define API_STUB_IGNORE_PARAMS_8(p1, p2, p3, p4, p5, p6, p7, p8) API_STUB_IGNORE_PARAMS_7(p1, p2, p3, p4, p5, p6, p7); (void)p8
#define API_STUB_IGNORE_PARAMS_9(p1, p2, p3, p4, p5, p6, p7, p8, p9) API_STUB_IGNORE_PARAMS_8(p1, p2, p3, p4, p5, p6, p7, p8); (void)p9
#define API_STUB_IGNORE_PARAMS_10(p1, p2, p3, p4, p5, p6, p7, p8, p9, p10) API_STUB_IGNORE_PARAMS_9(p1, p2, p3, p4, p5, p6, p7, p8, p9); (void)p10

// 参数计数宏
#define API_STUB_GET_IGNORE_MACRO(_0, _1, _2, _3, _4, _5, _6, _7, _8, _9, _10, NAME, ...) NAME
#define API_STUB_IGNORE_PARAMS(...) \
    API_STUB_GET_IGNORE_MACRO(_0, ##__VA_ARGS__, API_STUB_IGNORE_PARAMS_10, \
        API_STUB_IGNORE_PARAMS_9, API_STUB_IGNORE_PARAMS_8, API_STUB_IGNORE_PARAMS_7, \
        API_STUB_IGNORE_PARAMS_6, API_STUB_IGNORE_PARAMS_5, API_STUB_IGNORE_PARAMS_4, \
        API_STUB_IGNORE_PARAMS_3, API_STUB_IGNORE_PARAMS_2, API_STUB_IGNORE_PARAMS_1, \
        API_STUB_IGNORE_PARAMS_0)(__VA_ARGS__)

#ifdef __cplusplus
}
#endif

#endif // API_STUB_GENERATOR_H
```

**API 注册文件**：`src/runtime/api/api_registry.h`

```cpp
#ifndef API_REGISTRY_H
#define API_REGISTRY_H

// API 类别定义
#define API_CAT_CORE           0x0001
#define API_CAT_DEVICE         0x0002
#define API_CAT_STREAM         0x0004
#define API_CAT_MEMORY         0x0008
#define API_CAT_EVENT          0x0010
#define API_CAT_KERNEL         0x0020
#define API_CAT_MODEL          0x0040
#define API_CAT_TASK           0x0080
#define API_CAT_STANDARD_SOC   0x0100
#define API_CAT_SOMA           0x0200
#define API_CAT_UVM            0x0400
#define API_CAT_SNAPSHOT       0x0800
#define API_CAT_DQS            0x1000
#define API_CAT_XPU            0x2000
#define API_CAT_DAVID          0x4000
#define API_CAT_PRELOAD        0x8000

// API 注册宏
// API_REGISTER(category, ret_type, name, params, param_names)
#define API_REGISTER(cat, ret, name, params, param_list) \
    API_ENTRY(cat, ret, name, params, param_list)

// 在 api_registry_list.h 中使用此宏注册所有 API

#endif // API_REGISTRY_H
```

**API 注册列表**：`src/runtime/api/api_registry_list.h`

```cpp
// 核心 API (所有芯片必需)
API_REGISTER(API_CAT_CORE, rtError_t, rtInitialize, (void), ())
API_REGISTER(API_CAT_CORE, rtError_t, rtFinalize, (void), ())
API_REGISTER(API_CAT_CORE, rtError_t, rtGetVersion, (int32_t *major, int32_t *minor, int32_t *patch), (major, minor, patch))

// 设备管理 API
API_REGISTER(API_CAT_DEVICE, rtError_t, rtSetDevice, (int32_t deviceId), (deviceId))
API_REGISTER(API_CAT_DEVICE, rtError_t, rtGetDevice, (int32_t *deviceId), (deviceId))
API_REGISTER(API_CAT_DEVICE, rtError_t, rtGetDeviceCount, (int32_t *cnt), (cnt))

// 流管理 API
API_REGISTER(API_CAT_STREAM, rtError_t, rtStreamCreate, (rtStream_t *stm, int32_t priority), (stm, priority))
API_REGISTER(API_CAT_STREAM, rtError_t, rtStreamDestroy, (rtStream_t stm), (stm))
API_REGISTER(API_CAT_STREAM, rtError_t, rtStreamSynchronize, (rtStream_t stm), (stm))

// ... 其他 API 注册

// 标准 SoC 特有 API
API_REGISTER(API_CAT_STANDARD_SOC, rtError_t, rtFftsPlusTaskLaunch, (...), (...))
API_REGISTER(API_CAT_STANDARD_SOC, rtError_t, rtStreamTaskAbort, (rtStream_t stm), (stm))

// SOMA API
API_REGISTER(API_CAT_SOMA, rtError_t, rtSomaAlloc, (...), (...))

// David 芯片特有 API
API_REGISTER(API_CAT_DAVID, rtError_t, rtDavidSpecificApi, (...), (...))
```

#### 3.1.2 编译配置

**cmake/api_categories.cmake**

```cmake
# API 类别编译配置
# 根据芯片类型设置启用的 API 类别

set(API_CATEGORIES_TINY
    "${API_CAT_CORE}|${API_CAT_DEVICE}|${API_CAT_STREAM}|${API_CAT_MEMORY}|${API_CAT_EVENT}|${API_CAT_KERNEL}|${API_CAT_MODEL}|${API_CAT_TASK}"
)

set(API_CATEGORIES_STANDARD_SOC
    "${API_CAT_CORE}|${API_CAT_DEVICE}|${API_CAT_STREAM}|${API_CAT_MEMORY}|${API_CAT_EVENT}|${API_CAT_KERNEL}|${API_CAT_MODEL}|${API_CAT_TASK}|${API_CAT_STANDARD_SOC}|${API_CAT_SOMA}|${API_CAT_UVM}|${API_CAT_SNAPSHOT}|${API_CAT_DQS}|${API_CAT_XPU}|${API_CAT_DAVID}"
)

set(API_CATEGORIES_DAVID
    "${API_CAT_CORE}|${API_CAT_DEVICE}|${API_CAT_STREAM}|${API_CAT_MEMORY}|${API_CAT_EVENT}|${API_CAT_KERNEL}|${API_CAT_MODEL}|${API_CAT_TASK}|${API_CAT_DAVID}"
)

# 根据 PRODUCT 选择 API 类别
if(PRODUCT STREQUAL "ascend031")
    set(RT_API_CATEGORIES "${API_CATEGORIES_TINY}")
elseif(PRODUCT STREQUAL "ascend910B")
    set(RT_API_CATEGORIES "${API_CATEGORIES_STANDARD_SOC}")
else()
    set(RT_API_CATEGORIES "${API_CATEGORIES_STANDARD_SOC}")
endif()

# 生成编译定义
string(REPLACE "|" ";" RT_API_CATEGORY_LIST "${RT_API_CATEGORIES}")
foreach(cat IN LISTS RT_API_CATEGORY_LIST)
    list(APPEND RT_API_DEFINITIONS "RT_API_CAT_${cat}=1")
endforeach()
```

#### 3.1.3 条件编译

**修改 api_c.cc**：使用条件编译替代手动打桩

```cpp
#include "api_registry.h"

// 条件编译：仅在启用的类别中编译实际实现
#ifdef RT_API_CAT_API_CAT_DEVICE
VISIBILITY_DEFAULT
rtError_t rtSetDevice(int32_t deviceId)
{
    Api * const apiInstance = Api::Instance();
    NULL_RETURN_ERROR_WITH_EXT_ERRCODE(apiInstance);
    const rtError_t error = apiInstance->SetDevice(deviceId);
    ERROR_RETURN_WITH_EXT_ERRCODE(error);
    return ACL_RT_SUCCESS;
}
#else
// 自动生成打桩
API_STUB_FUNC(rtError_t, rtSetDevice, (int32_t deviceId), (deviceId))
#endif
```

### 3.2 方案二：统一打桩头文件

**核心思想**：创建统一的打桩头文件，所有不支持的 API 在此声明，编译时根据配置决定是否包含。

#### 3.2.1 设计实现

**新建文件**：`src/runtime/api/api_stub_declarations.h`

```cpp
#ifndef API_STUB_DECLARATIONS_H
#define API_STUB_DECLARATIONS_H

#include "error_code.h"

#ifdef __cplusplus
extern "C" {
#endif

// ========== DEVICE API 打桩（Tiny 不需要）==========
#ifdef RT_NEED_DEVICE_STUB
rtError_t rtOpenNetService(const rtNetServiceOpenArgs *args);
rtError_t rtCloseNetService(void);
// ... 其他设备 API 打桩声明
#endif

// ========== STANDARD_SOC API 打桩（Tiny 不需要）==========
#ifdef RT_NEED_STANDARD_SOC_STUB
rtError_t rtFftsPlusTaskLaunch(...);
rtError_t rtStreamTaskAbort(rtStream_t stm);
rtError_t rtStreamRecover(rtStream_t stm);
// ... 其他 standard_soc API
#endif

// ========== SOMA API 打桩（不支持 SOMA 时）==========
#ifdef RT_NEED_SOMA_STUB
rtError_t rtSomaAlloc(...);
rtError_t rtSomaFree(...);
#endif

// ========== UVM API 打桩（不支持 UVM 时）==========
#ifdef RT_NEED_UVM_STUB
rtError_t rtMemManagedAdvise(...);
rtError_t rtMemManagedGetAttr(...);
#endif

// ========== SNAPSHOT API 打桩 ==========
#ifdef RT_NEED_SNAPSHOT_STUB
rtError_t rtSnapshotCreate(...);
rtError_t rtSnapshotDestroy(...);
#endif

// ========== DQS API 打桩 ==========
#ifdef RT_NEED_DQS_STUB
rtError_t rtDqsCreate(...);
#endif

// ========== XPU API 打桩 ==========
#ifdef RT_NEED_XPU_STUB
rtError_t rtXpuLaunch(...);
#endif

// ========== DAVID API 打桩 ==========
#ifdef RT_NEED_DAVID_STUB
rtError_t rtDavidSpecificApi(...);
#endif

#ifdef __cplusplus
}
#endif

#endif // API_STUB_DECLARATIONS_H
```

**新建文件**：`src/runtime/api/api_stub_tiny.cc`

```cpp
#include "api_stub_generator.h"
#include "api_stub_declarations.h"

// 启用所有 Tiny 不支持的 API 打桩
#define RT_NEED_DEVICE_STUB
#define RT_NEED_STANDARD_SOC_STUB
#define RT_NEED_SOMA_STUB
#define RT_NEED_UVM_STUB
#define RT_NEED_SNAPSHOT_STUB
#define RT_NEED_DQS_STUB
#define RT_NEED_XPU_STUB
#define RT_NEED_DAVID_STUB

// 使用宏批量生成打桩函数
#include "api_stub_implementations.h"
```

**新建文件**：`src/runtime/api/api_stub_implementations.h`

```cpp
// 打桩函数批量生成

#ifdef RT_NEED_DEVICE_STUB
API_STUB_FUNC(rtError_t, rtOpenNetService, (const rtNetServiceOpenArgs *args), (args))
API_STUB_FUNC(rtError_t, rtCloseNetService, (void), ())
#endif

#ifdef RT_NEED_STANDARD_SOC_STUB
API_STUB_FUNC(rtError_t, rtFftsPlusTaskLaunch, (...), (...))
API_STUB_FUNC(rtError_t, rtStreamTaskAbort, (rtStream_t stm), (stm))
API_STUB_FUNC(rtError_t, rtStreamRecover, (rtStream_t stm), (stm))
#endif

// ... 其他类别打桩实现
```

### 3.3 方案对比

| 对比项 | 方案一（宏自动生成） | 方案二（统一打桩头） | 现有方案 |
|-------|---------------------|---------------------|---------|
| 新增 API 维护成本 | 低（仅添加注册） | 中（添加声明+实现） | 高（4处修改） |
| 编译配置复杂度 | 中（需生成宏定义） | 低（简单宏开关） | 高（手动列表） |
| 代码可读性 | 中（宏展开） | 高（声明集中） | 中 |
| 编译时间影响 | 无 | 无 | 无 |
| 灵活性 | 高（任意组合） | 中（类别固定） | 低 |
| 迁移成本 | 高 | 低 | 无 |

## 4. 推荐方案

**推荐方案一（宏自动生成打桩）**，理由：

1. **维护成本最低**：新增 API 只需在 `api_registry_list.h` 添加一行注册
2. **灵活性最高**：可任意组合 API 类别，适应不同芯片需求
3. **不易遗漏**：注册机制确保所有 API 都有打桩或实现
4. **自动化程度高**：编译系统自动处理，无需人工干预

## 5. 实施步骤

### 5.1 阶段一：基础设施搭建

1. 创建 `api_stub_generator.h`（打桩生成宏）
2. 创建 `api_registry.h`（类别定义）
3. 创建 `api_categories.cmake`（编译配置）

### 5.2 阶段二：API 注册迁移

1. 创建 `api_registry_list.h`
2. 将现有 API 添加到注册列表
3. 为每个 API 标注类别

### 5.3 阶段三：源文件改造

1. 在各 `api_c_*.cc` 文件添加条件编译宏
2. 删除 `api_c_tiny_stub.cc` 中的手动打桩代码
3. 使用自动生成的打桩替代

### 5.4 阶段四：CMake 改造

1. 修改 `runtime.cmake` 和 `tiny.cmake`
2. 使用 `api_categories.cmake` 替代手动文件列表
3. 测试不同芯片配置编译

### 5.5 阶段五：测试验证

1. Tiny 芯片编译测试
2. 标准 SoC 编译测试
3. API 功能验证
4. 链接检查（确保无符号缺失）

## 6. 文件变更清单

| 操作 | 文件 | 说明 |
|------|------|------|
| 新建 | api_stub_generator.h | 打桩函数生成宏 |
| 新建 | api_registry.h | API 类别定义 |
| 新建 | api_registry_list.h | API 注册列表 |
| 新建 | api_categories.cmake | 编译配置 |
| 新建 | api_stub_implementations.h | 打桩批量实现 |
| 修改 | api_c.cc | 添加条件编译 |
| 修改 | api_c_device.cc | 添加条件编译 |
| 修改 | api_c_stream.cc | 添加条件编译 |
| 修改 | api_c_memory.cc | 添加条件编译 |
| 修改 | api_c_kernel.cc | 添加条件编译 |
| 修改 | api_c_model.cc | 添加条件编译 |
| 修改 | api_c_event.cc | 添加条件编译 |
| 修改 | api_c_standard_soc.cc | 添加条件编译 |
| 删除 | api_c_tiny_stub.cc | 替换为自动生成 |
| 修改 | runtime.cmake | 使用新配置方式 |
| 修改 | tiny.cmake | 使用新配置方式 |

## 7. 使用示例

### 7.1 新增 API

**步骤**：在 `api_registry_list.h` 添加一行：

```cpp
API_REGISTER(API_CAT_MEMORY, rtError_t, rtMemNewFeature, (void *ptr, size_t size), (ptr, size))
```

**自动效果**：
- 标准 SoC：编译实际实现
- Tiny：自动生成打桩函数

### 7.2 新增 API 类别

**步骤**：在 `api_registry.h` 添加类别定义：

```cpp
#define API_CAT_NEW_FEATURE  0x10000
```

**在 cmake 配置启用**：

```cmake
set(API_CATEGORIES_NEW_CHIP "${API_CAT_CORE}|${API_CAT_NEW_FEATURE}")
```

### 7.3 编译选项

**命令行指定 API 类别**：

```bash
cmake -DRT_API_CATEGORIES="API_CAT_CORE|API_CAT_MEMORY" ..
```

## 8. 风险与缓解

| 风险 | 影响 | 缓解措施 |
|------|------|---------|
| 宏展开调试困难 | 中 | 提供调试开关，生成中间文件 |
| 迁移工作量大 | 高 | 分阶段实施，逐步迁移 |
| 编译错误定位难 | 中 | 提供清晰的错误提示宏 |
| API 类别划分争议 | 低 | 文档明确类别定义，评审确认 |

## 9. 附录

### 9.1 API 类别完整列表

详见 `api_registry_list.h`

### 9.2 编译配置示例

```cmake
# Tiny 芯片（最小集）
set(RT_API_CATEGORIES "${API_CAT_CORE}|${API_CAT_DEVICE}|${API_CAT_STREAM}|${API_CAT_MEMORY}")

# 标准 SoC（全功能）
set(RT_API_CATEGORIES "${API_CAT_ALL}")

# 自定义裁剪
set(RT_API_CATEGORIES "${API_CAT_CORE}|${API_CAT_KERNEL}|${API_CAT_MODEL}")
```

### 9.3 兼容性说明

- 保持现有 API 函数签名不变
- ABI 兼容：动态库符号不变
- 新增 API 不影响现有编译流程（迁移后）