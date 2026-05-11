# GitCode Issue: 对标 CUDA Runtime API 符号接口

## Issue 信息

| 字段 | 值 |
|------|-----|
| **Title** | [Requirement|需求建议]: 对标 CUDA Runtime API 符号接口，提供符号地址查询与内存拷贝功能 |
| **Labels** | requirement |
| **Issue Type** | 任务 |
| **Assignee** | 待分配 |

---

## Issue Body

### Backgroud（背景信息）

当前 CANN Runtime 缺少对标 CUDA Runtime API 的符号接口功能，用户无法：
1. 查询设备端全局变量的地址（对标 cudaGetSymbolAddress）
2. 查询设备端全局变量的大小（对标 cudaGetSymbolSize）
3. 从设备端全局变量拷贝数据（对标 cudaMemcpyFromSymbol）
4. 向设备端全局变量拷贝数据（对标 cudaMemcpyToSymbol）

**CUDA 用户迁移痛点**：
- CUDA 程序中广泛使用 `__device__` 全局变量存储常量数据（如权重表、配置参数）
- 用户代码使用 cudaGetSymbolAddress 获取设备地址后进行初始化或更新
- 迁移到 Ascend 平台后，无对应接口，需要修改应用代码架构

**相关功能缺口**：

| CUDA 接口 | Ascend 对应接口 | 状态 |
|----------|----------------|------|
| __cudaRegisterFatBinary | aclrtBinaryLoad | ✅ 已存在 |
| __cudaRegisterFunction | aclrtBinaryGetFunction | ✅ 已存在 |
| __cudaRegisterVar | rtRegisterVariable | ❌ 缺失（本次新增） |
| cudaGetSymbolAddress | aclrtGetSymbolAddress | ❌ 缺失（本次新增） |
| cudaGetSymbolSize | aclrtGetSymbolSize | ❌ 缺失（本次新增） |
| cudaMemcpyFromSymbol | aclrtMemcpyFromSymbol | ❌ 缺失（本次新增） |
| cudaMemcpyToSymbol | aclrtMemcpyToSymbol | ❌ 缺失（本次新增） |

### Origin（信息来源）

需求来源：对标 CUDA Runtime API 需求列表中第 21-25 项，属于设备端变量符号管理功能缺口。由 Runtime 团队发起，补齐符号接口功能矩阵。

### Benefit / Necessity（价值/作用）

**核心价值**：
1. **降低 CUDA 迁移成本**：提供与 CUDA 一致的符号接口，用户无需修改应用架构
2. **补齐功能缺口**：完善 Runtime API 功能矩阵，对标 CUDA 全套符号管理接口
3. **支持 Ascend C 全局变量**：`__aicore__` 全局变量（对标 CUDA `__device__`）可通过符号接口访问

**应用场景**：
- **常量数据初始化**：编译时定义设备端全局变量，运行时通过符号拷贝初始化
- **动态参数更新**：训练过程中动态更新设备端权重表或配置参数
- **跨算子数据共享**：多个算子共享同一设备端全局变量，减少数据传递开销
- **结果读取**：读取设备端统计计数器、错误标志等全局状态

**用户迁移示例**：

```cpp
// CUDA 原有代码
__device__ float d_weights[256];
cudaGetSymbolAddress(&devPtr, d_weights);
cudaMemcpyToSymbol(d_weights, h_weights, 256 * sizeof(float));

// Ascend C 对应代码（本次需求支持）
__aicore__ half g_weights[256];
aclrtGetSymbolAddress(g_weights, &devPtr);
aclrtMemcpyToSymbol(g_weights, h_weights, 256 * sizeof(half));
```

### Design（设计方案）

#### 1. 模块架构分层

```
┌─────────────────────────────────────────────────────────────────────┐
│                          ACL 对外接口层                               │
│  aclrtGetSymbolAddress | aclrtGetSymbolSize | aclrtMemcpyFromSymbol │
│  aclrtMemcpyFromSymbolAsync | aclrtMemcpyToSymbol | ...             │
├─────────────────────────────────────────────────────────────────────┤
│                          ACL 实现层 (symbol.cpp)                      │
│  参数校验 | Profiling 注册 | rtSymbolLookup 调用 | rtMemcpy 调用      │
├─────────────────────────────────────────────────────────────────────┤
│                          RT API 层 (api_c_symbol.cc)                  │
│  rtRegisterVariable | rtSymbolLookup                                │
│  错误码转换 (GetRtExtErrCodeAndSetGlobalErr)                          │
├─────────────────────────────────────────────────────────────────────┤
│                          符号管理层 (SymbolTable)                      │
│  Register | Lookup | GetDeviceAddress | GetSize | RemoveByBinHandle │
├─────────────────────────────────────────────────────────────────────┤
│                          核心依赖层                                    │
│  Program::SymbolOffset | Program::baseAddrAlign_[deviceId]          │
│  rtMemcpy | rtMemcpyAsync                                            │
└─────────────────────────────────────────────────────────────────────┘
```

#### 2. 新增接口列表

| 接口名称 | 功能描述 | 对标 CUDA 接口 |
|---------|---------|---------------|
| aclrtGetSymbolAddress | 获取符号设备地址 | cudaGetSymbolAddress |
| aclrtGetSymbolSize | 获取符号大小 | cudaGetSymbolSize |
| aclrtMemcpyFromSymbol | 从符号拷贝数据（同步） | cudaMemcpyFromSymbol |
| aclrtMemcpyFromSymbolAsync | 从符号拷贝数据（异步） | cudaMemcpyFromSymbolAsync |
| aclrtMemcpyToSymbol | 拷贝数据到符号（同步） | cudaMemcpyToSymbol |
| aclrtMemcpyToSymbolAsync | 拷贝数据到符号（异步） | cudaMemcpyToSymbolAsync |
| rtRegisterVariable | 注册符号映射关系（pkg_inc） | __cudaRegisterVar |

**kind 参数限制（对标 CUDA）**：

符号拷贝接口的 kind 参数比通用 memcpy 更严格：

| 接口 | 支持的 kind | 不支持的 kind |
|------|------------|--------------|
| aclrtMemcpyFromSymbol / aclrtMemcpyFromSymbolAsync | `ACL_MEMCPY_DEVICE_TO_HOST`、`ACL_MEMCPY_DEFAULT` | `ACL_MEMCPY_HOST_TO_DEVICE`、`ACL_MEMCPY_DEVICE_TO_DEVICE`、`ACL_MEMCPY_HOST_TO_HOST` |
| aclrtMemcpyToSymbol / aclrtMemcpyToSymbolAsync | `ACL_MEMCPY_HOST_TO_DEVICE`、`ACL_MEMCPY_DEFAULT` | `ACL_MEMCPY_DEVICE_TO_HOST`、`ACL_MEMCPY_DEVICE_TO_DEVICE`、`ACL_MEMCPY_HOST_TO_HOST` |

不支持的 kind 值返回 `ACL_ERROR_INVALID_PARAM`，不支持自动纠错。

#### 3. 数据结构设计

**SymbolEntry 结构体**：

| 字段 | 类型 | 说明 | 来源 |
|-----|------|------|------|
| binHandle | void* | Program 指针（binary handle） | rtRegisterVariable 参数 |
| hostVar | const void* | host 符号指针，作为查找键 | rtRegisterVariable 参数 |
| deviceVarName | const char* | 设备符号名称（编译器传入的静态字符串） | rtRegisterVariable 参数 |
| deviceSymbolOffset | uint32_t | 设备符号偏移量 | Program::SymbolOffset() |
| deviceSymbolSize | uint32_t | 符号大小 | rtRegisterVariable 参数 |
| flags | uint32_t | 符号属性标志（bit0: ext; bit1: global） | rtRegisterVariable 参数 |

**SymbolTable 类（单例）**：

| 方法 | 功能说明 |
|------|---------|
| Instance() | 获取单例实例 |
| Register() | 注册符号到符号表 |
| Lookup() | 根据 hostVar 查找符号 |
| GetDeviceAddress() | 获取符号设备地址 |
| GetSize() | 获取符号大小 |
| RemoveByBinHandle() | 按 binHandle 移除符号（Program 销毁时调用） |

**设计要点**：
- 单例模式：全局唯一实例，避免全局变量直接暴露
- 禁止拷贝：继承 NoCopy，防止意外复制
- 线程安全：使用 std::mutex 保护 symbolMap_ 的读写操作
- 键设计：使用 hostVar 作为查找键，O(log n) 查找效率

#### 4. 符号注册流程

**流程步骤**：
1. 编译器生成 rtRegisterVariable 注册代码，插入到用户代码中
2. RT API 层接收参数：binHandle、hostVar、deviceVarName、size、flags
3. 调用 SymbolTable::Instance()->Register() 注册符号
4. 通过 Program::SymbolOffset(deviceVarName) 获取设备符号偏移量
5. 若偏移量为 UINT32_MAX，返回 RT_ERROR_INVALID_SYMBOL（符号未找到）
6. 构建 SymbolEntry 并存入 symbolMap_，hostVar 作为 Key
7. 若已注册，更新现有条目并打印 warning 日志

**注册时机**：
- CUDA：程序启动时自动注册（静态初始化器，在 main() 前执行）
- CANN：编译器在用户代码中插入调用，运行时按需执行

#### 5. 符号地址计算公式

```
deviceSymbolAddr = Program::baseAddrAlign_[deviceId] + entry->deviceSymbolOffset

其中:
- baseAddrAlign_[deviceId]: binary 加载到 Device 后的基地址（每个 device 不同）
- deviceSymbolOffset: 符号在 binary 内的偏移量（注册时从 ELF 解析）
```

#### 6. 符号地址查询流程

**流程步骤**：
1. ACL impl 层校验参数（symbol、devPtr 非 NULL）
2. 注册 profiling（ACL_PROFILING_REG）
3. 调用 rtSymbolLookup(symbol, &devPtr, &size)
4. RT API 层获取当前 Context 和 deviceId
5. 调用 SymbolTable::Instance()->GetDeviceAddress(hostVar, deviceId)
6. 符号表通过 Lookup(hostVar) 查找 SymbolEntry
7. 获取 Program::GetBinAlignBaseAddr(deviceId)
8. 计算 devPtr = baseAddr + deviceSymbolOffset
9. 错误码转换：GetRtExtErrCodeAndSetGlobalErr 转换为 ACL 外部错误码
10. 返回结果

#### 7. 符号内存拷贝流程

**流程步骤**：
1. ACL impl 层校验参数（dst/src/symbol 非 NULL、count > 0、dstMax >= count）
2. 注册 profiling
3. 调用 rtSymbolLookup 获取 devPtr 和 symbolSize
4. 校验 offset + count <= symbolSize（防止越界）
5. 转换 MemcpyKind（ACL_MEMCPY_* → RT_MEMCPY_*）
6. 计算 srcAddr/dstAddr = devPtr + offset
7. 调用 rtMemcpy（同步）或 rtMemcpyAsync（异步）
8. 返回结果

#### 8. Lazy Load 触发机制

符号查找时自动触发 lazy load，确保二进制已加载到设备：

**触发位置**：SymbolTable::GetDeviceAddress()

**流程**：
1. Lookup(hostVar) 获取 SymbolEntry
2. Program *prog = entry->binHandle
3. error = prog->CheckLoaded2Device() - 若 isLazyLoad=true 且未加载，触发 Load2Device
4. Runtime::BinaryLoad(device, prog) 加载到设备
5. 设置 prog->baseAddrAlign_[deviceId]
6. 继续计算符号地址

**触发时机**：
- LaunchKernel 时：Kernel::GetFunctionDevAddr 调用 CheckLoaded2Device
- 符号查找时：GetDeviceAddress 调用 CheckLoaded2Device（新增）

#### 9. 多设备场景处理

**跨设备访问限制**：

| 场景 | 行为 | 说明 |
|-----|------|------|
| 符号注册 | 与 Device 无关 | 注册时仅存储 hostVar → offset 映射 |
| Device 0 首次查询 | 触发 lazy load 到 Device 0 | 设置 `baseAddrAlign_[0]` |
| Device 1 首次查询 | 触发 lazy load 到 Device 1 | 设置 `baseAddrAlign_[1]` |
| 切换 Device 后查询 | 返回对应设备地址 | `devPtr[0] != devPtr[1]` |

**关键点**：
- 符号查询/拷贝必须在目标 Device 的 Context 中执行
- 同一符号在不同设备返回不同地址（基地址不同）
- 每个设备首次访问触发独立的 lazy load

**代码示例**：
```cpp
// Device 0 首次查询，触发 lazy load
aclrtSetDevice(0);
aclrtGetSymbolAddress(&symbol, &devPtr0);  // baseAddrAlign_[0] + offset

// Device 1 首次查询，触发 lazy load
aclrtSetDevice(1);
aclrtGetSymbolAddress(&symbol, &devPtr1);  // baseAddrAlign_[1] + offset

// 不同设备返回不同地址
assert(devPtr0 != devPtr1);
```

#### 10. 符号表清理机制

符号表清理在 Program::~Program() 析构函数中触发：

**清理位置**：
```cpp
Program::~Program()
{
    SymbolTable::Instance()->RemoveByBinHandle(static_cast<void *>(this));
    // ... 清理 KernelTable_ 等其他资源
}
```

**触发路径**：
- aclrtBinaryUnLoad → delete binHandle → Program::~Program → 清理符号表
- rtDevBinaryUnRegister → Runtime::PutProgram → delete prog → Program::~Program → 清理符号表
- Runtime 析构 → 遍历 programAllocator_ → delete programInst → Program::~Program → 清理符号表

**设计优势**：
- 参考 Kernel 函数表清理模式，一处实现覆盖所有卸载路径
- 避免显式卸载和隐式卸载清理逻辑不一致的问题

#### 11. 错误码设计

**分层转换机制**：

| 层级 | 错误码 | 编号 | 说明 |
|-----|--------|------|------|
| RT 内部层 | RT_ERROR_INVALID_SYMBOL | 0x07090008 | 符号未找到 |
| RT API 层 | ACL_ERROR_RT_INVALID_SYMBOL | 107041 | 通过 GetRtExtErrCodeAndSetGlobalErr 转换 |
| ACL impl 层 | 直接返回 | - | 使用 ACL_GET_ERRCODE_RTS |

**转换流程**：
```
RT 内部层 → GetRtExtErrCodeAndSetGlobalErr → errcode_manage.cc 映射表 → ACL 外部错误码
```

**参数校验错误码**：

| 校验失败场景 | 返回错误码 | 校验位置 |
|------------|----------|---------|
| symbol 为 NULL | ACL_ERROR_INVALID_PARAM | ACL impl 层 |
| devPtr/size 为 NULL | ACL_ERROR_INVALID_PARAM | ACL impl 层 |
| count == 0 | ACL_SUCCESS（无操作，与 CUDA 对齐） | ACL impl 层 |
| count > dstMax | ACL_ERROR_INVALID_PARAM | ACL impl 层 |
| kind 非法（FromSymbol 非 D2H/DEFAULT） | ACL_ERROR_INVALID_PARAM | ACL impl 层 |
| kind 非法（ToSymbol 非 H2D/DEFAULT） | ACL_ERROR_INVALID_PARAM | ACL impl 层 |
| offset + count > symbolSize | ACL_ERROR_INVALID_PARAM | ACL impl 层 |
| 符号未找到 | ACL_ERROR_RT_INVALID_SYMBOL | RT API 层 |
| context 为 NULL | ACL_ERROR_RT_CONTEXT_NULL | RT API 层 |

#### 12. 参数校验规则

| 接口 | 参数 | 校验规则 | 错误码 |
|-----|------|---------|-------|
| aclrtGetSymbolAddress | symbol | 非 NULL | ACL_ERROR_INVALID_PARAM |
| aclrtGetSymbolAddress | devPtr | 非 NULL | ACL_ERROR_INVALID_PARAM |
| aclrtGetSymbolSize | symbol | 非 NULL | ACL_ERROR_INVALID_PARAM |
| aclrtGetSymbolSize | size | 非 NULL | ACL_ERROR_INVALID_PARAM |
| aclrtMemcpyFromSymbol | dst | 非 NULL | ACL_ERROR_INVALID_PARAM |
| aclrtMemcpyFromSymbol | dstMax | > 0 且 >= count | ACL_ERROR_INVALID_PARAM |
| aclrtMemcpyFromSymbol | count | > 0 | ACL_ERROR_INVALID_PARAM |
| aclrtMemcpyFromSymbol | offset + count | <= symbolSize | ACL_ERROR_INVALID_PARAM |
| aclrtMemcpyFromSymbol | kind | 有效范围 | ACL_ERROR_INVALID_PARAM |
| aclrtMemcpyToSymbol | src | 非 NULL | ACL_ERROR_INVALID_PARAM |
| aclrtMemcpyToSymbolAsync | stream | 非 NULL | ACL_ERROR_INVALID_PARAM |

#### 13. 并发安全性设计

**线程安全保证**：
- SymbolTable 所有公共方法均使用 std::mutex 保护
- 符号查找返回的 SymbolEntry 为稳定引用，不涉及动态分配
- RemoveByBinHandle 使用 mutex 保护，避免 Program 销毁与符号查找并发时的 UAF

**并发场景分析**：
- 多线程并发注册符号：mutex 保护 symbolMap_ 写操作
- 多线程并发查找符号：mutex 保护 symbolMap_ 读操作
- Program 销毁与符号查找并发：RemoveByBinHandle 使用 mutex 保护

#### 14. 与普通 memcpy 的区别

| 对比项 | aclrtMemcpy | aclrtMemcpyToSymbol |
|-------|------------|-------------------|
| 目标地址 | 直接传入设备地址 | 使用符号名间接获取地址 |
| 地址来源 | 用户自行管理 | 符号表自动解析 |
| 越界检查 | 无 | 校验 offset + count <= symbolSize |
| 适用场景 | 已知设备地址的拷贝 | 设备端全局变量初始化/更新 |

#### 15. 文件变更概要

**新增文件（5 个）**：
- `src/runtime/core/inc/symbol/symbol_table.hpp` - 符号表管理类头文件
- `src/runtime/core/src/symbol/symbol_table.cpp` - 符号表管理类实现
- `src/inc/runtime/rt_inner_symbols.h` - RT 符号接口头文件 (pkg_inc)
- `src/runtime/api/api_c_symbol.cc` - RT C 层符号接口实现
- `src/acl/aclrt_impl/symbol.cpp` - ACL 符号接口实现

**修改文件（12 个）**：
- `include/external/acl/acl_rt.h` - 新增 6 个 ACL 接口声明
- `include/external/acl/error_codes/rt_error_codes.h` - 新增 ACL_ERROR_RT_INVALID_SYMBOL
- `src/runtime/core/inc/common/internal_error_define.hpp` - 新增 RT_ERROR_INVALID_SYMBOL
- `src/runtime/core/src/common/errcode_manage.cc` - 新增错误码映射
- `src/runtime/core/src/kernel/program.cc` - Program::~Program 添加符号表清理
- `src/runtime/core/src/symbol/symbol_table.cpp` - GetDeviceAddress 添加 lazy load 触发
- `src/acl/aclrt_impl/acl_rt_wrapper.h` - 注册新接口到 wrapper
- `src/acl/common/prof_reporter.h` - 新增 profiling 枚举值
- `src/runtime/api/api_c_tiny_stub.cc` - 新增 stub 实现
- `src/runtime/cmake/runtime.cmake` - 添加新源文件
- `src/acl/aclrt_impl/CMakeLists.txt` - 添加 symbol.cpp

#### 16. 测试设计

| 测试类别 | 关键测试项 | 测试方法 |
|:-------|:----|:--- |
| 功能 | 符号地址查询正常路径 | Mock rtSymbolLookup 返回成功 |
| 功能 | 符号大小查询正常路径 | Mock rtSymbolLookup 返回成功 |
| 功能 | 符号拷贝正常路径 | Mock rtSymbolLookup + rtMemcpy 成功 |
| 功能 | 异步符号拷贝正常路径 | Mock rtSymbolLookup + rtMemcpyAsync 成功 |
| 功能 | 符号未找到场景 | Mock rtSymbolLookup 返回 RT_ERROR_INVALID_SYMBOL |
| 异常 | symbol 为 NULL | 直接调用，校验返回值 |
| 异常 | devPtr/size 为 NULL | 直接调用，校验返回值 |
| 异常 | count 越界 | Mock rtSymbolLookup 设置 symbolSize |
| 异常 | offset + count > symbolSize | Mock rtSymbolLookup 设置 symbolSize |
| 异常 | kind 非法（FromSymbol 用 H2D） | 传入 ACL_MEMCPY_HOST_TO_DEVICE，校验返回 ACL_ERROR_INVALID_PARAM |
| 异常 | kind 非法（ToSymbol 用 D2H） | 传入 ACL_MEMCPY_DEVICE_TO_HOST，校验返回 ACL_ERROR_INVALID_PARAM |
| 并发 | 多线程注册符号 | 使用 SymbolTable 并发注册，校验数据一致性 |
| 兼容性 | 错误码值校验 | 验证 ACL_ERROR_RT_INVALID_SYMBOL == 107041 |
| 集成 | Program 销毁清理符号表 | delete Program，校验符号表清理 |
| 集成 | Lazy Load 触发加载 | 符号查找时未加载，校验自动触发加载 |

---

## 实现状态

| 模块 | 状态 | 说明 |
|------|------|------|
| 符号表数据结构 | ✅ 已完成 | SymbolEntry + SymbolTable 单例 |
| 符号注册接口 | ✅ 已完成 | rtRegisterVariable + SymbolTable::Register |
| 符号查询接口 | ✅ 已完成 | aclrtGetSymbolAddress + rtSymbolLookup |
| 符号拷贝接口 | ✅ 已完成 | 6 个 ACL 接口实现 |
| Lazy Load 支持 | ✅ 已完成 | GetDeviceAddress 添加 CheckLoaded2Device |
| 符号表清理 | ✅ 已完成 | Program::~Program 添加 RemoveByBinHandle |
| 错误码机制 | ✅ 已完成 | RT 内部码 + ACL 外部码转换 |
| Profiling 支持 | ✅ 已完成 | 6 个接口注册 profiling 枚举 |
| 单元测试 | 📝 待补充 | ACL 层 + RT 层 UT |