# aclrtHostRegisterV2 IOMEMORY/READONLY 软件设计说明书

## 1. 需求背景&软件功能介绍

### 1.1 需求背景

随着异构计算场景复杂化，用户对 Host 内存注册能力的诉求不再局限于“普通可读写映射”或“锁页”两种基础模式，典型需求包括：

1. IO 内存映射场景：第三方 PCIe 设备的 IO space（如寄存器、缓存、采集缓冲区）需要直接注册为 Device 可访问地址，减少数据搬移和软件拷贝开销。
2. 只读保护场景：模型权重、配置表、静态查找表等 Host 内存需要对 Device 侧提供只读访问能力，避免设备侧误写。
3. 生态对齐场景：CUDA 已提供类似能力，ACL 需要补齐对等能力，降低用户迁移成本。

现有 `aclrtHostRegisterV2(void *ptr, uint64_t size, uint32_t flag)` 仅支持：

- `ACL_HOST_REG_MAPPED`
- `ACL_HOST_REG_PINNED`

无法表达 IO memory 映射和 Device 侧只读属性。

### 1.2 软件功能介绍

本次需求在 `aclrtHostRegisterV2` 的 `flag` 中新增两个标志位：

- `ACL_HOST_REG_IOMEMORY`
- `ACL_HOST_REG_READONLY`

Runtime 根据用户传入的组合 flag，完成如下处理：

1. ACL 层保留原有接口形式，不新增新接口。
2. Runtime 参数校验层放开 `IOMEMORY/READONLY` 两个新 bit。
3. Runtime 实现层将 `flag` 转换为内部 `rtHostRegisterType` 位掩码。
4. Driver 层将内部类型继续转换为 `halHostRegister` 可识别的底层 flag：
   - `HOST_IO_MAP_DEV`
   - `MEM_REGISTER_READ_ONLY`
5. 注册成功后仍沿用现有 Host 注册表管理逻辑，配合 `aclrtHostGetDevicePointer` / `aclrtHostUnregister` 完成后续使用和释放。

本次需求是对现有 `aclrtHostRegisterV2` 能力的增强，不改变原有 `MAPPED` 和 `PINNED` 场景的接口形式。

## 2. 产品兼容性分析

### 2.1 软件兼容性

本次修改属于增量能力扩展，涉及 CANN Runtime 包内头文件、Runtime 实现和 UT，属于向后兼容修改：

1. 原有 `ACL_HOST_REG_MAPPED`、`ACL_HOST_REG_PINNED` 取值保持不变。
2. 原有接口签名不变。
3. 旧应用不感知新增 flag，不受影响。

### 2.2 产品能力兼容性

`aclrtHostRegisterV2` 当前文档支持情况为：

- Atlas A3 训练系列产品/Atlas A3 推理系列产品
- Atlas A2 训练系列产品/Atlas A2 推理系列产品

其中 `READONLY` 不是全平台普适能力。根据当前文档与驱动行为：

1. `ACL_HOST_REG_READONLY` 仅部分产品支持。
2. 对普通 Host Memory 的默认映射路径，底层驱动可能返回 `ACL_ERROR_RT_FEATURE_NOT_SUPPORT (207000)`。
3. `ACL_HOST_REG_IOMEMORY` 依赖底层驱动支持 `HOST_IO_MAP_DEV` 语义，并要求上层提供真实 IO memory 地址与大小。

因此，本次需求的软件兼容性是“接口可见且代码路径可达”，但最终功能是否成功还依赖产品和驱动能力。

## 3. 上下文分析

### 3.1 调用上下文

本次需求的主调用链如下：

```mermaid
sequenceDiagram
    autonumber
    actor App as User
    participant ACL as aclrtHostRegisterV2
    participant RT as rtHostRegisterV2
    participant Check as ApiErrorDecorator::HostRegisterV2
    participant Impl as ApiImpl::HostRegisterV2
    participant Drv as NpuDriver::HostRegister
    participant HAL as halHostRegister

    App->>ACL: aclrtHostRegisterV2(ptr, size, flag)
    ACL->>RT: rtHostRegisterV2(ptr, size, flag)
    RT->>Check: 参数与区间校验

    alt 参数非法或区间已注册
        Check-->>App: 返回错误码
    else 校验通过
        Check->>Impl: HostRegisterV2(ptr, size, flag)
        Impl->>Drv: HostRegister(ptr, size, typeMask, devPtr, deviceId)
        Drv->>HAL: halHostRegister(ptr, size, driverFlag, deviceId, devPtr)

        alt HAL/Driver 失败
            HAL-->>App: 返回映射后的错误码
        else 注册成功
            HAL-->>Drv: DRV_ERROR_NONE
            Drv-->>Impl: 记录映射关系
            Impl-->>App: ACL_SUCCESS
        end
    end
```

成功注册后，映射类场景仍通过如下链路获取 Device Pointer：

```text
aclrtHostGetDevicePointer
  -> rtHostGetDevicePointer
  -> 查询 Runtime 内部映射表
```

释放路径保持不变：

```text
aclrtHostUnregister
  -> rtsHostUnregister
```

### 3.2 涉及修改列表

本次实现涉及文件如下：

| 层次 | 文件 | 作用 |
| --- | --- | --- |
| ACL 头文件 | `include/external/acl/acl_rt.h` | 新增公共 flag 宏定义 |
| Runtime 头文件 | `pkg_inc/runtime/runtime/mem.h` | 新增 runtime 外部 flag 宏定义 |
| Runtime 基础类型 | `pkg_inc/runtime/runtime/mem_base.h` | 使用现有内部 `rtHostRegisterType` 位定义 |
| Runtime 参数校验 | `src/runtime/feature/src/api_impl/api_error.cc` | 放开新 flag 的合法性校验 |
| Runtime 实现 | `src/runtime/feature/src/api_impl/api_impl.cc` | 将新 flag 翻译为内部注册类型并下沉到 driver |
| ACL UT | `tests/ut/acl/testcase/acl_runtime_unittest.cpp` | 校验 ACL 层对新 flag 的透传 |
| Runtime UT | `tests/ut/runtime/runtime/test/platform/910B/rt_utest_api_cloudv2.cc` | 校验新 flag 到 driver flag 的翻译 |

### 3.3 组件边界

本次修改不改变 Driver/HAL 代码，只复用底层已有能力：

- `HOST_IO_MAP_DEV`
- `MEM_REGISTER_READ_ONLY`

因此本次需求的重点是 Runtime 侧 flag 接入和透传，而不是新增底层寄存器/映射机制。

## 4. 对其他组件的依赖项&约束

### 4.1 依赖项

1. 依赖 `halHostRegister` 支持 `HOST_IO_MAP_DEV`。
2. 依赖 `halHostRegister` 支持 `MEM_REGISTER_READ_ONLY`。
3. 依赖 Runtime 现有 Host 注册表管理能力，用于：
   - `InsertMappedMemory`
   - `InsertPinnedMemory`
   - `aclrtHostGetDevicePointer`
   - `aclrtHostUnregister`
4. 依赖 `CheckMemoryRangeRegistered` 完成地址区间重复注册校验。
5. 依赖 `CurrentContext` / `Device` 已建立，调用前需完成 `aclInit` 与 `aclrtSetDevice`。

### 4.2 约束

1. `ptr` 不能为空，`size` 不能为 0。
2. `ptr` 需满足接口文档约束的地址对齐要求。
3. `IOMEMORY` 仅适用于真实 IO memory，不适用于普通 malloc/aclrtMallocHost 地址。
4. `READONLY` 能力受产品与驱动限制，不保证所有平台成功。
5. `flag` 使用位掩码表达，但不同组合的业务语义需要调用方明确理解。

## 5. 基本流程或修改点分析

### 5.1 公共 flag 定义扩展

在 ACL 和 Runtime 公共头文件中新增：

```c
#define ACL_HOST_REG_IOMEMORY 0x4UL
#define ACL_HOST_REG_READONLY 0x8UL

#define RT_MEM_HOST_REGISTER_IOMEMORY 0x4U
#define RT_MEM_HOST_REGISTER_READONLY 0x8U
```

保留原有：

```c
#define ACL_HOST_REG_MAPPED 0x2UL
#define ACL_HOST_REG_PINNED 0x10000000UL
```

### 5.2 参数校验修改

`ApiErrorDecorator::HostRegisterV2` 将原有合法位：

- `RT_MEM_HOST_REGISTER_MAPPED`
- `RT_MEM_HOST_REGISTER_PINNED`

扩展为：

- `RT_MEM_HOST_REGISTER_MAPPED`

`RT_MEM_HOST_REGISTER_IOMEMORY`

- `RT_MEM_HOST_REGISTER_READONLY`
- `RT_MEM_HOST_REGISTER_PINNED`

校验逻辑仍保持：

1. `flag` 必须至少包含一个合法 bit。
2. `flag` 不能包含未知 bit。

### 5.3 Runtime 到 Driver 的 flag 翻译

`ApiImpl::HostRegisterV2` 的修改点如下：

1. 如果 `flag` 包含 `MAPPED/IOMEMORY/READONLY` 任一位，则进入 driver 映射注册路径。
2. 内部 `typeMask` 以 `RT_HOST_REGISTER_MAPPED` 为基础值。
3. 若包含 `RT_MEM_HOST_REGISTER_IOMEMORY`，则附加 `RT_HOST_REGISTER_IOMEMORY`。
4. 若包含 `RT_MEM_HOST_REGISTER_READONLY`，则附加 `RT_HOST_REGISTER_READONLY`。
5. 若包含 `PINNED`，则仍保留原有 `InsertPinnedMemory` 本地登记逻辑。

### 5.4 Driver 到 HAL 的 flag 翻译

`NpuDriver::HostRegister` 中的底层 flag 逻辑如下：

1. 默认映射类型为 `HOST_MEM_MAP_DEV_PCIE_TH`。
2. 若平台不支持 PCIe through，则退化为 `HOST_MEM_MAP_DEV`。
3. 若 `typeMask` 含 `RT_HOST_REGISTER_IOMEMORY`，则改为 `HOST_IO_MAP_DEV`。
4. 若 `typeMask` 含 `RT_HOST_REGISTER_READONLY`，则追加 `MEM_REGISTER_READ_ONLY`。
5. 最终调用 `halHostRegister`。

### 5.5 成功/失败后的后续处理

1. Driver 注册成功后，Runtime 插入映射表，供 `aclrtHostGetDevicePointer` 查询。
2. 若包含 `PINNED`，Runtime 还会插入 pinned memory 记录。
3. 注册失败时沿用现有错误码透传与映射机制。

## 6. 函数描述

### 6.1 ACL 对外接口

| 项 | 说明 |
| --- | --- |
| 函数名 | `aclrtHostRegisterV2` |
| 函数原型 | `aclError aclrtHostRegisterV2(void *ptr, uint64_t size, uint32_t flag);` |
| 功能描述 | 注册 Host 内存地址，支持普通映射、锁页、IO memory 映射及只读属性 |
| 返回值 | 成功返回 `ACL_SUCCESS`；失败返回对应 `aclError` 错误码 |

| 参数名 | 输入/输出 | 类型 | 描述 |
| --- | --- | --- | --- |
| `ptr` | Input | `void *` | 主机侧内存起始地址。 |
| `size` | Input | `uint64_t` | 内存大小，单位 Byte。 |
| `flag` | Input | `uint32_t` | 内存注册标志，支持普通映射、锁页、IO memory 映射及只读属性。 |

```c
aclError aclrtHostRegisterV2(void *ptr, uint64_t size, uint32_t flag);
```

功能说明：

1. 注册 Host 内存地址。
2. 支持普通映射、锁页、IO memory 映射、Device 只读属性以及部分组合。

### 6.2 Runtime 外部接口

```c
rtError_t rtHostRegisterV2(void *ptr, uint64_t size, uint32_t flag);
```

功能说明：

1. 作为 ACL 与 Runtime 内部实现之间的边界接口。
2. 负责进入 Runtime `Api` 链路，并将错误码映射为 ACL 可见错误码。

### 6.3 Runtime 参数校验函数

```cpp
rtError_t ApiErrorDecorator::HostRegisterV2(void *ptr, uint64_t size, uint32_t flag);
```

功能说明：

1. 校验 `ptr`、`size`、`flag`。
2. 校验地址区间是否已注册。
3. 将合法请求转发至 `ApiImpl::HostRegisterV2`。

### 6.4 Runtime 具体实现函数

```cpp
rtError_t ApiImpl::HostRegisterV2(void *ptr, uint64_t size, uint32_t flag);
```

功能说明：

1. 获取当前 Context 和 Device。
2. 将 `flag` 翻译为内部 `rtHostRegisterType`。
3. 调用 `Driver_->HostRegister` 完成映射类注册。
4. 对 `PINNED` 场景执行本地登记。

### 6.5 Driver 适配函数

```cpp
rtError_t NpuDriver::HostRegister(void *ptr, uint64_t size, rtHostRegisterType type, void **devPtr,
    const uint32_t deviceId);
```

功能说明：

1. 将 Runtime 内部类型翻译为 HAL 可识别的底层 flag。
2. 调用 `halHostRegister`。
3. 成功时将映射关系写入 Runtime 注册表。

## 7. 数据描述

### 7.1 新增公共数据项

| 名称 | 值 | 含义 |
| --- | --- | --- |
| `ACL_HOST_REG_MAPPED` | `0x2UL` | 普通 Host Memory 映射注册 |
| `ACL_HOST_REG_IOMEMORY` | `0x4UL` | 第三方 PCIe 设备 IO memory 映射注册 |
| `ACL_HOST_REG_READONLY` | `0x8UL` | Device 侧只读访问属性 |
| `ACL_HOST_REG_PINNED` | `0x10000000UL` | Host 锁页内存 |

### 7.2 Runtime 对应数据项

| 名称 | 值 | 含义 |
| --- | --- | --- |
| `RT_MEM_HOST_REGISTER_MAPPED` | `0x2U` | 外部 flag：普通映射 |
| `RT_MEM_HOST_REGISTER_IOMEMORY` | `0x4U` | 外部 flag：IO memory |
| `RT_MEM_HOST_REGISTER_READONLY` | `0x8U` | 外部 flag：只读属性 |
| `RT_MEM_HOST_REGISTER_PINNED` | `0x10000000U` | 外部 flag：锁页 |

### 7.3 内部类型

| 名称 | 值 | 含义 |
| --- | --- | --- |
| `RT_HOST_REGISTER_MAPPED` | `0` | 内部默认映射类型 |
| `RT_HOST_REGISTER_IOMEMORY` | `0x04` | IO memory 属性位 |
| `RT_HOST_REGISTER_READONLY` | `0x08` | 只读属性位 |

说明：

1. 外部接口的 `MAPPED` 是一个显式 flag（`0x2`）。
2. Runtime 内部 `RT_HOST_REGISTER_MAPPED` 是默认基态（值为 `0`）。
3. `IOMEMORY` 与 `READONLY` 通过位掩码叠加到内部 `typeMask`。

### 7.4 底层驱动相关数据项

| 名称 | 含义 |
| --- | --- |
| `HOST_MEM_MAP_DEV_PCIE_TH` | 普通 Host Memory 默认映射路径 |
| `HOST_MEM_MAP_DEV` | PCIe through 不支持时的普通退化路径 |
| `HOST_IO_MAP_DEV` | IO memory 映射路径 |
| `MEM_REGISTER_READ_ONLY` | 只读访问属性位 |

## 8. 遗留问题

1. `aclrtHostRegisterV2` API 文档当前仍只描述 `MAPPED/PINNED`，尚未同步 `IOMEMORY/READONLY` 的 flag 说明。
2. `READONLY` 在普通 Host Memory 默认映射路径上受底层驱动限制，当前平台可能返回 `ACL_ERROR_RT_FEATURE_NOT_SUPPORT (207000)`。
3. `flag` 允许位组合，但部分组合语义仍需在接口文档中进一步明确，例如：
   - `MAPPED | IOMEMORY`
   - `MAPPED | READONLY`
   - `PINNED | IOMEMORY`
4. `IOMEMORY` 的 ST 依赖真实 IO memory 地址，本次 UT 仅覆盖 flag 翻译，不覆盖真实硬件资源接入。

## 9. 异常处理

本次需求沿用现有异常处理机制，不新增异常框架。

主要异常场景如下：

| 场景 | 返回行为 |
| --- | --- |
| `ptr == nullptr` | 返回参数非法 |
| `size == 0` | 返回参数非法 |
| `flag` 包含未知 bit 或为 0 | 返回参数非法 |
| 地址区间已注册 | 返回已有 Host Memory 注册冲突错误 |
| 未建立 Context / 未设置 Device | 返回 Context/Device 相关错误 |
| Driver/HAL 不支持 `READONLY`/`IOMEMORY` | 返回 `ACL_ERROR_RT_FEATURE_NOT_SUPPORT` 或映射后的底层错误 |
| `halHostRegister` 失败 | 按现有错误码映射机制向上返回 |

其中，当前已知限制是：

1. Driver 对 `HOST_MEM_MAP_DEV_PCIE_TH + MEM_REGISTER_READ_ONLY` 会直接返回 `DRV_ERROR_NOT_SUPPORT`。
2. 该错误最终会映射为 `ACL_ERROR_RT_FEATURE_NOT_SUPPORT (207000)`。

## 10. 性能需求

本次需求不引入额外内存拷贝，也不新增重型数据结构，性能影响主要为：

1. 增加少量 flag 校验与位运算，开销可忽略。
2. `IOMEMORY` / `READONLY` 仍复用现有 HostRegister 链路，不新增额外同步点。
3. 对成功路径的性能影响可认为与现有 `aclrtHostRegisterV2` 同量级。

因此本次需求无额外性能指标要求。

## 11. 维测需求

维测需求沿用现有 HostRegister 相关观测与错误定位能力，不新增专门维测接口。

建议保留和关注以下内容：

1. ACL/Runtime 层错误日志中输出 `flag` 值。
2. Driver 层保留 `halHostRegister` 返回码日志。
3. ST/问题定位时区分：
   - 参数非法
   - 地址区间冲突
   - 平台能力不支持
   - IO memory 资源无效

## 12. 多线程场景

本次需求不新增专门多线程机制，沿用现有 Host 内存注册并发模型。

设计原则如下：

1. 不新增额外锁和线程局部状态。
2. 同一地址区间的并发注册/反注册仍依赖现有区间校验和注册表行为。
3. 本次需求不以提升并发注册吞吐为目标。

调用方应避免对同一地址区间进行无序并发注册和反注册。

## 13. DT设计

### 13.1 测试范围

| 测试类别 | 关键测试项 | 测试方法 | 用例类型 |
| --- | --- | --- | --- |
| 编译 | ACL/Runtime 代码编译通过 | 黄区/蓝区编译 | UT/ST |
| ACL UT | `aclrtHostRegisterV2` 对新 flag 的透传 | mock `rtHostRegisterV2` | UT |
| Runtime UT | `IOMEMORY/READONLY` 到 driver flag 的翻译 | stub `halHostRegister` 抓取 flag | UT |
| ST | `MAPPED`、`PINNED`、`MAPPED|PINNED` 回归 | 真实环境执行自测 | ST |
| ST | `READONLY` 平台能力验证 | 真实环境执行，关注 207000/成功结果 | ST |
| ST | `IOMEMORY`、`IOMEMORY|READONLY` | 真实 IO memory 地址验证 | ST |

### 13.2 关键 DT 点

1. 保证新增宏后公共头文件与 Runtime 头文件一致。
2. 保证 `aclrtHostRegisterV2` 对新增 flag 不报参数非法。
3. 保证 Runtime 到 Driver 的底层 flag 翻译正确：
   - `READONLY -> MEM_REGISTER_READ_ONLY`
   - `IOMEMORY -> HOST_IO_MAP_DEV`
   - `IOMEMORY | READONLY -> HOST_IO_MAP_DEV | MEM_REGISTER_READ_ONLY`
4. 保证旧场景 `MAPPED/PINNED` 不回归。
5. 保证不支持 `READONLY` 的平台返回合理错误码，而不是出现崩溃或非法行为。
