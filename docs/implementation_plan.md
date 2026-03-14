# ACL 原子能力查询 API 实现计划

## 目标描述
本方案旨在实现两个新的 ACL runtime 接口：[aclrtDeviceGetHostAtomicCapabilities](file:///home/work/code/runtime_develop/src/acl/aclrt_impl/device.cpp#386-404) 和 [aclrtDeviceGetP2PAtomicCapabilities](file:///home/work/code/runtime_develop/src/acl/aclrt_impl/device.cpp#405-423)。这两个接口分别用于查询 Host-to-Device (H2D) 和 Peer-to-Peer (P2P) 场景下的原子操作支持能力。由于不同芯片类型对原子操作的支持能力不尽相同，本方案将基于芯片属性获取初始能力，并通过查询驱动获取连接拓扑图谱，进一步对能力进行动态过滤。


## Proposed Changes

### 拟修改文件列表 (List of Modified Files)
- **API 定义与封装层**：
  - [include/external/acl/acl_rt.h](file:///home/work/code/runtime_develop/include/external/acl/acl_rt.h)
  - [src/acl/aclrt_impl/device.cpp](file:///home/work/code/runtime_develop/src/acl/aclrt_impl/device.cpp)
  - [pkg_inc/runtime/runtime/dev.h](file:///home/work/code/runtime_develop/pkg_inc/runtime/runtime/dev.h)
  - [src/runtime/feature/src/api/api_c_device.cc](file:///home/work/code/runtime_develop/src/runtime/feature/src/api/api_c_device.cc)
  - [src/runtime/feature/src/api/api_c_tiny_stub.cc](file:///home/work/code/runtime_develop/src/runtime/feature/src/api/api_c_tiny_stub.cc)
- **Runtime 核心实现层**：
  - [src/runtime/feature/src/api/api.hpp](file:///home/work/code/runtime_develop/src/runtime/feature/src/api/api.hpp)
  - [src/runtime/feature/src/api_impl/api_impl.hpp](file:///home/work/code/runtime_develop/src/runtime/feature/src/api_impl/api_impl.hpp)
  - [src/runtime/feature/src/api_impl/api_impl.cc](file:///home/work/code/runtime_develop/src/runtime/feature/src/api_impl/api_impl.cc)
  - [src/runtime/feature/src/api_impl/api_error.hpp](file:///home/work/code/runtime_develop/src/runtime/feature/src/api_impl/api_error.hpp)
  - [src/runtime/feature/src/api_impl/api_error.cc](file:///home/work/code/runtime_develop/src/runtime/feature/src/api_impl/api_error.cc)
  - [src/runtime/feature/src/api_impl/api_decorator.hpp](file:///home/work/code/runtime_develop/src/runtime/feature/src/api_impl/api_decorator.hpp)
  - [src/runtime/feature/src/api_impl/api_decorator.cc](file:///home/work/code/runtime_develop/src/runtime/feature/src/api_impl/api_decorator.cc)
- **Profiler 拦截与日志层**：
  - [src/runtime/feature/src/profiler/api_profile_decorator.hpp](file:///home/work/code/runtime_develop/src/runtime/feature/src/profiler/api_profile_decorator.hpp)
  - [src/runtime/feature/src/profiler/api_profile_decorator.cc](file:///home/work/code/runtime_develop/src/runtime/feature/src/profiler/api_profile_decorator.cc)
  - [src/runtime/feature/src/profiler/api_profile_log_decorator.hpp](file:///home/work/code/runtime_develop/src/runtime/feature/src/profiler/api_profile_log_decorator.hpp)
  - [src/runtime/feature/src/profiler/api_profile_log_decorator.cc](file:///home/work/code/runtime_develop/src/runtime/feature/src/profiler/api_profile_log_decorator.cc)
- **芯片属性配置层**：
  - [src/runtime/feature/inc/device/device_properties.h](file:///home/work/code/runtime_develop/src/runtime/feature/inc/device/device_properties.h)
  - `src/runtime/feature/platform/*/dev_info_reg.cc` (共计 17 个平台目录)

### Device Properties Configuration

#### [MODIFY] [device_properties.h](file:///home/work/code/runtime_develop/src/runtime/feature/inc/device/device_properties.h)
- 在 [DevProperties](file:///home/work/code/runtime_develop/src/runtime/feature/inc/device/device_properties.h#208-306) 结构体中新增 `uint32_t hostAtomicCapabilities`。
- 在 [DevProperties](file:///home/work/code/runtime_develop/src/runtime/feature/inc/device/device_properties.h#208-306) 结构体中新增 `uint32_t p2pAtomicCapabilities`。

#### [MODIFY] [dev_info_reg.cc](file:///home/work/code/runtime_develop/src/runtime/feature/platform/dc/dev_info_reg.cc)
- 在以下所有平台的芯片属性配置（例如 `CHIP_CLOUD..._PROPERTIES`）中，引入并初始化 `.hostAtomicCapabilities` 与 `.p2pAtomicCapabilities`。涉及的文件路径如下：
  - [src/runtime/feature/platform/610_lite/dev_info_reg.cc](file:///home/work/code/runtime_develop/src/runtime/feature/platform/610_lite/dev_info_reg.cc)
  - [src/runtime/feature/platform/910_96/dev_info_reg.cc](file:///home/work/code/runtime_develop/src/runtime/feature/platform/910_96/dev_info_reg.cc)
  - [src/runtime/feature/platform/910_B_93/dev_info_reg.cc](file:///home/work/code/runtime_develop/src/runtime/feature/platform/910_B_93/dev_info_reg.cc)
  - [src/runtime/feature/platform/950/dev_info_reg.cc](file:///home/work/code/runtime_develop/src/runtime/feature/platform/950/dev_info_reg.cc)
  - [src/runtime/feature/platform/adc/dev_info_reg.cc](file:///home/work/code/runtime_develop/src/runtime/feature/platform/adc/dev_info_reg.cc)
  - [src/runtime/feature/platform/as31xm1/dev_info_reg.cc](file:///home/work/code/runtime_develop/src/runtime/feature/platform/as31xm1/dev_info_reg.cc)
  - [src/runtime/feature/platform/bs9sx1a/dev_info_reg.cc](file:///home/work/code/runtime_develop/src/runtime/feature/platform/bs9sx1a/dev_info_reg.cc)
  - [src/runtime/feature/platform/cloud/dev_info_reg.cc](file:///home/work/code/runtime_develop/src/runtime/feature/platform/cloud/dev_info_reg.cc)
  - [src/runtime/feature/platform/dc/dev_info_reg.cc](file:///home/work/code/runtime_develop/src/runtime/feature/platform/dc/dev_info_reg.cc)
  - [src/runtime/feature/platform/kirin9030/dev_info_reg.cc](file:///home/work/code/runtime_develop/src/runtime/feature/platform/kirin9030/dev_info_reg.cc)
  - [src/runtime/feature/platform/kirinx90/dev_info_reg.cc](file:///home/work/code/runtime_develop/src/runtime/feature/platform/kirinx90/dev_info_reg.cc)
  - [src/runtime/feature/platform/mc62cm12a/dev_info_reg.cc](file:///home/work/code/runtime_develop/src/runtime/feature/platform/mc62cm12a/dev_info_reg.cc)
  - [src/runtime/feature/platform/mini/dev_info_reg.cc](file:///home/work/code/runtime_develop/src/runtime/feature/platform/mini/dev_info_reg.cc)
  - [src/runtime/feature/platform/mini_v3/dev_info_reg.cc](file:///home/work/code/runtime_develop/src/runtime/feature/platform/mini_v3/dev_info_reg.cc)
  - [src/runtime/feature/platform/nano/dev_info_reg.cc](file:///home/work/code/runtime_develop/src/runtime/feature/platform/nano/dev_info_reg.cc)
  - [src/runtime/feature/platform/tiny/dev_info_reg.cc](file:///home/work/code/runtime_develop/src/runtime/feature/platform/tiny/dev_info_reg.cc)
  - [src/runtime/feature/platform/xpu/dev_info_reg.cc](file:///home/work/code/runtime_develop/src/runtime/feature/platform/xpu/dev_info_reg.cc)

---

### Runtime API Declarations

#### [MODIFY] [api.hpp](file:///home/work/code/runtime_develop/src/runtime/feature/src/api/api.hpp)
- 在 [Api](file:///home/work/code/runtime_develop/src/runtime/feature/src/api/api.hpp#121-122) 类中声明纯虚函数：
```cpp
virtual rtError_t GetHostAtomicCapabilities(uint32_t *capabilities, const rtAtomicOperation *operations, const uint32_t count, uint32_t deviceId) = 0;
virtual rtError_t GetP2PAtomicCapabilities(uint32_t *capabilities, const rtAtomicOperation *operations, const uint32_t count, uint32_t srcDeviceId, uint32_t dstDeviceId) = 0;
```

#### [MODIFY] [api_decorator.hpp](file:///home/work/code/runtime_develop/src/runtime/feature/src/api_impl/api_decorator.hpp) / [api_decorator.cc](file:///home/work/code/runtime_develop/src/runtime/feature/src/api_impl/api_decorator.cc)
- 声明覆写 [GetHostAtomicCapabilities](file:///home/work/code/runtime_develop/src/runtime/feature/src/profiler/api_profile_decorator.cc#776-784) 和 [GetP2PAtomicCapabilities](file:///home/work/code/runtime_develop/src/runtime/feature/src/profiler/api_profile_decorator.cc#785-793)。
- 在 `api_decorator.cc` 中实现，并转发请求至下层 `impl_`。

#### [MODIFY] [api_profile_decorator.hpp](file:///home/work/code/runtime_develop/src/runtime/feature/src/profiler/api_profile_decorator.hpp) / [api_profile_decorator.cc](file:///home/work/code/runtime_develop/src/runtime/feature/src/profiler/api_profile_decorator.cc)
- 在 [src/runtime/feature/src/profiler/api_profile_decorator.hpp](file:///home/work/code/runtime_develop/src/runtime/feature/src/profiler/api_profile_decorator.hpp) 中声明覆写 [GetHostAtomicCapabilities](file:///home/work/code/runtime_develop/src/runtime/feature/src/profiler/api_profile_decorator.cc#776-784) 和 [GetP2PAtomicCapabilities](file:///home/work/code/runtime_develop/src/runtime/feature/src/profiler/api_profile_decorator.cc#785-793)。
- 在 [src/runtime/feature/src/profiler/api_profile_decorator.cc](file:///home/work/code/runtime_develop/src/runtime/feature/src/profiler/api_profile_decorator.cc) 中实现，添加相应的 `PROFILER_API_INC` 调用后转发至下层 `impl_`。

#### [MODIFY] [api_profile_log_decorator.hpp](file:///home/work/code/runtime_develop/src/runtime/feature/src/profiler/api_profile_log_decorator.hpp) / [api_profile_log_decorator.cc](file:///home/work/code/runtime_develop/src/runtime/feature/src/profiler/api_profile_log_decorator.cc)
- 在 [src/runtime/feature/src/profiler/api_profile_log_decorator.hpp](file:///home/work/code/runtime_develop/src/runtime/feature/src/profiler/api_profile_log_decorator.hpp) 中声明覆写 [GetHostAtomicCapabilities](file:///home/work/code/runtime_develop/src/runtime/feature/src/profiler/api_profile_decorator.cc#776-784) 和 [GetP2PAtomicCapabilities](file:///home/work/code/runtime_develop/src/runtime/feature/src/profiler/api_profile_decorator.cc#785-793)。
- 在 [src/runtime/feature/src/profiler/api_profile_log_decorator.cc](file:///home/work/code/runtime_develop/src/runtime/feature/src/profiler/api_profile_log_decorator.cc) 中实现，添加日志及 profile 调用后转发至下层 `impl_`。

#### [MODIFY] [api_error.hpp](file:///home/work/code/runtime_develop/src/runtime/feature/src/api_impl/api_error.hpp)
- 声明覆写的 [GetHostAtomicCapabilities](file:///home/work/code/runtime_develop/src/runtime/feature/src/profiler/api_profile_decorator.cc#776-784) 和 [GetP2PAtomicCapabilities](file:///home/work/code/runtime_develop/src/runtime/feature/src/profiler/api_profile_decorator.cc#785-793)，用于在此层负责参数校验。

#### [MODIFY] [api_impl.hpp](file:///home/work/code/runtime_develop/src/runtime/feature/src/api_impl/api_impl.hpp)
- 在 [ApiImpl](file:///home/work/code/runtime_develop/src/runtime/feature/src/api_impl/api_impl.hpp#32-790) 中添加上述函数的 `override` 声明，作为具体的业务逻辑实现类。

#### [MODIFY] [dev.h](file:///home/work/code/runtime_develop/pkg_inc/runtime/runtime/dev.h) ([pkg_inc/runtime/runtime/dev.h](file:///home/work/code/runtime_develop/pkg_inc/runtime/runtime/dev.h)) 及 [api_c_device.cc](file:///home/work/code/runtime_develop/src/runtime/feature/src/api/api_c_device.cc)
- 新增 `rtAtomicOperationCapability` 与 `rtAtomicOperation` 两个枚举。枚举定义参考 `aclrtAtomicOperationCapability` 与 `aclrtAtomicOperation` 取掉 [acl](file:///home/work/code/runtime_develop/src/acl/aclrt_impl/device.cpp#136-148) 前缀。
- 提供 C 风格暴露接口，参数顺序及个数与在 acl 层的声明一致，`operations` 数组类型使用新的枚举：
```cpp
typedef enum rtAtomicOperationCapability {
    RT_ATOMIC_CAPABILITY_SIGNED = 1U << 0,
    RT_ATOMIC_CAPABILITY_UNSIGNED = 1U << 1,
    RT_ATOMIC_CAPABILITY_REDUCATION = 1U << 2,
    RT_ATOMIC_CAPABILITY_SCALAR8 = 1U << 3,
    RT_ATOMIC_CAPABILITY_SCALAR16 = 1U << 4,
    RT_ATOMIC_CAPABILITY_SCALAR32 = 1U << 5,
    RT_ATOMIC_CAPABILITY_SCALAR64 = 1U << 6,
    RT_ATOMIC_CAPABILITY_SCALAR128 = 1U << 7,
    RT_ATOMIC_CAPABILITY_VECTOR32X4 = 1U << 8,
} rtAtomicOperationCapability;

typedef enum rtAtomicOperation {
    RT_ATOMIC_OPERATION_INTEGER_ADD = 0,
    RT_ATOMIC_OPERATION_INTEGER_MIN = 1,
    RT_ATOMIC_OPERATION_INTEGER_MAX = 2,
    RT_ATOMIC_OPERATION_INTEGER_INCREMENT = 3,
    RT_ATOMIC_OPERATION_INTEGER_DECREMENT = 4,
    RT_ATOMIC_OPERATION_AND = 5,
    RT_ATOMIC_OPERATION_OR = 6,
    RT_ATOMIC_OPERATION_XOR = 7,
    RT_ATOMIC_OPERATION_EXCHANGE = 8,
    RT_ATOMIC_OPERATION_CAS = 9,
    RT_ATOMIC_OPERATION_FLOAT_ADD = 10,
    RT_ATOMIC_OPERATION_FLOAT_MIN = 11,
    RT_ATOMIC_OPERATION_FLOAT_MAX = 12,

    RT_ATOMIC_OPERATION_DMA_ADD = 30,
    RT_ATOMIC_OPERATION_DMA_MIN = 31,
    RT_ATOMIC_OPERATION_DMA_MAX = 32,

    RT_ATOMIC_OPERATION_SIMD_SCALAR_ADD = 40,
    RT_ATOMIC_OPERATION_SIMD_SCALAR_MIN = 41,
    RT_ATOMIC_OPERATION_SIMD_SCALAR_MAX = 42,
    RT_ATOMIC_OPERATION_SIMD_SCALAR_CAS = 43,
    RT_ATOMIC_OPERATION_SIMD_SCALAR_EXCH = 44,
} rtAtomicOperation;

RTS_API rtError_t rtDeviceGetHostAtomicCapabilities(uint32_t *capabilities, const rtAtomicOperation *operations,
    const uint32_t count, uint32_t deviceId);

RTS_API rtError_t rtDeviceGetP2PAtomicCapabilities(uint32_t *capabilities, const rtAtomicOperation *operations,
    const uint32_t count, uint32_t srcDeviceId, uint32_t dstDeviceId);
```
- 这些包装函数内首先会通过 `Api::Instance()` 拿到 [Api](file:///home/work/code/runtime_develop/src/runtime/feature/src/api/api.hpp#116-117) 实例，再调用真实的内部同名方法。

#### [MODIFY] [api_c_tiny_stub.cc](file:///home/work/code/runtime_develop/src/runtime/feature/src/api/api_c_tiny_stub.cc)
- 在 [src/runtime/feature/src/api/api_c_tiny_stub.cc](file:///home/work/code/runtime_develop/src/runtime/feature/src/api/api_c_tiny_stub.cc) 中为这两个新增的 rt 接口提供 stub 实现，直接返回 `ACL_RT_SUCCESS`。

---

### Internal API Implementation Layer

#### [MODIFY] [api_error.cc](file:///home/work/code/runtime_develop/src/runtime/feature/src/api_impl/api_error.cc)
- 依据 [api.hpp](file:///home/work/code/runtime_develop/src/runtime/feature/inc/dfx_api.hpp) 的继承关系，此处承担接口参数校验。
  - 完善参数校验，包括：
    1. `capabilities` 指针非空；
    2. `operations` 指针非空；
    3. `count` 不为 0 且等于数组大小（当前count仅作为一个维度传递）；
    4. 传入的 `operations` 是否为无法识别的操作枚举类型；
    5. 传入的目标 `deviceId`（或 srcDevice、dstDevice）是否为合法的 device id。针对 P2P 场景，还要检查 `srcDeviceId` 和 `dstDeviceId` 不能是同一个设备。
- 经过参数校验拦截后，再调度 `impl_->GetHostAtomicCapabilities`/[GetP2PAtomicCapabilities](file:///home/work/code/runtime_develop/src/runtime/feature/src/profiler/api_profile_decorator.cc#785-793) 进入实质业务逻辑。

#### [MODIFY] [api_impl.cc](file:///home/work/code/runtime_develop/src/runtime/feature/src/api_impl/api_impl.cc)
- 承担具体的业务获取逻辑（去掉原有在此文件中的参数校验负担）：
  - **Host Atomic 逻辑**：
    1. 获取硬件属性 `hostAtomicCapabilities`，若为 0 立即返回全 0 结果。
    2. 判断是否调用驱动接口获取拓扑：根据 `chipType` 进行判断，只有 `CHIP_910_B_93` 及 `CHIP_DAVID` 需要调用驱动接口获取拓扑，其他芯片类型直接返回 0。
    3. 获取设备连接状态：`curDrv->GetDeviceInfo(deviceId, MODULE_TYPE_SYSTEM, INFO_TYPE_HD_CONNECT_TYPE, &topoInfo)`。
    4. 若拓扑 `topoInfo` 是 `HOST_DEVICE_CONNECT_TYPE_PCIE` 或 `HOST_DEVICE_CONNECT_TYPE_HCCS`，不支持 atomic 能力，将 capabilities 直接返回 0，不需要进一步判断 operation。
    5. 若拓扑 `topoInfo` 是 `HOST_DEVICE_CONNECT_TYPE_UB`，支持 atomic，结合 operation 类型返回对应的 capabilities 掩码。
  - **P2P Atomic 逻辑**：
    1. 提取 P2P 初始能力属性 `p2pAtomicCapabilities`，如果为 0，则置 0 即返。
    2. 增加芯片类型判断：判断是否调用驱动接口获取拓扑，根据 `chipType` 进行判断，只有 `CHIP_910_B_93` 及 `CHIP_DAVID` 需要调用驱动接口获取拓扑，其他芯片类型直接返回 0。
    3. 调用驱动接口查询连通的 P2P 拓扑能力：`curDrv->GetPairDevicesInfo(srcDeviceId, dstDeviceId, DEVS_INFO_TYPE_TOPOLOGY, &topoInfo)`。
    3. 若返回拓扑 `topoInfo` 为 `TOPOLOGY_PIX`、`TOPOLOGY_PHB` 或是 `TOPOLOGY_SYS`，不支持 Atomic 能力，capabilities 直接返回 0，不需要判断 operation 类型。
    4. 若拓扑为 `TOPOLOGY_HCCS`、`TOPOLOGY_HCCS_SW`、`TOPOLOGY_SIO` 或 `TOPOLOGY_UB` 等，则是支持 atomic 的，根据具体的 operation 结合底层能力位图进行返回。

---

### Top-Level ACL Wrappers

#### [MODIFY] [acl_rt.h](file:///home/work/code/runtime_develop/include/external/acl/acl_rt.h)
- 增加新增的 [aclrtDeviceGetHostAtomicCapabilities](file:///home/work/code/runtime_develop/src/acl/aclrt_impl/device.cpp#397-409) 与 [aclrtDeviceGetP2PAtomicCapabilities](file:///home/work/code/runtime_develop/src/acl/aclrt_impl/device.cpp#421-435) API 的接口声明及参数枚举说明。
- 新增 `aclrtAtomicOperationCapability` 枚举，用于表示 atomic process capabilities 的位图掩码（例如支持 SIGNED, UNSIGNED, SCALAR32 等粒度）。
- 新增 `aclrtAtomicOperation` 枚举，用于表示具体的 atomic process operation 种类操作（例如 ADD, MIN, MAX 等）。
- 声明参数顺序保持为 [(capabilities, operations, count, devices)](file:///home/work/code/runtime_develop/src/runtime/feature/src/api/api.hpp#116-117)。
```c
aclError aclrtDeviceGetHostAtomicCapabilities(uint32_t* capabilities, const aclrtAtomicOperation* operations, const uint32_t count, uint32_t deviceId);
aclError aclrtDeviceGetP2PAtomicCapabilities(uint32_t* capabilities, const aclrtAtomicOperation* operations, const uint32_t count, uint32_t srcDeviceId, uint32_t dstDeviceId);
```

#### [MODIFY] [device.cpp](file:///home/work/code/runtime_develop/src/acl/aclrt_impl/device.cpp)
**接口调用路径说明：**
- **Host Atomic Capabilities ([aclrtDeviceGetHostAtomicCapabilities](file:///home/work/code/runtime_develop/src/acl/aclrt_impl/device.cpp#397-409))**：
  封装提供 API 入口，执行 `ACL_PROFILING_REG` 日志、Trace 埋点及指针非空防呆校验等。
  内部调用同文件内的 [aclrtDeviceGetHostAtomicCapabilitiesImpl](file:///home/work/code/runtime_develop/src/acl/aclrt_impl/device.cpp#386-396)，随后进入 runtime 的 C 风格接口层：调用调序后的 [rtDeviceGetHostAtomicCapabilities](file:///home/work/code/runtime_develop/src/runtime/feature/src/api/api_c_device.cc#582-592) -> `Api::Instance()->GetHostAtomicCapabilities` -> [ApiErrorDecorator](file:///home/work/code/runtime_develop/src/runtime/feature/src/api_impl/api_error.cc#40-43) 层参数验证 -> [ApiImpl](file:///home/work/code/runtime_develop/src/runtime/feature/src/api_impl/api_impl.hpp#32-790) 真实取值与拓扑判断逻辑。
- **P2P Atomic Capabilities ([aclrtDeviceGetP2PAtomicCapabilities](file:///home/work/code/runtime_develop/src/acl/aclrt_impl/device.cpp#421-435))**：
  封装入口函数，执行指针非空检查、日志与 Profiling 埋点。
  内部调用同文件内的 [aclrtDeviceGetP2PAtomicCapabilitiesImpl](file:///home/work/code/runtime_develop/src/acl/aclrt_impl/device.cpp#410-420)，随后下钻到：[rtDeviceGetP2PAtomicCapabilities](file:///home/work/code/runtime_develop/src/runtime/feature/src/api/api_c_tiny_stub.cc#1077-1088) -> `Api::Instance()->GetP2PAtomicCapabilities` -> [ApiErrorDecorator](file:///home/work/code/runtime_develop/src/runtime/feature/src/api_impl/api_error.cc#40-43) -> [ApiImpl](file:///home/work/code/runtime_develop/src/runtime/feature/src/api_impl/api_impl.hpp#32-790) 真实取值与拓扑判断逻辑。

## Verification Plan

### Automated Tests
1. **UT - RT 接口直接覆盖**: 
   将位于运行时单测套件 `tests/ut/acl/` 或相关的 gtest 执行目标。新增 mock 测试以拦截对 `GetDeviceInfo(..., INFO_TYPE_HD_CONNECT_TYPE, ...)` 和 `GetPairDevicesInfo(..., DEVS_INFO_TYPE_TOPOLOGY, ...)` 的调用。
2. **测试场景编排**: 
   - 验证 **针对非白名单芯片拦截**: 当 `chipType` 不在白名单时，不应触发 Mock 下层的 Driver HAL 访问。
   - 验证 **有效拓扑返回**: 给予不同 `HOST_DEVICE_CONNECT_TYPE_PCIE` 和 `TOPOLOGY_HCCS` 的 Mock 行为，检查 `capabilities` 结果位图的剥离是否正常工作。

### Manual Verification
1. 编译并安装构建出的包于单 NPU (PCIe) 和 多 NPU 互联设备 (含 HCCS)。
2. 通过一段微小的测试可执行程序 (Cpp 样例) 分配内存并直接调用 `aclrtDeviceGetHostAtomicCapabilities` 和 `aclrtDeviceGetP2PAtomicCapabilities` 接口，断言返回不支持的操作确实表现为 0 以及支持情况与拓扑严格对应。
