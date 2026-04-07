# Runtime领域 SocVersion 重构优化设计文档

## 1 背景

当前 Runtime 代码中存在以下问题：

1. **MacroInit 硬编码芯片规格**：Runtime 在 `MacroInit` 和各平台的 `dev_info_proc_func.cc` 中硬编码了每款芯片的调度规格，每新增一款芯片都需要修改业务代码，维护成本高且不灵活。
2. **RtMacroValue 结构臃肿**：`RtMacroValue` 结构体包含 20 个字段，部分字段已废弃，其余字段需迁移到 DevProperties。结构体需重构为 `RtIniAttributes`，仅保留 4 个从 ini 读取的核心调度字段。
3. **芯片规格查询接口冗余**：存在多个已无人调用的芯片规格查询接口（如 `rtGetAiCoreMemoryRates` 等），需要清理。
4. **目录名与 soc version 耦合**：`feature/cce_file/ascend950` 目录名仍使用芯片名称，需改为 npu-arch 编码以解耦。

CANN 已有 platformInfo 模块（基于 ini 配置文件）提供芯片规格定义，Runtime 应统一对接 platformInfo，实现芯片规格定义同源，避免硬编码。

## 2 涉及范围

本次重构涉及以下 5 项工作：

| 序号 | 工作项 | 说明 |
| --- | --- | --- |
| 1 | MacroInit 删除 | 删除各平台 `dev_info_proc_func.cc` 中的 MacroInit 硬编码逻辑，统一从 ini 文件读取 |
| 2 | ini 文件解析 | 所有芯片平台统一通过 platformInfo 的 ini 配置获取调度规格 |
| 3 | RtMacroValue 重构 | 将 RtMacroValue 重命名为 RtIniAttributes，原有 20 个字段全部删除，替换为 4 个 ini 读取字段（normalStreamNum / normalStreamDepth / hugeStreamNum / hugeStreamDepth）；16 个字段迁移到 DevProperties（其中 5 个从 RtIniAttributes 赋值，11 个由 `dev_info_reg.cc` 注册），4 个废弃字段直接删除 |
| 4 | cce_file 目录名修改 | `feature/cce_file/ascend950` 改为 `feature/cce_file/dav_3510` |
| 5 | 5 个接口删除 | 删除 5 个无人调用的芯片规格查询接口 |

## 3 现状分析

### 3.1 MacroInit 现状

当前 MacroInit 采用平台注册机制，每个芯片平台在 `dev_info_proc_func.cc` 中注册自己的初始化函数：

```
src/runtime/config/
├── 610_lite/dev_info_proc_func.cc   → MacroInit610Lite()
├── 910_96/dev_info_proc_func.cc     → MacroInitSolomon()
├── 910_B_93/dev_info_proc_func.cc   → MacroInit910B()
├── 950/dev_info_proc_func.cc        → MacroInitDavid()
├── adc/dev_info_proc_func.cc        → MacroInitMdc()
├── as31xm1/dev_info_proc_func.cc    → MacroInitAS31XM1()
├── cloud/dev_info_proc_func.cc      → MacroInitCloud()
├── dc/dev_info_proc_func.cc         → MacroInitDc()
├── mc62cm12a/dev_info_proc_func.cc  → MacroInitMC62CM12A()
├── mini/dev_info_proc_func.cc       → MacroInitMini()
├── mini_v3/dev_info_proc_func.cc    → MacroInitMiniV3()
└── tiny/dev_info_proc_func.cc       → MacroInitMini5612()
```

调用流程：

```
Runtime::Open() / rtSetSocVersion()
    → Runtime::MacroInit(chipType)
        → GET_DEV_INFO_PROC_FUNC(chipType, func)
        → func.macroInitFunc(socType, macroValue_)  // 硬编码赋值
```

其中 MDC（adc）和 610_lite 平台已部分支持从 ini 文件中读取规格（通过 `ParseIniFile`），其余平台全部为硬编码。

### 3.2 RtMacroValue 字段详细分析

当前结构体定义位于 `src/runtime/inc/device/dev_info.h`，共 20 个字段。以下逐字段分析其在各平台的取值、使用方和处理建议。

#### 3.2.1 maxPersistTaskNum

**含义**：进程内最大持久任务数（persistent task）上限。在构建 SQE 时，通过 `IsPersistentTaskFull()` 判断当前持久任务数是否达到上限（`persistentTaskid_.size() >= maxPersistTaskNum`），如果已满则在 `GetTaskRevFlag()` 中设置标志位要求 TS 回 CQE 进行任务回收，避免持久任务 ID 耗尽。该逻辑仅在 `isTaskBind == true` 时生效，即**模型下沉（model sink）场景**——GE 通过 `rtModelBindStream` 将流绑定到模型后（`Model::BindStream()` 中调用 `SetBindFlag(true)`，见 model.cc:431/457/606），该流上所有后续任务（Kernel/Memcpy/Notify/Reduce 等）的 SQE 构建都会走到 `IsPersistentTaskFull()` 判断。

> **注意**：`soc_version_design.md` 中描述"只有 1951 DC 用"，但从代码分析来看，**所有平台的模型下沉流都使用该字段**，代码中不存在平台条件判断。所有 12 个平台都注册了该字段的值（DC 为 32760，云端为 60000，mini 为 65535 等）。

**各平台取值**：

| 平台 | 值 | engineType |
| --- | --- | --- |
| default | 15000 | - |
| cloud | 60000 | HWTS |
| 910_B_93 / 910_96 | 60000 | STARS |
| 950 | 60000 | STARS |
| mini | 65535 | HWTS |
| mini_v3 / tiny | 65535 | STARS |
| dc | 32760 | HWTS |
| 610_lite / adc | 32760 | HWTS |
| as31xm1 / mc62cm12a | 32760 | STARS |


**使用方调用栈**：

```
核心判断逻辑：
IsPersistentTaskFull()（stream.cc:2766）—— 判断 persistentTaskid_.size() >= maxPersistTaskNum
  → GetTaskRevFlag(isTaskBind)（stream.cc:2225）—— 仅 isTaskBind==true 时走到该分支（行2227-2229）

GetTaskRevFlag 共 6 个调用点，全部在 ToCommand 路径中：

ToCommand()（task_manager.cc:685）
  → 行705-706: if (stream->GetBindFlag()) taskInfo->bindFlag = true
  → 行709-710: g_toCommandFunc[taskInfo->type](taskInfo, command)
    → ToCommandBodyForAicAivTask()（davinci_kernel_task.cc:313）→ GetTaskRevFlag（行342）
    → ToCommandBodyForAicpuTask()（davinci_kernel_task.cc:354）→ GetTaskRevFlag（行371）
    → ToCommandBodyForNotifyWaitTask()（task_info.cc:201）→ GetTaskRevFlag（行205）
    → ToCommandBodyForNotifyRecordTask()（notify_record_task.cc:89）→ GetTaskRevFlag（行89）
    → ToCommandBodyForReduceAsyncV2Task()（reduce_task.cc:62）→ GetTaskRevFlag（行91）
    → ToCommandBodyForMemcpyTask()（memory_task.cc:789）→ GetTaskRevFlag（行789）

ToCommand() 的上层调用（共 6 处）：
  1. Engine::SubmitTaskNormal()（engine.cc:165）→ ToCommand（行179）—— AICPU 流保存 task 场景
  2. Engine::SendTask()（engine.cc:1040）→ ToCommand（行1108）—— 非 STARS 平台任务发送
  3. AllocTaskAndSendDc()（task_submit/v100/task_submit.cc:132）→ ToCommand（行270）—— V100 DC 平台任务提交
  4. AsyncHwtsEngine::TaskToCommand()（async_hwts_engine.cc:478）→ ToCommand（行490）—— 异步 HWTS 引擎
  5. ProcAicpuTask()（task_submit/v200/task_david.cc:271）→ ToCommand（行278）—— David 平台 AICPU 流保存 task
  6. AllocTaskAndSendDavid()（task_submit/v200/task_david.cc:289）→ ToCommand（行300）—— David 平台 AICPU 流保存 task
```

**engineType 与平台对应关系**：

| engineType | 平台 |
| --- | --- |
| HWTS | dc / cloud / mini / nano / adc / 610_lite |
| STARS | 950 / 910_B_93 / 910_96 / mini_v3 / tiny / as31xm1 / mc62cm12a / kirin9030 / kirinx90 |
| 未注册 | bs9sx1a / xpu（仅注册平台库信息，无 DevProperties） |

**各平台调用栈分析**：

各平台通过不同的引擎类型（engineType）进入 ToCommand 路径，最终都会调用到 `GetTaskRevFlag` → `IsPersistentTaskFull` → 读取 `maxPersistTaskNum`：

```
【DC / Cloud 平台】（engineType = "HWTS"，使用 DirectHwtsEngine / AsyncHwtsEngine）

  路径1 - 普通任务发送：
    rtKernelLaunch 等用户 API
      → Engine::SubmitTask()（engine.cc:139）
        → Engine::SubmitTaskNormal()（engine.cc:165）
          → Engine::SendTask()（engine.cc:1040）
            → ToCommand()（engine.cc:1108）
              → GetTaskRevFlag() → IsPersistentTaskFull() → maxPersistTaskNum

  路径2 - 快速下发（fast launch）：
    rtKernelLaunch 等用户 API
      → Engine::SubmitTask()（engine.cc:139）
        → AllocTaskAndSend()（v100/task_submit.cc:46）
          → SubmitTaskDc()（v100/task_submit.cc:319）
            → AllocTaskAndSendDc()（v100/task_submit.cc:132）
              → ToCommand()（v100/task_submit.cc:270）
                → GetTaskRevFlag() → IsPersistentTaskFull() → maxPersistTaskNum

  路径3 - 异步 HWTS 引擎：
    AsyncHwtsEngine（DC 平台）发送线程
      → AsyncHwtsEngine::TaskToCommand()（async_hwts_engine.cc:478）
        → ToCommand()（async_hwts_engine.cc:490）
          → GetTaskRevFlag() → IsPersistentTaskFull() → maxPersistTaskNum

  路径4 - AICPU 流保存 task：
    Engine::SubmitTaskNormal()（engine.cc:165）
      → ToCommand()（engine.cc:179）—— AICPU 流 NeedSaveTask 场景
        → GetTaskRevFlag() → IsPersistentTaskFull() → maxPersistTaskNum


【David / 950 平台】（engineType = "STARS"，使用 StarsEngine + David 提交路径）

  注：SubmitTaskDavid()（v200/task_david.cc:530）在生产代码中已无调用点（仅 UT 中有调用），
  以下两条路径已废弃，maxPersistTaskNum 在该平台仅通过 STARS 平台的 AICPU 流保存 task 路径触发。

  路径1 - David 平台 AICPU 任务处理（已废弃，SubmitTaskDavid 无调用点）：
    rtKernelLaunch 等用户 API
      → SubmitTaskDavid()（v200/task_david.cc:530）
        → ProcAicpuTask()（v200/task_david.cc:271）
          → ToCommand()（v200/task_david.cc:278）
            → GetTaskRevFlag() → IsPersistentTaskFull() → maxPersistTaskNum

  路径2 - David 平台任务分配与发送（已废弃，SubmitTaskDavid 无调用点）：
    rtKernelLaunch 等用户 API
      → SubmitTaskDavid()（v200/task_david.cc:530）
        → AllocTaskAndSendDavid()（v200/task_david.cc:289）
          → ToCommand()（v200/task_david.cc:300）—— AICPU 流 NeedSaveTask 场景
            → GetTaskRevFlag() → IsPersistentTaskFull() → maxPersistTaskNum


【STARS 平台】（910_B_93 / 910_96 / mini_v3 / tiny / as31xm1 / mc62cm12a，engineType = "STARS"）

  注：STARS 平台流创建时 taskResMang_ 一定会被初始化（stream.cc:297 判断
  `!device_->IsStarsPlatform()` 为 false，必定进入 taskResMang_ 创建分支），
  因此 Engine::SubmitTask()（engine.cc:143）中 taskResMang_ != nullptr，
  始终走 AllocTaskAndSend() 分支，不会进入 SubmitTaskNormal() 流程。

  路径1 - 快速下发（唯一路径）：
    rtKernelLaunch 等用户 API
      → Engine::SubmitTask()（engine.cc:139）
        → AllocTaskAndSend()（v100/task_submit.cc:46）
          → SubmitTaskStars()（v100/task_submit.cc:604）
            → AllocTaskAndSendStars()（v100/task_submit.cc:397）
              → ToConstructSqe()（走 STARS SQE 路径，不经过 ToCommand）
    注：STARS 平台常规任务走 ToConstructSqe 路径构建 SQE，不经过 ToCommand，
    因此不会触发 GetTaskRevFlag() → IsPersistentTaskFull() → maxPersistTaskNum。


【MDC 平台】（adc / 610_lite，engineType = "HWTS"）

  路径1 - 普通任务发送（同 DC/Cloud）：
    Engine::SubmitTaskNormal()（engine.cc:165）
      → Engine::SendTask()（engine.cc:1040）
        → ToCommand()（engine.cc:1108）
          → GetTaskRevFlag() → IsPersistentTaskFull() → maxPersistTaskNum

  路径2 - 快速下发（同 DC/Cloud）：
    AllocTaskAndSend()（v100/task_submit.cc:46）
      → SubmitTaskDc()（v100/task_submit.cc:319）
        → AllocTaskAndSendDc()（v100/task_submit.cc:132）
          → ToCommand()（v100/task_submit.cc:270）
            → GetTaskRevFlag() → IsPersistentTaskFull() → maxPersistTaskNum


【Mini 平台】（mini，engineType = "HWTS"）

  调用路径同 DC/Cloud（HWTS 引擎），经过 Engine::SendTask() / AllocTaskAndSendDc() → ToCommand()
    → GetTaskRevFlag() → IsPersistentTaskFull() → maxPersistTaskNum
```

**isTaskBind 的来源（模型下沉场景）**：

```
GE 调用 rtModelBindStream()
  → Model::BindStream()（model.cc:431/457/606）—— SetBindFlag(true)
    → 后续该流上的任务在 ToCommand() 中：
      taskInfo->bindFlag = stream->GetBindFlag()（task_manager.cc:706）
        → GetTaskRevFlag(bindFlag=true) → IsPersistentTaskFull()
```

> **结论**：`maxPersistTaskNum` 仅被 HWTS 平台使用。DC/Cloud/MDC/Mini 等 HWTS 平台通过 `Engine::SendTask()` 和 `AllocTaskAndSendDc()` 路径调用 ToCommand，进而触发 `IsPersistentTaskFull()` 判断。STARS 平台（910_B_93 / 910_96 / 950 / mini_v3 / tiny / as31xm1 / mc62cm12a）由于 `taskResMang_` 始终不为空，走 `AllocTaskAndSend()` → `ToConstructSqe()` 路径，不经过 `SubmitTaskNormal()` / `ToCommand()`，因此不会触发 `maxPersistTaskNum` 的判断逻辑。950 平台原 David 提交路径（`SubmitTaskDavid`）已无调用点，也不再触发该逻辑。

**处理建议**：**从 RtMacroValue 中删除，迁移到 DevProperties 中新增 `maxPersistTaskNum` 字段**。各平台在 `dev_info_reg.cc` 中注册对应值（DC 为 32760，云端为 60000，mini 为 65535 等）。

> **待确认**：需要问下曾哥该字段是否还有存在的必要，即 `IsPersistentTaskFull()` 的持久任务上限判断在当前版本是否仍需要保留。

#### 3.2.2 maxTaskNumPerStream（迁移到 DevProperties）

**含义**：每条普通流（normal stream）可下发的最大 SQE 数。通过 `rtGetMaxStreamAndTask()` 接口返回给 GE/上层框架，GE 据此决定一条模型下沉流最多能容纳多少个 task。该值通常由 `rtsqDepth - N`（N 为预留 SQE 数）计算得到，预留的 SQE 用于 Runtime 内部的流控制任务（如 barrier、profiling 等）。

**各平台取值及计算逻辑**：

| 平台 | 值 | 计算方式 |
| --- | --- | --- |
| default | 1018 | 硬编码 |
| cloud / dc | 2042 | 硬编码 |
| 910_B_93 | rtsqDepth - 35 = 2013 | rtsqDepth(2048) - 35 |
| 950 | rtsqDepth - 35 = 2014 | rtsqDepth(2049) - 35 |
| 910_96 | rtsqDepth - 35 | rtsqDepth - 35 |
| mc62cm12a | rtsqDepth - 35 = 4054 | rtsqDepth(4089) - 35 |
| mini | 65500 | 硬编码 |
| tiny / mini_v3 | 2010 | 硬编码 |
| as31xm1 | 4058 | 4096 - 38 |
| adc | 1018（默认），可被 ini 覆盖 | ParseIniFile |
| 610_lite | 1024（默认），可被 ini 覆盖 | ParseIniFile |

**使用方调用栈**：

```
用户调用 rtGetMaxStreamAndTask()
  → api_c_stream.cc:264（C API 入口）
    → ApiDecorator::GetMaxStreamAndTask()（api_decorator.cc:360）
      → ApiImpl::GetMaxStreamAndTask()（api_impl.cc:1757）
        → 读取 macroValue_.maxTaskNumPerStream（api_impl.cc:1780）
```

**处理建议**：**从 RtMacroValue 中删除，迁移到 DevProperties**。DevProperties 中的 `maxTaskNumPerStream` 从 `RtIniAttributes.normalStreamDepth`（即 rtsqDepth）计算得到。各平台的 maxTaskNumPerStream 存在三种赋值场景，需分别处理：

**场景一：固定值（直接注册）**

部分平台 maxTaskNumPerStream 为硬编码固定值，与 rtsqDepth 无减法关系。这些平台直接在 `dev_info_reg.cc` 中注册 `maxTaskNumPerStream` 即可。

| 平台 | maxTaskNumPerStream | 说明 |
| --- | --- | --- |
| mini | 65500 | 远大于 rtsqDepth=4096，非减法关系 |
| tiny / mini_v3 | 2010 | 硬编码 |
| cloud / dc | 2042 | 硬编码 |
| as31xm1 | 4058 | 4096 - 38，但本质是固定值 |

**场景二：rtsqDepth - 预留数（计算得到）**

部分平台 maxTaskNumPerStream 由 `rtsqDepth - N` 计算得到。在 DevProperties 中新增 `rtsqReservedTaskNum` 字段（预留 SQE 数），由各平台 `dev_info_reg.cc` 注册。计算时机在 `Runtime::Init()` 中 `InitChipAndSocType()` 完成之后（即原来 `MacroInit()` 的位置）。

| 平台 | rtsqReservedTaskNum | 计算结果 |
| --- | --- | --- |
| 950 | 35 | 2049 - 35 = 2014 |
| 910_B_93 | 35 | 2048 - 35 = 2013 |
| 910_96 | 35 | rtsqDepth - 35 |
| mc62cm12a | 35 | 4089 - 35 = 4054 |

**场景三：先设默认值，再从 RtIniAttributes 更新**

610_lite 和 adc 平台先在 `dev_info_reg.cc` 中注册默认值，然后从 `RtIniAttributes.normalStreamDepth`（即 rtsqDepth）获取值进行更新。`normalStreamDepth` 为 0 时保留默认值。

| 平台 | 默认值 | 更新来源 | 说明 |
| --- | --- | --- | --- |
| adc | 1018 | `RtIniAttributes.normalStreamDepth`（ini `normal_stream_depth`） | 原 ParseIniFile 读取 `task_num`，现统一从 `normalStreamDepth` 获取 |
| 610_lite | 1024 | `RtIniAttributes.normalStreamDepth`（ini `normal_stream_depth`） | 原 ParseIniFile 已有该逻辑 |

**统一处理流程**：

```
DevProperties 新增字段：
- maxTaskNumPerStream       // 最终值（场景一直接注册，场景二/三注册默认值）
- rtsqReservedTaskNum       // 仅场景二使用，场景一/三注册为 0

计算流程（在 RtIniAttributes 从 ini 读取完成之后）：
1. 从 RtIniAttributes.normalStreamDepth 更新 DevProperties.rtsqDepth
2. 若 rtsqReservedTaskNum > 0，则 maxTaskNumPerStream = rtsqDepth - rtsqReservedTaskNum
3. 若场景三平台，用 RtIniAttributes.normalStreamDepth 的值覆盖 maxTaskNumPerStream（非 0 时）
4. 否则保持 dev_info_reg.cc 中注册的默认值
```

各平台 `dev_info_reg.cc` 注册汇总：

| 平台 | maxTaskNumPerStream | rtsqReservedTaskNum | 说明 |
| --- | --- | --- | --- |
| mini | 65500 | 0 | 场景一：固定值 |
| tiny / mini_v3 | 2010 | 0 | 场景一：固定值 |
| cloud / dc | 2042 | 0 | 场景一：固定值 |
| as31xm1 | 4058 | 0 | 场景一：固定值 |
| 950 / 910_B_93 / 910_96 / mc62cm12a | 0 | 35 | 场景二：由 rtsqDepth - 35 计算 |
| adc | 1018 | 0 | 场景三：默认值，从 RtIniAttributes.normalStreamDepth 更新 |
| 610_lite | 1024 | 0 | 场景三：默认值，从 RtIniAttributes.normalStreamDepth 更新 |

#### 3.2.3 maxSinkTaskNum

**含义**：进程内下沉模式（sink mode）task 的最大分配数量。在 `TaskAllocator::AllocId()` 中作为下沉 task ID 池的容量上限，当已分配的下沉 task 数量达到该值时，新的 task 分配请求将失败。影响的是所有通过 `Stream::AllocTask()` 发起的任务（包括 LaunchKernel、MemcpyAsync 等用户 API）。

**各平台取值**：

| 平台 | 值 |
| --- | --- |
| default | 15000 |
| cloud | 2048 * 2042 = 4,182,016 |
| dc | 1024 * 2042 = 2,091,008 |
| 910_B_93 | 64 * 1024 * 1024 = 67,108,864 |
| 950 | maxAllocStreamNum * 2048 |
| mini / mini_v3 / tiny / 610_lite / adc / as31xm1 / mc62cm12a | 1,000,000 |
| 910_96 | 500,000 |

**使用方调用栈**：

```
TaskAllocator::AllocId()（task_allocator.cc:108）—— 判断下沉 task 数量上限（行136）
  → TaskFactory::Alloc()（task.cc:223）/ TaskFactory::TryAgainAlloc()（task.cc:153）
    → Stream::AllocTask()（stream.cc:4246）
      → 各类任务启动函数（LaunchKernel、MemcpyAsync 等）
        → 用户 API（rtKernelLaunch、rtMemcpyAsync 等）
```

**处理建议**：**删除**。只要内存足够就不应拦截用户 task 总数。删除后在 `task_allocator.cc` 中将 maxCnt 设为 UINT32_MAX 或类似超大值。

**删除后果评估**：删除后下沉 task 不再有数量上限拦截，理论上 task 数量仅受内存限制。影响：极端场景下如果用户创建海量 task 导致内存耗尽，原来会在 `AllocId()` 处提前报错，现在会推迟到内存分配失败时才报错。但设计文档明确要求"只要内存足够就不应拦截"，且当前各平台的上限值差异巨大（15000 ~ 67M），说明该限制本身就没有统一的合理依据。

#### 3.2.4 maxSupportTaskNum

**含义**：进程内单算子模式（non-sink mode）task 的最大分配数量，同时也用于限制各类参数缓冲区（ArgLoader）的容量。在 `TaskAllocator::AllocId()` 中作为单算子 task ID 池的容量上限；在 `TaskFactory::Init()` 中用于初始化 TaskAllocator；在 `UbArgLoader::Init()` 和 `UmaArgLoader::Init()` 中作为 BufferAllocator/H2DCopyMgr 的最大条目数（maxCount），决定了设备初始化时参数缓冲区的预分配大小。

**各平台取值**：

| 平台 | 值 |
| --- | --- |
| default | MAX_UINT16_NUM (65535) |
| cloud | 2048 * 2042 = 4,182,016 |
| dc | 1024 * 2042 = 2,091,008 |
| 910_B_93 | 64 * 1024 * 1024 |
| 950 | maxAllocStreamNum * 2048 |
| 910_96 | 1,000,000 |
| mini / mini_v3 / tiny / 610_lite / adc / as31xm1 / mc62cm12a | 2,000,000 |

**使用方调用栈**：

```
场景1 - 单算子 task 分配上限：
TaskAllocator::AllocId()（task_allocator.cc:108）—— 判断单算子 task 数量上限（行139）
  → TaskFactory::Alloc()（task.cc:223）
    → Stream::AllocTask()（stream.cc:4246）
      → 各类任务启动函数（LaunchKernel、MemcpyAsync 等）

场景2 - TaskFactory 初始化：
TaskFactory::Init()（task.cc:59）—— 用 maxSupportTaskNum 初始化 TaskAllocator（行62）
  → RawDevice::Init()（raw_device.cc:514）
    → Device 初始化流程 → rtSetDevice / rtCreateContext

场景3 - UB 参数加载器初始化：
UbArgLoader::Init()（arg_loader_ub.cc:35）—— 创建 3 个 BufferAllocator，maxCount=maxSupportTaskNum（行38,43,48）
  → RawDevice::UbArgLoaderInit()（raw_device.cc:660）
    → RawDevice::Init()（raw_device.cc:514）

场景4 - UMA 参数加载器初始化：
UmaArgLoader::Init()（uma_arg_loader.cc:52）—— 创建 6~7 个 BufferAllocator/H2DCopyMgr，maxCount=maxSupportTaskNum（行60,67,74,82,96,103,114）
  → RawDevice::Init()（raw_device.cc:657）
    → Device 初始化流程 → rtSetDevice / rtCreateContext
```

**处理建议**：**从 RtMacroValue 中删除，迁移到 DevProperties 中新增 `maxSupportTaskNum` 字段**。各平台在 `dev_info_reg.cc` 中注册对应值。该字段有 4 个使用场景（单算子 task 分配上限、TaskFactory 初始化、UbArgLoader 初始化、UmaArgLoader 初始化），均需改为从 DevProperties 读取。

#### 3.2.5 pctraceFileLength / pctraceFileHead

**含义**：PC Trace（程序计数器追踪）文件的长度和头部大小，来源于老算子注册接口的 funcMode。在 `ConfigPCTraceTask()` 中用于计算 pctrace 内存的分配大小：`addrSize = coreDim * pctraceFileLength + pctraceFileHead`，仅在离线模式（offline/RC）下通过 `LaunchKernelOfflineMode()` 调用，用于老式算子内核启动时的 PC 追踪调试功能。

**各平台取值**：

| 平台 | pctraceFileLength | pctraceFileHead |
| --- | --- | --- |
| default / mini / mini_v3 / tiny / dc / 610_lite / adc / as31xm1 / mc62cm12a | 4102 (4*1024+6) | 32 |
| cloud / 910_B_93 / 950 / 910_96 | 4864 | 128 |

**使用方调用栈**：

```
ConfigPCTraceTask()（context.cc:712）—— 用 pctraceFileLength/pctraceFileHead 计算 addrSize（行730-731）
  → LaunchKernelOfflineMode()（context.cc:1313）—— 离线模式内核启动
    → Context::LaunchKernel() 系列函数
      → 用户 API：rtKernelLaunch / rtKernelLaunchWithFlag / rtKernelLaunchWithFlagV2
```

**处理建议**：**删除**。老算子注册接口 funcMode 已废弃，pctrace 功能已不再需要。

**处理方式**：整体删除 `context.cc` 中的 offline pctrace 代码块及 `ConfigPCTraceTask` 函数：
```cpp
// just offline support pctrace
if (device_->Driver_()->GetRunMode() == RT_RUN_MODE_OFFLINE) {
    std::shared_ptr<PCTrace> rtPCTrace = nullptr;
    error = ConfigPCTraceTask(aicTask->kernel, rtPCTrace, coreDim, stm, kernTask->id, launchMdl);
    ERROR_GOTO_MSG_INNER(error, ERROR_RECYCLE,
        "Config pctrace task during kernel launching failed, retCode=%#x", error);
    SetPcTrace(kernTask, rtPCTrace);
}
```

#### 3.2.6 maxAllocStreamNum（迁移到 DevProperties）

**含义**：设备上最大可分配的普通流（normal stream）数量。该值有四个作用：（1）通过 `rtGetMaxStreamAndTask()` 和 `rtGetAvailStreamNum()` 返回给 GE/上层框架，用于流资源规划；（2）在 `AllocSqIdMemAddr()` 中用于为每条流分配 SQ ID 对应的内存地址空间；（3）在 `GetRuntimeStreamNum()` 中与 `rsvAicpuStreamNum` 相加得到 Runtime 支持的最大流总数（`RT_MAX_STREAM_ID` 宏），影响 shm_cq、task_allocator、dvpp_grp 等模块的数组/map 预分配大小。

**各平台取值**：

| 平台 | 值 | 备注 |
| --- | --- | --- |
| default | 56 | |
| cloud | 2016 | |
| dc | 992 | |
| 910_B_93 | 32 * 1024 = 32768 | |
| 950 | 64 * 1024 - 1 = 65535 | `maxSinkTaskNum` 和 `maxSupportTaskNum` 基于此值计算（`* 2048`） |
| 910_96 | 2016 | |
| mini | 992 | |
| tiny / mini_v3 | 480 | |
| 610_lite | 112 | 默认值，可被 ini `normal_stream_num` 覆盖 |
| adc | 255 | |
| as31xm1 | 64 | |
| mc62cm12a | 159 | |

**使用方调用栈**：

```
链路1 - 返回最大流数：
用户调用 rtGetMaxStreamAndTask()
  → ApiImpl::GetMaxStreamAndTask()（api_impl.cc:1757）
    → 读取 macroValue_.maxAllocStreamNum（行1779）

链路2 - 返回可用流数：
用户调用 rtGetAvailStreamNum()
  → ApiImpl::GetAvailStreamNum()（api_impl.cc:1785）
    → 读取 macroValue_.maxAllocStreamNum（行1804）

链路3 - SQ ID 地址分配：
RawDevice::AllocSqIdMemAddr()（raw_device.cc:1116）—— 用 maxAllocStreamNum 分配资源（行1120）
  → Stream::Setup()（stream.cc:820）—— 流初始化
    → rtStreamCreate 等流创建 API

链路4 - 总流数计算：
GetRuntimeStreamNum()（runtime.cc:6202）—— maxAllocStreamNum + rsvAicpuStreamNum（行6207）
  → RT_MAX_STREAM_ID 宏（base_info.hpp:303）
    → shm_cq.cc / task_allocator.cc / dvpp_grp.cc 等模块的数组/map 初始化
```

**处理建议**：**从 RtMacroValue 中删除，迁移到 DevProperties**。DevProperties 中的 `maxAllocStreamNum` 从 `RtIniAttributes.normalStreamNum` 赋值。

#### 3.2.7 stubEventCount

**含义**：离线编译态（stub 模式）下可用的 event 数量上限。通过 `rtGetAvailEventNum()` 接口返回给 GE/上层框架，GE 据此决定编译阶段可使用的 event 数量。在线模式下该值可能被驱动返回的实际值覆盖。属于离线编译态的 stub 概念，GE 已不再使用该接口。

**各平台取值**：

| 平台 | 值 |
| --- | --- |
| default / 610_lite / mc62cm12a | 512 |
| mini / dc / adc / tiny | 1024 |
| cloud / mini_v3 / 910_B_93 | 65536 |
| as31xm1 | 65536 |
| 950 / 910_96 | 131072 |

**使用方调用栈**：

```
用户调用 rtGetAvailEventNum()
  → api_c.cc:636（C API 入口）
    → ApiDecorator::GetAvailEventNum()（api_decorator.cc:376）
      → ApiImpl::GetAvailEventNum()（api_impl.cc:1823）
        → 读取 macroValue_.stubEventCount（行1831）
```

**处理建议**：**从 RtMacroValue 中删除，迁移到 DevProperties 中新增 `stubEventCount` 字段**。虽然 GE 已不再直接使用该接口，但 `aclrtGetEventAvailNum`（ACL 层封装，内部调用 `rtGetAvailEventNum`）已对外开放，不能删除该字段和接口。各平台在 `dev_info_reg.cc` 中注册对应值。

#### 3.2.8 maxReportTimeoutCnt

**含义**：流同步（StreamSync / TaskWait）时，等待 CQE 回报超时后的最大重试次数。在 `ReportTimeoutProc()` 中，当引擎等待 CQE 超时（单次超时时间由 `reportWaitTimeout` 决定）时，累计超时次数并与 `maxReportTimeoutCnt` 比较：未达上限则继续重试等待，达到上限则判定任务超时并报错。MDC 平台设为 1（快速超时），云端平台设为 36（长时间等待）。

**各平台取值**：

| 平台 | 值 | 常量名 |
| --- | --- | --- |
| default / cloud / dc / mini / 950 / 910_96 | 36 | MAX_REPORT_TIMEOUT_CNT |
| 910_B_93 / tiny / mini_v3 | 360 | MAX_REPORT_TIMEOUT_CNT_STARS |
| 610_lite / adc / as31xm1 / mc62cm12a | 1 | MAX_REPORT_TIMEOUT_CNT_MDC |

**与 DevProperties.reportWaitTimeout 的区别**：

两者协同使用但概念不同，**不可合并**：

| 对比项 | `RtMacroValue.maxReportTimeoutCnt` | `DevProperties.reportWaitTimeout` |
| --- | --- | --- |
| **含义** | 超时**重试次数**上限 | 单次超时**等待时间**（ms） |
| **使用位置** | `ReportTimeoutProc()` 中判断累计超时次数是否达到上限 | `Engine::SetWaitTimeout()` 中设置引擎等待超时时间 |
| **超时总时间** | = `reportWaitTimeout * maxReportTimeoutCnt` | 单次等待时间 |

**各平台取值对比**：

| 平台 | `maxReportTimeoutCnt` (重试次数) | `reportWaitTimeout` (ms) | 总超时时间 |
| --- | --- | --- | --- |
| cloud / dc / mini / 950 / 910_96 | 36 | 5000 (RT_REPORT_TIMEOUT_TIME) | 180 秒 |
| 910_B_93 / tiny / mini_v3 | 360 | 5000 (RT_REPORT_TIMEOUT_TIME) | 1800 秒 |
| 610_lite / adc | 1 | 1000 (RT_REPORT_MDC_TIMEOUT_TIME) | 1 秒 |
| as31xm1 / mc62cm12a | 1 | 1000 / 5000 | 1~5 秒 |

> **关键区别**：`reportWaitTimeout` 决定的是引擎每次等待 CQE 回报的超时时间（如 5 秒），`maxReportTimeoutCnt` 决定的是超时后可以重试几次。MDC 平台设为 1 次是因为嵌入式场景需要快速超时，STARS 平台设为 360 次是因为大模型任务执行时间长。

**使用方调用栈**：

```
【maxReportTimeoutCnt 的使用路径 —— 超时重试次数判断】

链路1 - V200 任务回收超时：
ReportTimeoutProc()（task_recycle_send_sync.cc:37）—— 判断超时次数（行50）
  → SyncTaskProcCqReport()（task_recycle_send_sync.cc:114）
    → SyncTask()（task_recycle_send_sync.cc:193）—— 公开导出函数
      → Engine::SyncTask()（engine.cc:1213）
        → TaskWait / StreamSync API

链路2 - 引擎级超时处理：
Engine::ReportTimeoutProc()（engine.cc:795）—— 判断超时次数（行813）
  → DirectHwtsEngine / AsyncHwtsEngine / StarsEngine 的 SyncTask 流程
    → TaskWait / StreamSync API

【DevProperties.reportWaitTimeout 的使用路径 —— 单次等待超时时间】

DirectHwtsEngine::Init()（direct_hwts_engine.cc:97）
  → SetWaitTimeout(device_->GetDevProperties().reportWaitTimeout)
    → 设置引擎单次等待 CQE 回报的超时时间
```

**处理建议**：**从 RtMacroValue 中删除，挪到 DevProperties 中新增 `maxReportTimeoutCnt` 字段**。该字段非芯片硬件规格，但仍有使用方（MDC、STARS 等），不能直接删除使用逻辑。注意与 DevProperties 已有的 `reportWaitTimeout`（超时时间 ms）概念不同（一个是重试次数，一个是单次等待时间），需新增独立字段。各平台在 `dev_info_reg.cc` 中注册对应值。

#### 3.2.9 maxTaskNumPerHugeStream（迁移到 DevProperties）

**含义**：每条大流（huge stream）可下发的最大任务数（即 huge stream 的 SQ 深度）。在 `Stream::Setup()` 中决定 huge stream 的 sqDepth；在 `Engine::SendTask()` 和 `Stream::StarsAddTaskToStream()` 中用于判断任务提交时的 SQ 深度边界；通过 `rtGetMaxStreamAndTask()` 返回给 GE，GE 据此决定大流模型的任务容量。当前仅 610_lite 平台启用了 huge stream（默认 8192），其余平台均为 0（不启用）。

**各平台取值**：所有平台均为 **0**（当前无平台启用 huge stream depth），仅 610_lite 默认为 8192（可被 ini 覆盖）。

**使用方调用栈**：

```
链路1 - Stream 初始化：
Stream::Setup()（stream.cc:571）—— 用 maxTaskNumPerHugeStream 决定 sqDepth（行574-575）
  → Stream 创建流程 → rtStreamCreate 等 API

链路2 - 任务回收定位：
Stream::GetFinishedTaskIdBySqHead()（stream.cc:1539）—— 用于计算已完成任务 ID（行1542）
  → StarsEngine / Engine 的任务回收逻辑

链路3 - STARS 任务提交：
Stream::StarsAddTaskToStream()（stream.cc:3041）—— 判断 huge stream sqDepth（行3046）
  → AllocTaskAndSendStars()（task_submit.cc:397）
    → SubmitTaskStars()（task_submit.cc:604）
      → Engine::SubmitTask()（engine.cc:139）

链路4 - 引擎发送任务：
Engine::SendTask()（engine.cc:1040）—— 用 maxTaskNumPerHugeStream 计算 sqDepth（行1149）
  → Engine::SubmitTask()（engine.cc:139）

链路5 - 返回给外部查询：
用户调用 rtGetMaxStreamAndTask()
  → ApiImpl::GetMaxStreamAndTask()（api_impl.cc:1757）
    → 读取 macroValue_.maxTaskNumPerHugeStream（行1776）
```

**处理建议**：**从 RtMacroValue 中删除，迁移到 DevProperties**。DevProperties 中的 `maxTaskNumPerHugeStream` 从 `RtIniAttributes.hugeStreamDepth` 赋值。

#### 3.2.10 maxAllocHugeStreamNum（迁移到 DevProperties）

**含义**：设备上最大可分配的大流（huge stream）数量。通过 `rtGetMaxStreamAndTask()` 和 `rtGetAvailStreamNum()` 返回给 GE/上层框架，用于大流资源规划。注意：业务代码中实际使用的是 DevProperties 中的同名字段 `props.maxAllocHugeStreamNum`，RtMacroValue 中的该字段赋值后从未被读取。

**各平台取值**：所有 DC 平台均为 **0**，仅 610_lite 为 **16**。

**使用方调用栈**：

```
RtMacroValue 中的 maxAllocHugeStreamNum 赋值后无代码读取。

业务代码中使用的是 DevProperties 中的同名字段 props.maxAllocHugeStreamNum：
用户调用 rtGetMaxStreamAndTask() / rtGetAvailStreamNum()
  → ApiImpl::GetMaxStreamAndTask()（api_impl.cc:1757）/ ApiImpl::GetAvailStreamNum()（api_impl.cc:1785）
    → 读取 props.maxAllocHugeStreamNum（行1770,1775,1797,1801）
```

**特殊情况**：`DevProperties` 中已存在 `maxAllocHugeStreamNum` 字段（device_properties.h:237），且各平台 `dev_info_reg.cc` 中已有注册。`api_impl.cc` 中已优先使用 `props.maxAllocHugeStreamNum`。

**处理建议**：**从 RtMacroValue 中删除，迁移到 DevProperties**。业务代码中仅使用 `props.maxAllocHugeStreamNum`（DevProperties 已有该字段），`macroValue_.maxAllocHugeStreamNum` 赋值后从未被读取。整改后 DevProperties 中该字段的值改为从 `RtIniAttributes.hugeStreamNum`（ini `huge_stream_num`）赋值。

#### 3.2.11 maxModelNum

**含义**：设备上最大可加载的模型数量。通过 `rtGetMaxModelNum()` 接口返回给 GE/上层框架，GE 据此限制同时加载的模型数量。在 `ApiImpl::GetMaxModelNum()` 中，部分平台会根据 DevProperties 的 `resetMaxModelNum` flag 和 TS 版本动态调整为固定值 2048。

**各平台取值**：

| 平台 | 值 |
| --- | --- |
| default / cloud / dc / mini | 1024 |
| 910_B_93 / 950 / 910_96 / tiny / mini_v3 | 2048 |
| 610_lite / adc / mc62cm12a | 256 |
| as31xm1 | 64 |

**使用方调用栈**：

```
用户调用 rtGetMaxModelNum()
  → api_c.cc:646（C API 入口）
    → ApiDecorator::GetMaxModelNum()（api_decorator.cc:386）
      → ApiImpl::GetMaxModelNum()（api_impl.cc:1950）
        → 读取 macroValue_.maxModelNum（行1961,1966）
        → 部分条件下根据 TS 版本 / resetMaxModelNum flag 调整为 2048
```

**处理建议**：**删除**。`rtGetMaxModelNum()` 接口同步删除（GE 已不再调用）。`ApiImpl::GetMaxModelNum()` 及其装饰器、C API 入口一并删除。`resetMaxModelNum` flag 相关的复杂逻辑（根据 TS 版本动态调整）一并删除。DevProperties 中的 `resetMaxModelNum` 字段一并清理——经分析，`resetMaxModelNum` 的唯一读取者为 `ApiImpl::GetMaxModelNum()`（api_impl.cc:1960,1971,1975），该函数将随 `rtGetMaxModelNum` 接口一起删除，因此 `resetMaxModelNum` 字段声明（device_properties.h:238）、相关常量 `NUM_RESET_WITH_FIXED_VALUE` / `NUM_RESET_WITH_DRIVER`（device_properties.h:29-30）、以及 15 个平台 `dev_info_reg.cc` 中的注册代码均可一并清理。

#### 3.2.12 rtsqDepth（迁移到 DevProperties）

**含义**：硬件 RTSQ（Runtime Submit Queue）的最大 SQE（Submit Queue Entry）深度，即一条流的 SQ 队列最多可容纳的 SQE 条目数。这是 Runtime 中使用最广泛的字段，贯穿任务提交的整个生命周期：（1）`Stream` 构造时初始化 `sqDepth_`；（2）`NpuDriverRes::AllocSqCqRes()` 向驱动申请 SQ/CQ 资源时指定队列深度；（3）`DavidArgManage::CreateArgRes()` 按 rtsqDepth 分配参数池内存；（4）`RawDevice::AllocMemForSqVirtualArr()` 分配 SQ 虚拟地址数组；（5）`GetSqPosAddr()` 和 `UpdateTaskIdFlip()` 中做 SQ 位置的环形回绕判断；（6）`AdjustRecycleTaskID()` 中做任务回收 ID 映射；（7）`InterChipDqsTaskInit()` 中计算 DQS 分组数。

**各平台取值**：

| 平台 | 值 | 说明 |
| --- | --- | --- |
| default（MacroInit入口） | 4096 | runtime.cc:255 |
| dc | 2048 | |
| tiny / mini_v3 | 2048 | |
| 910_B_93 | 4096（默认）/ 2048（支持 SQ Device Mem 时） | 根据驱动特性 FEATURE_TRSDRV_SQ_DEVICE_MEM_PRIORITY 动态选择 |
| 950 / 910_96 | 2049 | |
| mc62cm12a | 4089 | |
| as31xm1 | 4096 | |
| cloud / mini / 610_lite / adc | 4096 | 未显式设置，继承默认值 |

**与 DevProperties.sqeDepth 的区别**：

两者使用场景不同，**不可合并**：

| 对比项 | `RtMacroValue.rtsqDepth` | `DevProperties.sqeDepth` |
| --- | --- | --- |
| **用途** | Runtime 层 SQ 队列深度，贯穿整个任务生命周期 | 物理 SQ/CQ 分配时**覆盖驱动默认 SQ 深度**的参数 |
| **使用范围** | 9 条链路（Stream 初始化、参数池分配、环形回绕、任务回收等） | 仅在 `NormalSqCqAllocate()` 中使用 1 处 |
| **含义** | SQ 队列的**实际深度**（Runtime 内部使用） | 向驱动申请物理 SQ 资源时的**请求深度**（驱动接口参数） |

**各平台取值对比**：

| 平台 | `rtsqDepth` (RtMacroValue) | `sqeDepth` (DevProperties) | `cqeSize` (DevProperties) | NormalSqCqAllocate 中实际使用的 sqeDepth |
| --- | --- | --- | --- | --- |
| 950 | 2049 | UINT32_MAX | RT_DAVID_VIRTUAL_CQE_SIZE | rtsqDepth (2049)，走 SQCQ_ALLOC_EX 分支 |
| 910_96 | 2049 | UINT32_MAX | RT_DAVID_VIRTUAL_CQE_SIZE | rtsqDepth (2049)，走 SQCQ_ALLOC_EX 分支 |
| mc62cm12a | 4089 | UINT32_MAX | RT_DAVID_VIRTUAL_CQE_SIZE | rtsqDepth (4089)，走 SQCQ_ALLOC_EX 分支 |
| 910_B_93 | 2048 | UINT32_MAX | RT_VIRTUAL_CQE_SIZE | rtsqDepth (2048)，走 sqeDepth==UINT32_MAX 分支 |
| tiny | 2048 | 2048 (SQE_DEPTH) | RT_VIRTUAL_CQE_SIZE | sqeDepth (2048)，走 sqeDepth!=UINT32_MAX 分支 |
| mini_v3 | 2048 | 2048 (SQE_DEPTH) | RT_VIRTUAL_CQE_SIZE | sqeDepth (2048)，走 sqeDepth!=UINT32_MAX 分支 |
| as31xm1 | 4096 | 4096 (SQE_DEPTH) | RT_VIRTUAL_CQE_SIZE | sqeDepth (4096)，走 sqeDepth!=UINT32_MAX 分支 |
| cloud | 4096 | UINT32_MAX | DEFAULT_CQE_SIZE | 默认 1024（cqeSize 不匹配，不进入任何覆盖分支） |
| dc | 2048 | UINT32_MAX | DEFAULT_CQE_SIZE | 默认 1024（同上） |
| mini | 4096 | UINT32_MAX | DEFAULT_CQE_SIZE | 默认 1024（同上） |
| adc | 4096 | UINT32_MAX | DEFAULT_CQE_SIZE | 默认 1024（同上） |
| 610_lite | 4096 | UINT32_MAX | DEFAULT_CQE_SIZE | 默认 1024（同上） |

> **关键区别**：`sqeDepth` 仅用于驱动接口 `NormalSqCqAllocate()` 中确定向驱动申请物理 SQ 的深度；而 `rtsqDepth` 是 Runtime 内部管理 SQ 队列的核心参数，决定 Stream 的 SQ 容量、任务环形队列大小、参数池分配等。在 `NormalSqCqAllocate()` 中，`sqeDepth` 的取值通过复杂的条件分支最终可能被 `rtsqDepth` 覆盖（sqeDepth==UINT32_MAX 或支持 SQCQ_ALLOC_EX 时），也可能直接使用 `sqeDepth` 自身的值（tiny/mini_v3/as31xm1 等平台）。

**使用方调用栈**：

```
【rtsqDepth 的使用路径（9条，贯穿任务全生命周期）】

链路1 - MacroInit 初始化：
Runtime::MacroInit()（runtime.cc:253）
  → 赋值 rtsqDepth（行255）
  → starsPendingMax_ = rtsqDepth * 3/4（行267）

链路2 - Stream 构造/初始化：
Stream::Stream()（stream.cc:113）—— sqDepth_ = rtsqDepth
Stream::Setup()（stream.cc:571）—— 用 rtsqDepth 决定 sqDepth（行574-575）
  → rtStreamCreate 等流创建 API

链路3 - NPU 驱动 SQ/CQ 资源分配：
NpuDriver::NormalSqCqAllocate()（npu_driver_res.cc:1449）
  → 行1487-1490: 若 sqeDepth==UINT32_MAX（1980C 等场景）:
      normalSqCqAllocInputInfo.sqeDepth = rtsqDepth  ← 【rtsqDepth 覆盖 sqeDepth】
  → 行1493-1495: 若支持 SQCQ_ALLOC_EX（David/950 场景）:
      normalSqCqAllocInputInfo.sqeDepth = rtsqDepth  ← 【rtsqDepth 覆盖 sqeDepth】
  上层调用：
    StreamSqCqManage::Alloc()（stream_sqcq_manage.cc:299）
      → StreamSqCqManage::AllocStreamSqCq()（stream_sqcq_manage.cc:66）
        → Stream::Setup()（stream.cc:571）
          → rtStreamCreate 等流创建 API

链路4 - DQS 任务初始化：
InterChipDqsTaskInit()（dqs_c.cc:293）—— grpCnt = (rtsqDepth - 8) / 4（行297）
  → LaunchDqsInterChipTaskByType()（dqs_c.cc:259）
    → InitDqsInterChipTasks()

链路5 - 任务回收 ID 调整：
AdjustRecycleTaskID()（task_recycle_common_base.cc:207）—— 用 rtsqDepth 做 ID 映射（行211）
  → TryReclaimToTask() → 回收机制核心链路

链路6 - David 平台 SQ 地址计算：
GetSqPosAddr()（stars_david.cc:65）—— 判断 pos >= rtsqDepth（行68）
  → ConstructDavidDvppSqe()（stars_david.cc:197）
    → ToConstructDavidSqe()（stars_david.cc:110）
      → DavidSendTask()（task_david.cc:423）

链路7 - David 参数池分配：
DavidArgManage::CreateArgRes()（arg_manage_david.cc:19）—— size = ARG_POOL_SQ_SIZE * rtsqDepth（行24）
  → DavidStream::CreateStreamArgRes()（stream_david.cc:144）

链路8 - SQ 虚拟地址数组分配：
RawDevice::AllocMemForSqVirtualArr()（raw_device.cc:1477）—— allocSize = rtsqDepth * sizeof(uint64_t)（行1479）
  → RawDevice::Init()（raw_device.cc:599）

链路9 - Task 提交位置调整：
UpdateTaskIdFlip()（task_david.cc:408）—— 判断 (prePos + sqeNum) < rtsqDepth（行414）
  → DavidSendTask()（task_david.cc:423）


【DevProperties.sqeDepth 的使用路径（仅 1 处）】

NpuDriver::NormalSqCqAllocate()（npu_driver_res.cc:1449）
  → 行1477: uint32_t sqeDepth = GetDevProperties().sqeDepth
  → 行1479: if (cqeSize == RT_VIRTUAL_CQE_SIZE && sqeDepth != UINT32_MAX)
      → 行1482: normalSqCqAllocInputInfo.sqeDepth = sqeDepth  ← 【直接使用 sqeDepth】
      （适用平台：tiny/mini_v3/as31xm1，sqeDepth 分别为 2048/2048/4096）
  → 行1487: if (cqeSize == RT_VIRTUAL_CQE_SIZE && sqeDepth == UINT32_MAX)
      → 行1489: normalSqCqAllocInputInfo.sqeDepth = rtsqDepth  ← 【被 rtsqDepth 覆盖】
      （适用平台：910_B_93，sqeDepth=UINT32_MAX）
  → 行1493: if (支持 SQCQ_ALLOC_EX)
      → 行1495: normalSqCqAllocInputInfo.sqeDepth = rtsqDepth  ← 【被 rtsqDepth 覆盖】
      （适用平台：950/910_96/mc62cm12a，sqeDepth=UINT32_MAX）
  → cloud/dc/mini/adc/610_lite 等 DEFAULT_CQE_SIZE 平台不进入上述分支，使用默认值 1024

  上层调用：
    StreamSqCqManage::Alloc()（stream_sqcq_manage.cc:299）
      → StreamSqCqManage::AllocStreamSqCq()（stream_sqcq_manage.cc:66）
        → Stream::Setup()（stream.cc:571）
          → rtStreamCreate 等流创建 API
```

**处理建议**：**从 RtMacroValue 中删除，迁移到 DevProperties**。DevProperties 中新增 `rtsqDepth` 字段，从 `RtIniAttributes.normalStreamDepth` 赋值。该字段使用最广泛（9 条链路），迁移时需仔细核对所有引用点。注意与 DevProperties 已有的 `sqeDepth` 不等价，需独立新增字段。

#### 3.2.13 rtcqDepth

**含义**：物理 SQ/CQ 分配时的 CQ 队列深度。在 `NpuDriver::NormalSqCqAllocate()` 中，当平台支持 `RT_FEATURE_DRIVER_RESOURCE_SQCQ_ALLOC_EX` 特性时（David/950 平台），使用 `rtcqDepth` 作为向驱动申请物理 CQ 资源的深度参数。

**与 DevProperties.cqeDepth 的区别**：

两者使用场景完全不同，**不可合并**：

| 对比项 | `RtMacroValue.rtcqDepth` | `DevProperties.cqeDepth` |
| --- | --- | --- |
| **用途** | **物理 SQ/CQ 分配**时的 CQ 深度 | **逻辑 CQ 分配**时的 CQE 深度 |
| **使用函数** | `NormalSqCqAllocate()`（npu_driver_res.cc:1449） | `LogicCqAllocate()`（npu_driver_res.cc:1569）/ `LogicCqAllocateV2()`（npu_driver_res.cc:1614） |
| **生效条件** | 仅支持 `SQCQ_ALLOC_EX` 特性的平台（David/950） | 所有 STARS 平台的逻辑 CQ 分配 |
| **DVPP 分组** | 不区分 | `LogicCqAllocateV2` 中根据 `CQE_DEPTH_DVPP_GRP` 区分 DVPP 分组（16384）和非 DVPP 分组（4096） |

**各平台取值对比**：

| 平台 | `rtcqDepth` (RtMacroValue) | `cqeDepth` (DevProperties) | 说明 |
| --- | --- | --- | --- |
| 950 | 2049 (=rtsqDepth) | 16384 (CQE_DEPTH_DVPP_GRP) | 两者差距大，不可混用 |
| 910_96 | =rtsqDepth (4096) | 16384 (CQE_DEPTH_DVPP_GRP) | 同上 |
| 910_B_93 | 0 (未赋值) | 16384 (CQE_DEPTH_DVPP_GRP) | rtcqDepth 未启用 |
| mc62cm12a | 1024 | 1024 | 碰巧相等，但使用场景不同 |
| cloud | 0 (未赋值) | 1024 | rtcqDepth 未启用 |
| dc | 0 (未赋值) | 1024 | rtcqDepth 未启用 |
| mini | 0 (未赋值) | 1024 | rtcqDepth 未启用 |
| tiny | 0 (未赋值) | 2048 | rtcqDepth 未启用 |
| mini_v3 | 0 (未赋值) | 2048 | rtcqDepth 未启用 |
| adc | 0 (未赋值) | 4096 | rtcqDepth 未启用 |
| 610_lite | 0 (未赋值) | 4096 | rtcqDepth 未启用 |
| as31xm1 | 0 (未赋值) | 4096 | rtcqDepth 未启用 |

**使用方调用栈**：

```
【rtcqDepth 的使用路径 —— 物理 SQ/CQ 分配】

用户 API: rtStreamCreate / rtStreamCreateWithFlags 等
  → stream_c.cc:438 → stm->Setup()
    → Stream::Setup()（stream.cc:571）/ DavidStream::Setup()（stream_david.cc:620）
      → StreamSqCqManage::AllocStreamSqCq()（stream_sqcq_manage.cc:66）
        / StreamSqCqManage::AllocDavidStreamSqCq()（stream_sqcq_manage.cc:115）
        → StreamSqCqManage::Alloc()（stream_sqcq_manage.cc:299）
          → NpuDriver::NormalSqCqAllocate()（npu_driver_res.cc:1449）
            → 行1465: 默认 cqeDepth = 1024U
            → 行1487-1490: 若 sqeDepth==UINT32_MAX（1980C 场景）:
                cqeDepth = Runtime::macroValue_.rtsqDepth
            → 行1493-1496: 若支持 SQCQ_ALLOC_EX（David/950 场景）:
                cqeDepth = Runtime::macroValue_.rtcqDepth  ← 【使用 rtcqDepth】
            → 行1499-1501: 虚拟机 flat 地址场景覆盖为 CQ_DEPTH_FOR_FLAT_ADDR_VIRTURE_MACH
            → 调用 halSqCqAllocate() 向驱动申请物理 SQ+CQ 资源

【DevProperties.cqeDepth 的使用路径 —— 逻辑 CQ 分配】

用户 API: rtStreamCreate / rtStreamCreateWithFlags 等
  → stream_c.cc:438 → stm->Setup()
    → Stream::Setup()（stream.cc:571）
      → Stream::AllocLogicCq()（stream.cc:3495）
        → StreamSqCqManage::AllocLogicCq()（stream_sqcq_manage.cc:497）
          → NpuDriver::LogicCqAllocateV2()（npu_driver_res.cc:1614）
            → 行1624-1629: 若 props.cqeDepth == CQE_DEPTH_DVPP_GRP(16384):
                DVPP 分组场景: cqeDepth = 16384
                非 DVPP 分组: cqeDepth = 4096
              否则: cqeDepth = props.cqeDepth  ← 【使用 DevProperties.cqeDepth】
            → 调用 halSqCqAllocate() 向驱动申请逻辑 CQ 资源

          / NpuDriver::LogicCqAllocate()（npu_driver_res.cc:1569）
            → 行1578: cqeDepth = GetDevProperties().cqeDepth  ← 【使用 DevProperties.cqeDepth】
            → 调用 halSqCqAllocate() 向驱动申请逻辑 CQ 资源

  DvppGrp::Setup()（dvpp_grp.cc:35）
    → NpuDriver::LogicCqAllocateV2()
      → 同上路径，使用 DevProperties.cqeDepth

  CtrlStream::Setup()（ctrl_stream.cc:15）
    → NpuDriver::LogicCqAllocate()
      → 同上路径，使用 DevProperties.cqeDepth
```

**处理建议**：**从 RtMacroValue 中删除，迁移到 DevProperties 中新增 `rtcqDepth` 字段**。注意不能与 DevProperties 中已有的 `cqeDepth` 字段合并，两者使用场景不同（物理 CQ vs 逻辑 CQ）、取值不同（如 950 平台 rtcqDepth=2049 vs cqeDepth=16384）。各平台在 `dev_info_reg.cc` 中注册对应值（950 平台为 2049，910_96 为 rtsqDepth，mc62cm12a 为 1024，其余平台为 0）。

#### 3.2.14 baseAicpuStreamId

**含义**：AICPU 流 ID 的基础偏移量，用于 AICPU Stream ID 的编码/解码位掩码运算。在 `AllocAiCpuStreamId()` 中通过 `id = tmpId | baseAicpuStreamId` 将普通流 ID 编码为 AICPU 流 ID；在 `FreeAiCpuStreamId()` 中通过 `tmpId = id & (~baseAicpuStreamId)` 解码还原。

**各平台取值**：

| 平台 | 值 | 常量名 |
| --- | --- | --- |
| default / cloud / dc / mini / 950 / 910_96 / mini_v3 / tiny / 610_lite / adc / as31xm1 / mc62cm12a | 1024 | BASE_AICPU_STREAM_ID |
| 910_B_93（默认） | 2048 | BASE_AICPU_STREAM_ID_V2 |
| 910_B_93（支持 SQ 动态绑定时） | 32768 (32*1024) | BASE_AICPU_STREAM_ID_V2_MAX_STREAM |

> **注意**：910_B_93 平台在 `MacroInit910B()` 中根据驱动特性 `FEATURE_TRSDRV_SQ_SUPPORT_DYNAMIC_BIND` 动态选择值（dev_info_proc_func.cc:49-51），默认为 2048，支持动态绑定时为 32768。

**使用方调用栈**：

```
链路1 - 分配 AICPU Stream ID：
Runtime::AllocAiCpuStreamId()（runtime.cc:4688）—— id = tmpId | baseAicpuStreamId（行4693）
  → Stream 创建 API（rtStreamCreate 等）

链路2 - 释放 AICPU Stream ID：
Runtime::FreeAiCpuStreamId()（runtime.cc:4736）—— tmpId = id & (~baseAicpuStreamId)（行4738-4739）
  → Stream 销毁 API
```

**处理建议**：**从 RtMacroValue 中删除，迁移到 DevProperties 中新增 `baseAicpuStreamId` 字段**。各平台在 `dev_info_reg.cc` 中注册对应值。910_B_93 平台需根据驱动特性动态设置（2048 或 32768），其余平台固定为 1024。

#### 3.2.15 expandStreamRsvTaskNum

**含义**：Capture 模式下扩展流（expand stream / software SQ）需要额外预留的 SQE 数。在扩流场景中，调用 `AllocSoftwareSqAddr()` 分配软件 SQ 地址时，需要在 `CAPTURE_TASK_RESERVED_NUM` 基础上额外加上 `expandStreamRsvTaskNum` 个预留位；在 `SendTaskToQueue()` 中判断 Capture 流是否已满时也需加上该预留数。仅 950（David）平台为 8，其余平台为 0（不启用扩展流预留）。

**各平台取值**：仅 950 平台赋值为 **8**，其余平台为 0。

**使用方调用栈**：

```
链路1 - 扩流 DMA 转换：
ConvertAsyncDmaForSoftWareSq()（aix_c.cc:128）—— AllocSoftwareSqAddr(CAPTURE_TASK_RESERVED_NUM + expandStreamRsvTaskNum)（行134）
  → UpdateDavidKernelTaskSubmit()（aix_c.cc:149）
    → StreamLaunchKernelV1()（aix_c.cc:242）
      → ApiImplDavid::KernelLaunchEx()（api_impl_david.cc:67）
        → 用户 API：rtKernelLaunch 等

链路2 - SQE 更新任务提交：
Context::UpdateNormalKernelTaskForSoftwareSq()（context.cc:1042）—— AllocSoftwareSqAddr(... + expandStreamRsvTaskNum)（行1050-1051）
  → Context::UpdateNormalKernelTask()（context.cc:1083）
    → Task 更新 API

链路3 - Capture 流扩展检查：
Stream::SendTaskToQueue()（stream.cc:3030）—— 判断 captureSqeNum + RESERVED + expandStreamRsvTaskNum >= sqDepth（行4126）
  → Stream::SendTask() → 任务提交 API
```

**处理建议**：**从 RtMacroValue 中删除，迁移到 DevProperties**。在 DevProperties 中新增 `expandStreamRsvTaskNum` 字段，由各平台 `dev_info_reg.cc` 注册（950 平台注册为 8，其余平台注册为 0）。

#### 3.2.16 expandStreamSqDepthAdapt

**含义**：扩展流 SQ 深度的自适应调整值。在 `Stream::AllocSoftwareSqAddr()` 中，分配软件 SQ 后通过 `SetSqDepth(sqDepthAfterUpdate - expandStreamSqDepthAdapt)` 对 SQ 深度做微调，使其满足 STARS v2 硬件的对齐要求（如 8 的倍数 + 1）。仅 950（David）平台为 7，其余平台为 0（不做调整）。

**各平台取值**：仅 950 平台赋值为 **7**，其余平台为 0。

**使用方调用栈**：

```
Stream::AllocSoftwareSqAddr()（stream.cc:4371）—— SetSqDepth(sqDepthAfterUpdate - expandStreamSqDepthAdapt)（行4395）
  → 被以下函数调用：
    ├─ ConvertAsyncDmaForSoftWareSq()（aix_c.cc:134）
    ├─ Context::UpdateNormalKernelTaskForSoftwareSq()（context.cc:1050）
    └─ CaptureModel::AllocSqAddr()（capture_model.cc:756）
      → 各种扩流场景的初始化和更新流程
说明：用于调整 SQ 深度以符合 STARS v2 的对齐要求（8 的倍数 + 1）
```

**处理建议**：**从 RtMacroValue 中删除，迁移到 DevProperties**。在 DevProperties 中新增 `expandStreamSqDepthAdapt` 字段，由各平台 `dev_info_reg.cc` 注册（950 平台注册为 7，其余平台注册为 0）。

#### 3.2.17 expandStreamAdditionalSqeNum

**含义**：Capture 模式下构建 SQ/CQ 时，为每条流额外分配的 SQE 数量。在 `CaptureModel::AllocSqAddr()` 中调用 `stm->AllocSoftwareSqAddr(expandStreamAdditionalSqeNum)` 为 Capture 模型的每条 Stream 分配额外的软件 SQ 空间，确保 Capture 执行时有足够的 SQE 余量。仅 950（David）平台为 8，其余平台为 0。

**各平台取值**：仅 950 平台赋值为 **8**，其余平台为 0。

**使用方调用栈**：

```
CaptureModel::AllocSqAddr()（capture_model.cc:751）—— stm->AllocSoftwareSqAddr(expandStreamAdditionalSqeNum)（行756）
  → CaptureModel::BuildSqCq()（capture_model.cc:446）
    → CaptureModel 初始化 / Model 执行前准备
说明：用于 Capture 模式下为每个 Stream 额外分配 SQE 空间
```

**处理建议**：**从 RtMacroValue 中删除，迁移到 DevProperties**。在 DevProperties 中新增 `expandStreamAdditionalSqeNum` 字段，由各平台 `dev_info_reg.cc` 注册（950 平台注册为 8，其余平台注册为 0）。

#### 3.2.18 rsvAicpuStreamNum

**含义**：为 AICPU 预留的流数量。在 `GetRuntimeStreamNum()` 中与 `maxAllocStreamNum` 相加得到 Runtime 支持的最大流总数（`RT_MAX_STREAM_ID` 宏），该总数影响 shm_cq、task_allocator、dvpp_grp 等模块的数组/map 预分配大小。

**各平台取值**：

| 平台 | 值 |
| --- | --- |
| 910_B_93 | 1024 |
| 950 | 0（显式赋值） |
| 其余平台 | 0（未赋值，默认值） |

**使用方调用栈**：

```
GetRuntimeStreamNum()（runtime.cc:6202）—— return maxAllocStreamNum + rsvAicpuStreamNum（行6207）
  → RT_MAX_STREAM_ID 宏（base_info.hpp:303）
    → shm_cq.cc / task_allocator.cc / dvpp_grp.cc 等模块的数组/map 初始化
```

**处理建议**：**从 RtMacroValue 中删除，迁移到 DevProperties 中新增 `rsvAicpuStreamNum` 字段**。910_B_93 平台在 `dev_info_reg.cc` 中注册为 1024，其余平台注册为 0。

#### 3.2.19 maxPhysicalStreamNum

**含义**：设备上可用的最大物理流（physical stream）数量。在 `rtGetMaxStreamAndTask()` 中，当 `streamType` 非 `RT_HUGE_STREAM` 时，通过 `*maxStrCount = Runtime::macroValue_.maxPhysicalStreamNum` 返回给 GE/上层框架，用于普通流的资源规划。该值通常等于 `maxAllocStreamNum`，但在部分平台（如 910_B_93）由于硬件保留流的存在，物理流上限小于可分配流上限。

**各平台取值**：

| 平台 | 值 | 说明 |
| --- | --- | --- |
| default | = maxAllocStreamNum（56） | runtime.cc 默认值 |
| cloud | = maxAllocStreamNum | |
| mini / mini_v3 / tiny | = maxAllocStreamNum | |
| dc | = maxAllocStreamNum | |
| 610_lite / adc | = maxAllocStreamNum | |
| as31xm1 / mc62cm12a | = maxAllocStreamNum | |
| 910_96 | = maxAllocStreamNum | |
| 950 | = maxAllocStreamNum | |
| 910_B_93 | **2038**（2048 - 10，10 条流为系统预留） | 唯一与 maxAllocStreamNum 不同的平台 |

**使用方调用栈**：

```
rtGetMaxStreamAndTask()（api_impl.cc:1800）—— *maxStrCount = Runtime::macroValue_.maxPhysicalStreamNum
  → GE/上层框架调用，获取当前设备最大可用普通流数和每条流最大任务数
```

**处理建议**：**从 RtMacroValue 中删除，迁移到 DevProperties 中新增 `maxPhysicalStreamNum` 字段**。大部分平台注册值等于 `maxAllocStreamNum`，910_B_93 平台在 `dev_info_reg.cc` 中注册为 2038。

#### 3.2.20 DevProperties 重复字段分析

`DevProperties`（定义于 `device_properties.h:208-303`）中已存在以下与 `RtMacroValue` 含义重复或相关的字段：

| DevProperties 字段 | 对应 RtMacroValue 字段 | 说明 |
| --- | --- | --- |
| `maxAllocHugeStreamNum` (行237) | `maxAllocHugeStreamNum` | **完全重复**。DevProperties 已通过各平台 `dev_info_reg.cc` 注册，`api_impl.cc` 已优先使用 DevProperties 的值。迁移时直接复用，删除 RtMacroValue 中的同名字段 |
| `resetMaxModelNum` (行238) | `maxModelNum` | **功能相关，一并清理**。DevProperties 中是 flag 位（含 NUM_RESET_WITH_FIXED_VALUE / NUM_RESET_WITH_DRIVER），`api_impl.cc:1960` 根据该 flag 决定返回固定值 2048 还是 macroValue_.maxModelNum。其唯一读取者 `ApiImpl::GetMaxModelNum()` 将随 `rtGetMaxModelNum` 接口一起删除，因此 `resetMaxModelNum` 字段、相关常量及 15 个平台注册代码一并清理 |
| `sqeDepth` (行262) | `rtsqDepth` | **不等价**。两者取值不同，含义不同，`rtsqDepth` 迁移时需在 DevProperties 中新增独立字段，不可复用 `sqeDepth` |
| `cqeDepth` (行264) | `rtcqDepth` | **不等价**。`rtcqDepth` 用于物理 SQ/CQ 分配（NormalSqCqAllocate），`cqeDepth` 用于逻辑 CQ 分配（LogicCqAllocate/V2）。两者取值差异大（如 950: rtcqDepth=2049, cqeDepth=16384），不可合并 |
| `reportWaitTimeout` (行302) | `maxReportTimeoutCnt` | **功能相关但不等价**。reportWaitTimeout 是超时时间（ms），maxReportTimeoutCnt 是超时重试次数。两者概念不同，需在 DevProperties 中新增 `maxReportTimeoutCnt` 字段 |

**处理原则**：对于已在 DevProperties 中存在的重复字段，直接复用 DevProperties 的字段，不再重复迁移。

#### 3.2.21 字段处理总结

| 字段 | 处理方式 | 目标位置 | 各平台取值是否一致 | 备注 | 待确认疑问 |
| --- | --- | --- | --- | --- | --- |
| maxPersistTaskNum | 迁移到DevProperties | DevProperties（新增字段） | 不一致 | 所有平台模型下沉流均使用，dev_info_reg.cc注册 | 问曾哥该字段是否还有存在的必要 |
| maxTaskNumPerStream | 迁移到DevProperties | DevProperties（从 RtIniAttributes.normalStreamDepth 赋值） | 不一致，三种来源 | 场景一：固定值注册；场景二：rtsqDepth - rtsqReservedTaskNum；场景三：从 normalStreamDepth 更新 | 详见 3.2.2 节 |
| maxSinkTaskNum | 删除 | - | 不一致 | 使用方改为超大值 | - |
| maxSupportTaskNum | 迁移到DevProperties | DevProperties（新增字段） | 不一致 | 4个使用场景，dev_info_reg.cc注册 | - |
| pctraceFileLength | 删除 | - | 两组值 | 老算子注册接口funcMode已废弃，连同 ConfigPCTraceTask 及 context.cc 中 offline pctrace 代码块整体删除 | - |
| pctraceFileHead | 删除 | - | 两组值 | 同上 | - |
| maxAllocStreamNum | 迁移到DevProperties | DevProperties（从 RtIniAttributes.normalStreamNum 赋值） | 不一致 | ini `normal_stream_num` | - |
| stubEventCount | 迁移到DevProperties | DevProperties（新增字段） | 不一致 | `aclrtGetEventAvailNum` 已对外开放，dev_info_reg.cc注册 | - |
| maxReportTimeoutCnt | 迁移到DevProperties | DevProperties（新增字段） | 3组值 | 与reportWaitTimeout不等价，需新增字段 | - |
| maxTaskNumPerHugeStream | 迁移到DevProperties | DevProperties（从 RtIniAttributes.hugeStreamDepth 赋值） | 几乎全0，仅610_lite为8192 | ini `huge_stream_depth` | - |
| maxAllocHugeStreamNum | 迁移到DevProperties | DevProperties（已有，从 RtIniAttributes.hugeStreamNum 赋值） | 几乎全0，仅610_lite为16 | `macroValue_`赋值后未被读取，`props`中已有，改由 ini 更新 | - |
| maxModelNum | 删除 | - | 不一致 | 同步删除 rtGetMaxModelNum 接口，一并清理 DevProperties 中 resetMaxModelNum 字段及相关常量 | - |
| rtsqDepth | 迁移到DevProperties | DevProperties（从 RtIniAttributes.normalStreamDepth 赋值） | 不一致 | ini `normal_stream_depth`，使用最广泛 | - |
| rtcqDepth | 迁移到DevProperties | DevProperties（新增字段） | 仅950平台 | 不能与已有cqeDepth合并，两者值不同 | - |
| baseAicpuStreamId | 迁移到DevProperties | DevProperties（新增字段） | 不一致（910_B_93为2048/32768） | 910_B_93根据驱动特性动态选择 | - |
| expandStreamRsvTaskNum | 迁移到DevProperties | DevProperties（新增字段） | 仅950平台为8 | dev_info_reg.cc注册 | - |
| expandStreamSqDepthAdapt | 迁移到DevProperties | DevProperties（新增字段） | 仅950平台为7 | dev_info_reg.cc注册 | - |
| expandStreamAdditionalSqeNum | 迁移到DevProperties | DevProperties（新增字段） | 仅950平台为8 | dev_info_reg.cc注册 | - |
| rsvAicpuStreamNum | 迁移到DevProperties | DevProperties（新增字段） | 不一致（910_B_93为1024） | 910_B_93平台为1024，其余为0 | - |
| maxPhysicalStreamNum | 迁移到DevProperties | DevProperties（新增字段） | 不一致（910_B_93为2038，其余等于maxAllocStreamNum） | `rtGetMaxStreamAndTask()`返回值，dev_info_reg.cc注册 | - |

### 3.3 5 个接口删除（已完成）

以下 5 个接口已在 commit `7f5acca1` 中完成删除（作者：zhaojingwei，日期：2026-01-04），无需再做删除工作。

| 接口名 | 说明 | 替代方案 |
| --- | --- | --- |
| `rtGetAiCoreMemoryRates` | 获取AI Core内存速率 | 架构师要求下线，算子不应关心rate数字 |
| `rtSetAiCoreMemorySizes` | 设置AI Core内存大小 | helper/GE使用，替换为platform接口获取 |
| `rtGetMemoryConfig` | 获取内存配置 | 无调用方 |
| `rtGetAiCoreSpec` | 获取AI Core规格 | 仅TBE用例调用，TBE替换为rtGetSocVersion（AR已跟踪） |
| `rtAiCoreMemorySizes` | 获取AI Core内存大小 | helper/GE替换为platform接口；pyAsc未对外开放，可下线 |

**删除详情**（commit `7f5acca158fe827540f27ce9b5920515ad0e09d5`）：

共涉及 18 个文件，删除 729 行代码：

| 类别 | 删除的文件 | 说明 |
| --- | --- | --- |
| 外部头文件 | `pkg_inc/runtime/runtime/config.h` | 删除接口声明（32行） |
| 外部头文件 | `pkg_inc/runtime/runtime/mem.h` | 删除接口声明（19行） |
| 内部头文件 | `src/inc/runtime/config.h` | 删除接口声明（32行） |
| 内部头文件 | `src/inc/runtime/mem.h` | 删除接口声明（19行） |
| 业务头文件 | `src/runtime/inc/config.hpp` | 删除内部接口声明（10行） |
| 业务头文件 | `src/runtime/feature/src/api/api.hpp` | 删除 API 层声明（10行） |
| API 实现 | `src/runtime/feature/src/api/api_c.cc` | 删除 C 接口实现（60行） |
| API 实现 | `src/runtime/feature/src/api_impl/api_decorator.cc` | 删除装饰器实现（30行） |
| API 实现 | `src/runtime/feature/src/api_impl/api_decorator.hpp` | 删除装饰器声明（10行） |
| API 实现 | `src/runtime/feature/src/api_impl/api_error.cc` | 删除错误处理实现（43行） |
| API 实现 | `src/runtime/feature/src/api_impl/api_error.hpp` | 删除错误处理声明（10行） |
| API 实现 | `src/runtime/feature/src/api_impl/api_impl.cc` | 删除核心实现（78行） |
| API 实现 | `src/runtime/feature/src/api_impl/api_impl.hpp` | 删除核心声明（9行） |
| 业务实现 | `src/runtime/feature/src/config.cc` | 删除 Config 类相关实现（34行） |
| 测试用例 | `test/platform/910B/rt_api_test.cc` | 删除 API 测试（66行） |
| 测试用例 | `test/platform/910B/rt_utest_api_others.cc` | 删除 API 测试（42行） |
| 测试用例 | `test/platform/910B/rt_utest_api_test_910b.cc` | 删除 API 测试（139行） |
| 测试用例 | `test/platform/910B/rt_utest_config.cc` | 删除 Config 测试（86行） |

### 3.4 cce_file 目录现状

当前 `src/runtime/feature/cce_file/ascend950/` 目录包含：

```
ascend950/
├── CMakeLists.txt          # 编译dcache_lock算子，安装到lib/ascend950
├── dcache_lock_aic.cce     # AIC侧dcache lock算子
└── dcache_lock_aiv.cce     # AIV侧dcache lock算子
```

目录名 `ascend950` 与芯片名称耦合，需改为 npu-arch 编码 `dav_3510`。

## 4 详细设计

### 4.1 MacroInit 删除 + ini 文件解析统一

#### 4.1.1 目标

删除各平台 `dev_info_proc_func.cc` 中的硬编码 MacroInit 函数，所有芯片平台统一通过 platformInfo 从 ini 文件中读取调度规格。

#### 4.1.2 现有方案复用（adc / 610_lite）

**adc 和 610_lite 平台已实现从 ini 文件读取配置字段的完整流程，且经过现网验证。其他 platform 的方案直接复用这套已有代码，不另行实现新方案。**

原有实现位于（已删除）：
- `src/runtime/core/platform/adc/dev_info_proc_func.cc` → `ParseIniFile()` + `InitMDCStreamInfo()`（已删除）
- `src/runtime/core/platform/610_lite/dev_info_proc_func.cc` → `ParseIniFile()` + `InitLiteStreamInfo()`（已删除）

**当前实现**（统一后）：
- `src/runtime/inc/device/ini_parse_utils.h` — 头文件声明
- `src/runtime/core/src/device/ini_parse_utils.cc` — `ParseIniFile()` + `InitStreamInfo()` + `ReadIniUint32()` 实现

现有读取模式如下：

```cpp
// === 第一步：获取 PlatFormInfos（adc/610_lite 已有的 ParseIniFile 模式）===
static void ParseIniFile(rtSocType_t socType, RtIniAttributes &iniAttrs)
{
    const std::string socVersion = GetSocVersionStrByType(socType);
    if (socVersion.empty()) {
        RT_LOG(RT_LOG_WARNING, "Get socversion failed.");
        return;
    }
    if (fe::PlatformInfoManager::Instance().InitializePlatformInfo() != 0U) {
        RT_LOG(RT_LOG_WARNING, "init failed.");
        return;
    }
    fe::OptionalInfos optInfos;
    fe::PlatFormInfos platInfos;
    if (fe::PlatformInfoManager::Instance().GetPlatformInfos(socVersion, platInfos, optInfos) != 0U) {
        RT_LOG(RT_LOG_WARNING, "Get infos failed.");
        return;
    }
    // 调用具体的字段读取函数
    InitStreamInfo(iniAttrs, &platInfos);
}

// === 第二步：逐字段读取（统一实现，位于 ini_parse_utils.cc）===

// 通用读取函数：处理异常转换，超出 UINT32_MAX 时返回 0
uint32_t ReadIniUint32(fe::PlatFormInfos* platInfos, const char* fieldName)
{
    std::string strValue;
    uint32_t val = 0U;
    (void)platInfos->GetPlatformRes("SoCInfo", fieldName, strValue);
    try {
        const unsigned long ulVal = std::stoul(strValue);
        if (ulVal > UINT32_MAX) {
            RT_LOG(RT_LOG_EVENT, "ini field[%s] value[%lu] exceeds uint32 max, ignore.", fieldName, ulVal);
            return 0U;
        }
        val = static_cast<uint32_t>(ulVal);
    } catch (...) {
        RT_LOG(RT_LOG_EVENT, "ini field[%s] value[%s] is invalid.", fieldName, strValue.c_str());
    }
    return val;
}

void InitStreamInfo(RtIniAttributes& iniAttrs, fe::PlatFormInfos* platInfos)
{
    const uint32_t normalNum = ReadIniUint32(platInfos, "normal_stream_num");
    const uint32_t normalDepth = ReadIniUint32(platInfos, "normal_stream_depth");
    const uint32_t hugeNum = ReadIniUint32(platInfos, "huge_stream_num");
    const uint32_t hugeDepth = ReadIniUint32(platInfos, "huge_stream_depth");

    if (normalNum != 0U) { iniAttrs.normalStreamNum = normalNum; }
    if (normalDepth != 0U) { iniAttrs.normalStreamDepth = normalDepth; }
    if (hugeNum != 0U) { iniAttrs.hugeStreamNum = hugeNum; }
    if (hugeDepth != 0U) { iniAttrs.hugeStreamDepth = hugeDepth; }

    RT_LOG(RT_LOG_INFO, "iniAttrs: normalStreamNum=%u, normalStreamDepth=%u, hugeStreamNum=%u, hugeStreamDepth=%u.",
        iniAttrs.normalStreamNum, iniAttrs.normalStreamDepth, iniAttrs.hugeStreamNum, iniAttrs.hugeStreamDepth);
}
```

**关键设计要点**（沿用现有方案）：
- 通过 `GetSocVersionStrByType(socType)` 获取 socVersion 字符串
- 通过 `PlatformInfoManager::Instance().InitializePlatformInfo()` 初始化平台信息
- 通过 `PlatformInfoManager::GetPlatformInfos(socVersion, platInfos, optInfos)` 获取具体平台信息
- 通过 `platInfos->GetPlatformRes("SoCInfo", "字段名", strValue)` 逐字段读取
- 使用 `std::stoul` + `try/catch` 做字符串到整数的转换（`ReadIniUint32` 统一实现，含 UINT32_MAX 溢出检查）
- **字段不存在或解析失败时，值为 0**；赋值时若为 0 则保留原默认值
- 读取完成后打印 INFO 日志记录各字段最终值

#### 4.1.3 ini 文件新增字段

在各芯片的 `Ascendxxx.ini` 文件的 `[SoCInfo]` 段中需确认以下 4 个字段已配置（610_lite 已有 `normal_stream_num`、`huge_stream_num`、`huge_stream_depth`，需补充 `normal_stream_depth`）：

```ini
[SoCInfo]
normal_stream_num=128         # 对应 RtIniAttributes.normalStreamNum，最大可分配普通流数
normal_stream_depth=4096      # 对应 RtIniAttributes.normalStreamDepth，每条普通流的最大任务数（SQE深度）
huge_stream_num=0             # 对应 RtIniAttributes.hugeStreamNum，最大可分配大流数
huge_stream_depth=8192        # 对应 RtIniAttributes.hugeStreamDepth，每条大流的最大任务数
```

#### 4.1.4 各平台改造方案

当前 12 个平台的改造路径如下：

| 平台 | 现状 | 改造方式 |
| --- | --- | --- |
| **adc** | 已有 `ParseIniFile`，读取 `task_num` | 扩展读取字段（补充 `normal_stream_num` 等），删除硬编码 |
| **610_lite** | 已有 `ParseIniFile`，读取 4 个字段 | 补充 `normal_stream_depth` 读取，删除硬编码 |
| cloud / dc / 910_B_93 / 950 / 910_96 / mini / mini_v3 / tiny / as31xm1 / mc62cm12a | 纯硬编码 | 新增 `ParseIniFile`（复用 adc/610_lite 的代码模式），删除硬编码 |

#### 4.1.5 涉及修改的文件

| 文件 | 修改内容 |
| --- | --- |
| `src/runtime/inc/device/dev_info.h` | ✅ 已完成：RtMacroValue → RtIniAttributes（4 字段）；MACRO_VALUE_INIT_FUNC → DEV_PROPS_UPDATE_FUNC；DevDynInfoProcFunc.macroInitFunc → devPropsUpdateFunc |
| `src/runtime/inc/device/device_properties.h` | ✅ 已完成：DevProperties 新增 16 个字段（L312-L327） |
| `src/runtime/inc/device/ini_parse_utils.h` | ✅ 已新增：INI 解析工具头文件 |
| `src/runtime/core/src/device/ini_parse_utils.cc` | ✅ 已新增：ParseIniFile / InitStreamInfo / ReadIniUint32 实现 |
| `src/runtime/inc/runtime.hpp` | ✅ 已完成：MacroInit → UpdateDevProperties(chipType, socVersion)，macroValue_ 已删除（iniAttrs 改为局部变量） |
| `src/runtime/core/src/runtime.cc` | ✅ 已完成：新增 UpdateDevProperties / CompareAndUpdate / UpdateDevPropertiesFromIniAttrs（L255-L342），含缓存刷新逻辑 |
| 11 个平台 `core/platform/*/dev_info_proc_func.cc` | ✅ 已删除：610_lite, 910_96, 910_B_93, 950, adc, as31xm1, cloud, dc, mini, mini_v3, tiny |
| `config/910_B_93/dev_info_proc_func.cc` | ✅ 已新建：使用 devPropsUpdateFunc（UpdateDevProps910B）动态调整 baseAicpuStreamId |
| `config/mc32dm11a/dev_info_proc_func.cc` | ❌ 待适配：仍使用旧 macroInitFunc 模式 |
| 15 个平台 `config/*/dev_info_reg.cc` | ✅ 已完成：注册 16 个迁移字段默认值 |
| 3 个平台 `config/{mc32dm11a,bs9sx1a,xpu}/dev_info_reg.cc` | ❌ 待适配：尚未添加迁移字段 |
| `src/platform/platform_config/cann/*.ini` | 各芯片 ini 补充 `normal_stream_num` 等字段 |

### 4.2 RtMacroValue 重构为 RtIniAttributes

**目标**：将 `RtMacroValue` 结构体重命名为 `RtIniAttributes`，删除原有全部 20 个字段，替换为 4 个语义清晰的 ini 读取字段（初始值均为 0）。`RtIniAttributes` 复用原 `RtMacroValue` 的 ini 读取方式，作为 ini 配置的统一承载结构；原有 20 个字段全部迁移到 `DevProperties` 或直接删除，DevProperties 中相关字段的值从 `RtIniAttributes` 赋值或由 `dev_info_reg.cc` 注册。

#### 4.2.1 RtIniAttributes 新结构体定义

```cpp
// 实际代码位于 src/runtime/inc/device/dev_info.h
struct RtIniAttributes {
    uint32_t normalStreamNum = 0U;     // ini SoCInfo.normal_stream_num
    uint32_t normalStreamDepth = 0U;   // ini SoCInfo.normal_stream_depth
    uint32_t hugeStreamNum = 0U;       // ini SoCInfo.huge_stream_num
    uint32_t hugeStreamDepth = 0U;     // ini SoCInfo.huge_stream_depth
};
```

#### 4.2.2 RtIniAttributes 字段与 ini 映射关系

| RtIniAttributes 字段 | ini 键名 | 含义 | 对应原 RtMacroValue 字段 |
| --- | --- | --- | --- |
| `normalStreamNum` | `SoCInfo.normal_stream_num` | 最大可分配普通流数 | `maxAllocStreamNum` |
| `normalStreamDepth` | `SoCInfo.normal_stream_depth` | 普通流的 SQE 深度，即 `rtsqDepth` | `rtsqDepth`（`maxTaskNumPerStream` 由此值计算得到，详见 3.2.2 节） |
| `hugeStreamNum` | `SoCInfo.huge_stream_num` | 最大可分配大流数 | `maxAllocHugeStreamNum` |
| `hugeStreamDepth` | `SoCInfo.huge_stream_depth` | 每条大流的最大任务数 | `maxTaskNumPerHugeStream` |

#### 4.2.3 DevProperties 字段从 RtIniAttributes 比对更新

`RtIniAttributes` 从 ini 读取后，DevProperties 中的相关字段将从 `RtIniAttributes` 中比对更新。更新规则如下：

1. **RtIniAttributes 中的值为 0 时，不更新**（ini 字段不存在或解析失败时值为 0，保留 DevProperties 中由 `dev_info_reg.cc` 注册的原值）
2. **RtIniAttributes 中的值非 0 且与 DevProperties 中的值一致时，正常更新**
3. **RtIniAttributes 中的值非 0 但与 DevProperties 中的值不一致时，打印 Error 日志（写明两者的值），暂不更新**（确保切换期间行为不变，待确认 ini 值与原硬编码值对齐后再放开）

| DevProperties 字段 | 赋值来源 | 说明 |
| --- | --- | --- |
| `maxAllocStreamNum` | `iniAttrs.normalStreamNum` | 比对更新 |
| `maxTaskNumPerStream` | 由 `iniAttrs.normalStreamDepth` 计算或直接赋值 | 部分平台需减去 rtsqReservedTaskNum，计算后再比对 |
| `rtsqDepth` | `iniAttrs.normalStreamDepth` | 比对更新，硬件 RTSQ 最大 SQE 深度 |
| `maxAllocHugeStreamNum` | `iniAttrs.hugeStreamNum` | 比对更新，DevProperties 中已有该字段 |
| `maxTaskNumPerHugeStream` | `iniAttrs.hugeStreamDepth` | 比对更新 |

**比对更新伪代码**：

```cpp
// 通用比对更新函数：ini 值非零时用 ini 值更新 DevProperties 字段，值不一致时打 Error 日志
void CompareAndUpdate(uint32_t &propsValue, uint32_t iniValue, const char *fieldName)
{
    if (iniValue == 0U) {
        return;  // ini 未配置或解析失败，保留原值
    }
    if (iniValue == propsValue) {
        return;  // 值一致，无需更新
    }
    // 值不一致，打印 WARNING 日志并更新为 ini 值
    RT_LOG(RT_LOG_WARNING, "Field[%s] ini value[%u] != DevProperties value[%u], update to ini value.",
           fieldName, iniValue, propsValue);
    propsValue = iniValue;
}

// 使用示例
DevProperties props;
GET_DEV_PROPERTIES(chipTypeValue, props);

CompareAndUpdate(props.maxAllocStreamNum, iniAttrs.normalStreamNum, "maxAllocStreamNum");
CompareAndUpdate(props.rtsqDepth, iniAttrs.normalStreamDepth, "rtsqDepth");
CompareAndUpdate(props.maxAllocHugeStreamNum, iniAttrs.hugeStreamNum, "maxAllocHugeStreamNum");
CompareAndUpdate(props.maxTaskNumPerHugeStream, iniAttrs.hugeStreamDepth, "maxTaskNumPerHugeStream");

// maxTaskNumPerStream 需先计算再比对
if (iniAttrs.normalStreamDepth != 0U && props.rtsqReservedTaskNum > 0U) {
    uint32_t calculated = iniAttrs.normalStreamDepth - props.rtsqReservedTaskNum;
    CompareAndUpdate(props.maxTaskNumPerStream, calculated, "maxTaskNumPerStream");
} else if (iniAttrs.normalStreamDepth != 0U) {
    CompareAndUpdate(props.maxTaskNumPerStream, iniAttrs.normalStreamDepth, "maxTaskNumPerStream");
}

// 将更新后的 props 写回 DevInfoManage
SET_DEV_PROPERTIES(chipTypeValue, props);
starsPendingMax_ = props.rtsqDepth * 3U / 4U;
```

> **设计意图**：ini 值为最终权威配置源。当 ini 值与 DevProperties 硬编码值不一致时，打 WARNING 日志以便排查配置差异，同时以 ini 值为准更新 DevProperties。ini 值为 0 时保留原值并打 INFO 日志，值相同时跳过并打 INFO 日志。更新后通过 `SET_DEV_PROPERTIES` 写回 `DevInfoManage`，确保后续所有通过 `GET_DEV_PROPERTIES` 获取的值为 ini 覆盖后的最终值。
>
> **实际代码位置**：`CompareAndUpdate()` 实现在 `core/src/runtime.cc:260-273`，`UpdateDevPropertiesFromIniAttrs()` 在 `core/src/runtime.cc:276-298`。

#### 4.2.4 原 RtMacroValue 20 个字段处置方式

原 `RtMacroValue` 的 20 个字段全部从结构体中删除，按以下方式处置：

**（一）迁移到 DevProperties，值从 RtIniAttributes 赋值（5 个）**：这些字段迁移到 DevProperties 后，其值由 `RtIniAttributes` 从 ini 读取后赋值更新。

| 原字段 | DevProperties 字段 | 赋值来源（RtIniAttributes） | ini 键名 |
| --- | --- | --- | --- |
| `maxAllocStreamNum` | `maxAllocStreamNum` | `normalStreamNum` | `normal_stream_num` |
| `rtsqDepth` | `rtsqDepth`（新增） | `normalStreamDepth` | `normal_stream_depth` |
| `maxTaskNumPerStream` | `maxTaskNumPerStream`（新增） | `normalStreamDepth` 计算得到（部分平台需减去 rtsqReservedTaskNum） | `normal_stream_depth` |
| `maxAllocHugeStreamNum` | `maxAllocHugeStreamNum`（已存在） | `hugeStreamNum` | `huge_stream_num` |
| `maxTaskNumPerHugeStream` | `maxTaskNumPerHugeStream`（新增） | `hugeStreamDepth` | `huge_stream_depth` |

**（二）迁移到 DevProperties 新增字段，由 `dev_info_reg.cc` 注册（11 个）**：仍有使用方，由各平台硬编码注册。

| 原字段 | 处理方式 |
| --- | --- |
| `maxPersistTaskNum` | 迁移到 DevProperties 新增字段，由各平台 `dev_info_reg.cc` 注册 |
| `maxSupportTaskNum` | 迁移到 DevProperties 新增字段，由各平台 `dev_info_reg.cc` 注册 |
| `stubEventCount` | 迁移到 DevProperties 新增字段，由各平台 `dev_info_reg.cc` 注册。`aclrtGetEventAvailNum` 已对外开放，不能删除 |
| `maxReportTimeoutCnt` | 迁移到 DevProperties 新增字段，由 `dev_info_reg.cc` 注册 |
| `rtcqDepth` | 迁移到 DevProperties 新增字段，不与已有 cqeDepth 合并 |
| `baseAicpuStreamId` | 迁移到 DevProperties 新增字段，910_B_93 根据驱动特性动态设置 |
| `expandStreamRsvTaskNum` | 迁移到 DevProperties 新增字段，由 `dev_info_reg.cc` 注册 |
| `expandStreamSqDepthAdapt` | 迁移到 DevProperties 新增字段，由 `dev_info_reg.cc` 注册 |
| `expandStreamAdditionalSqeNum` | 迁移到 DevProperties 新增字段，由 `dev_info_reg.cc` 注册 |
| `rsvAicpuStreamNum` | 迁移到 DevProperties 新增字段，910_B_93 为 1024，其余为 0 |
| `maxPhysicalStreamNum` | 迁移到 DevProperties 新增字段，由各平台 `dev_info_reg.cc` 注册（910_B_93 为 2038，其余等于 normalStreamNum） |

**（三）直接删除（4 个）**：已废弃或无使用方。

| 原字段 | 删除理由 |
| --- | --- |
| `maxSinkTaskNum` | 不应拦截用户 task 总数，使用方改为超大值 |
| `pctraceFileLength` | 老算子注册接口 funcMode 已废弃，连同 ConfigPCTraceTask 整体删除 |
| `pctraceFileHead` | 同上 |
| `maxModelNum` | 同步删除 rtGetMaxModelNum 接口，一并清理 DevProperties 中 `resetMaxModelNum` 字段及相关常量 |

#### 4.2.5 具体实施步骤

1. 在 `dev_info.h` 中将 `RtMacroValue` 重命名为 `RtIniAttributes`，删除原有 20 个字段，替换为 4 个新字段（`normalStreamNum`、`normalStreamDepth`、`hugeStreamNum`、`hugeStreamDepth`）
2. 各芯片 ini 文件确认 `normal_stream_num`、`normal_stream_depth`、`huge_stream_num`、`huge_stream_depth` 字段已配置
3. `ParseIniFile` 统一读取 4 个 ini 字段填入 `RtIniAttributes`
4. 从 `RtIniAttributes` 赋值更新 DevProperties 中的 5 个字段（`maxAllocStreamNum`、`maxTaskNumPerStream`、`rtsqDepth`、`maxAllocHugeStreamNum`、`maxTaskNumPerHugeStream`）
5. 11 个迁移字段（maxPersistTaskNum / maxSupportTaskNum / stubEventCount / rtcqDepth / baseAicpuStreamId / rsvAicpuStreamNum / maxReportTimeoutCnt / expandStreamRsvTaskNum / expandStreamSqDepthAdapt / expandStreamAdditionalSqeNum / maxPhysicalStreamNum）在各平台 `dev_info_reg.cc` 中注册到 DevProperties
6. 所有使用 `macroValue_` 的地方改为通过 DevProperties 获取
7. 删除 4 个废弃字段及其使用方
8. ✅ 已删除 11 个旧平台的 MacroInit 硬编码函数（`core/platform/*/dev_info_proc_func.cc`）；910_B_93 新建 `config/910_B_93/dev_info_proc_func.cc` 使用 `devPropsUpdateFunc`；mc32dm11a 的 `dev_info_proc_func.cc` 待适配
9. ✅ 已将 `DevDynInfoProcFunc.macroInitFunc` (MACRO_VALUE_INIT_FUNC) 替换为 `DevDynInfoProcFunc.devPropsUpdateFunc` (DEV_PROPS_UPDATE_FUNC)

### 4.3 DevProperties 成员变量缓存同步

#### 4.3.1 问题描述

`DevProperties` 在 `DevInfoManage` 中作为权威数据源（通过 `REGISTER_DEV_PROPERTIES` 静态注册），但有 3 个类将其作为**成员变量缓存**了一份副本：

| 类 | 成员变量 | 设置时机 | 文件位置 |
| --- | --- | --- | --- |
| `Runtime` | `curChipProperties_` | `InitChipAndSocType()` 中通过 `GET_DEV_PROPERTIES` 拷贝 | `runtime.cc:909` |
| `Runtime` | `propertiesMap_` | `InitChipAndSocType()` 中通过 `GET_ALL_DEV_PROPERTIES` 拷贝 | `runtime.cc:907` |
| `NpuDriver` | `properties_` | 构造函数中通过 `GET_DEV_PROPERTIES` 拷贝 | `npu_driver.cc:41` |
| `RawDevice` | `properties_` | `RawDevice::Init()` 中通过 `GET_DEV_PROPERTIES` 拷贝 | `raw_device.cc:534` |

`UpdateDevProperties()` 在以下两个调用点通过 `SET_DEV_PROPERTIES` 更新了 `DevInfoManage` 中的值：

| 调用点 | 场景 | 文件位置 |
| --- | --- | --- |
| `Runtime::Init()` → `UpdateDevProperties(chipType_, socVersion)` | 在线场景 | `runtime.cc:1334`（在 `InitChipAndSocType()` 之后） |
| `rtSetSocVersion()` → `UpdateDevProperties(socInfo.chipType, socVersion)` | 离线场景 | `api_c_soc.cc:105` |

更新来源有两处：
1. **`UpdateDevPropertiesFromIniAttrs`**：从 ini 文件读取值更新 5 个字段（`maxAllocStreamNum`、`rtsqDepth`、`maxTaskNumPerStream`、`maxAllocHugeStreamNum`、`maxTaskNumPerHugeStream`）
2. **`devPropsUpdateFunc` 回调**（如 910_B_93 的 `UpdateDevProps910B`）：运行时查询驱动特性动态修正字段（如 `baseAicpuStreamId`）

**问题**：`UpdateDevProperties()` 更新 `DevInfoManage` 后，上述 3 个类的缓存副本未同步刷新，导致后续通过成员变量读取到的仍是**更新前的原始值**。

#### 4.3.2 影响分析

**Runtime::curChipProperties_**（影响最大）：
- 在 `InitChipAndSocType()` 中设置（`runtime.cc:909`），**早于** `UpdateDevProperties()`（`runtime.cc:1334`）
- 被 `Runtime` 的多个内联方法直接使用：`GetStarsFftsDefaultKernelCredit()`、`GetDefaultKernelCredit()`、`GetKernelCreditScaleUS()`、`GetMaxKernelCredit()` 等（`runtime.hpp:568-604`）
- 这些方法在整个 Runtime 生命周期内被频繁调用，**必然读到过期值**
- `rtSetSocVersion` 场景下也不会刷新此缓存

**Runtime::propertiesMap_**（影响较大）：
- 同样在 `InitChipAndSocType()` 中设置（`runtime.cc:907`），早于 `UpdateDevProperties()`
- 被 `ChipIsHaveStars()` 使用（`runtime.cc:253`）
- `UpdateDevProperties` 只更新了 `DevInfoManage` 中的数据，`propertiesMap_` 中的副本仍是旧值
- `rtSetSocVersion` 场景下：`UpdateDevProperties(B, socVersionB)` 更新了 `DevInfoManage[B]`，但 `propertiesMap_` 可能不含 B 的条目（`InitChipAndSocType` 时填充的是 A 的数据）

**NpuDriver::properties_**（影响中等）：
- `NpuDriver` 通过 `DriverFactory` 懒加载（`Instance_()` 返回 `new NpuDriver()`），首次调用 `driverFactory_.GetDriver(NPU_DRIVER)` 时构造
- 如果 `NpuDriver` 在 `UpdateDevProperties()` 之后首次构造，则读取到的是更新后的值（无问题）
- 如果 `NpuDriver` 在 `UpdateDevProperties()` 之前已构造，则缓存值过期
- 被 `printf.cc` 等通过 `curDrv->GetDevProperties()` 使用

**RawDevice::properties_**（影响中等）：
- `RawDevice::Init()` 在 `SetDevice` 时调用，`Runtime::Init()` 流程下在 `UpdateDevProperties()` 之后，读取的是已更新值
- 但 `rtSetSocVersion` 调用 `UpdateDevProperties()` 后**不会重新调用** `RawDevice::Init()`，若此前已有 `SetDevice` 创建的 `RawDevice` 对象，其缓存将过期
- `RawDevice` 的 `properties_` 被大量使用方通过 `device_->GetDevProperties()` 读取（`arg_loader`、`task`、`stream` 等模块），影响范围广

#### 4.3.3 修改方案

**方案：在 `UpdateDevProperties()` 末尾同步刷新 `Runtime` 和 `NpuDriver` 的缓存副本**

**（一）刷新 Runtime::curChipProperties_ 和 Runtime::propertiesMap_**

在 `UpdateDevProperties()` 末尾（`runtime.cc` 现有 `starsPendingMax_` 计算之后），追加刷新逻辑：

```cpp
void Runtime::UpdateDevProperties(const rtChipType_t chipTypeValue, const std::string& socVersion)
{
    // ... 现有逻辑：ParseIniFile + UpdateDevPropertiesFromIniAttrs + devPropsUpdateFunc ...

    DevProperties finalProps;
    if (GET_DEV_PROPERTIES(chipTypeValue, finalProps) == RT_ERROR_NONE) {
        starsPendingMax_ = finalProps.rtsqDepth * 3U / 4U;

        // 同步刷新 Runtime 缓存的成员变量
        propertiesMap_[chipTypeValue] = finalProps;
        if (chipTypeValue == GetChipType()) {
            curChipProperties_ = finalProps;
        }
    }
}
```

> **设计要点**：
> - `propertiesMap_[chipTypeValue] = finalProps`：按 chipType 精确更新 map 中对应条目，不影响其他 chipType 的缓存
> - `curChipProperties_` 仅在 `chipTypeValue == GetChipType()` 时刷新，避免 `rtSetSocVersion(B)` 时误覆盖当前芯片的缓存
> - 此处已持有 `finalProps`（`UpdateDevProperties` 末尾的 `GET_DEV_PROPERTIES` 结果），无需额外读取
> - 两个调用点（`Runtime::Init` 和 `rtSetSocVersion`）均走此路径，行为一致

**（二）刷新 NpuDriver::properties_**

为 `NpuDriver` 新增 `RefreshDevProperties()` 方法，在 `UpdateDevProperties()` 中调用：

```cpp
// npu_driver.hpp
void RefreshDevProperties(const DevProperties& props);

// npu_driver.cc
void NpuDriver::RefreshDevProperties(const DevProperties& props)
{
    properties_ = props;
}
```

在 `UpdateDevProperties()` 中追加：

```cpp
void Runtime::UpdateDevProperties(const rtChipType_t chipTypeValue, const std::string& socVersion)
{
    // ... 现有逻辑 + Runtime 缓存刷新 ...

    // 刷新 NpuDriver 缓存（如果已构造，避免懒加载创建）
    Driver* const npuDrv = driverFactory_.GetDriverIfCreated(NPU_DRIVER);
    if (npuDrv != nullptr) {
        npuDrv->RefreshDevProperties(finalProps);
    }
}
```

> **设计要点**：
> - 使用 `driverFactory_.GetDriverIfCreated()` 获取已有实例，若 `NpuDriver` 尚未构造则返回 `nullptr`，不会触发懒加载构造
> - 若 `NpuDriver` 尚未构造，后续首次构造时会从 `DevInfoManage` 读取已更新的值，无需额外处理
> - `RefreshDevProperties` 声明在基类 `Driver` 中（虚方法），`NpuDriver` 覆写实现

**（三）刷新 RawDevice::properties_**

`RawDevice` 实例存储在 `Runtime::devices_[devId][tsId]` 数组中。在 `UpdateDevProperties()` 中遍历已创建的 `Device` 对象并刷新其缓存：

为 `Device` 基类新增虚方法 `RefreshDevProperties()`，`RawDevice` 覆写实现：

```cpp
// device.hpp（基类）
virtual void RefreshDevProperties(const DevProperties& props) {}

// raw_device.hpp
void RefreshDevProperties(const DevProperties& props) override
{
    properties_ = props;
}
```

在 `UpdateDevProperties()` 中追加遍历刷新逻辑：

```cpp
// 刷新已创建的 RawDevice 缓存（仅匹配 chipType 的 device）
for (uint32_t i = 0U; i <= RT_MAX_DEV_NUM; i++) {
    for (uint32_t j = 0U; j < tsNum_; j++) {
        Device* const dev = devices_[i][j].GetVal();
        if ((dev != nullptr) && (dev->GetChipType() == chipTypeValue)) {
            dev->RefreshDevProperties(finalProps);
        }
    }
}
```

> **设计要点**：
> - 仅遍历已创建的 device 对象（`GetVal()` 返回 `nullptr` 则跳过），不触发新 device 创建
> - **仅刷新 chipType 匹配的 device**，避免多芯片场景下误覆盖其他芯片的缓存
> - 尚未创建的 `RawDevice` 在后续 `SetDevice` → `Init()` 时从 `DevInfoManage` 读取已更新的值，无需额外处理
> - `rtSetSocVersion` 场景下，若此前已有 `SetDevice`，已有 device 对象的缓存通过此遍历刷新

#### 4.3.4 涉及修改的文件

| 文件 | 修改内容 |
| --- | --- |
| `src/runtime/core/src/runtime.cc` | `UpdateDevProperties()` 末尾追加刷新 `propertiesMap_`、`curChipProperties_`、`NpuDriver::properties_`、`RawDevice::properties_` 的逻辑 |
| `src/runtime/driver/npu_driver.hpp` | 新增 `RefreshDevProperties()` 方法声明 |
| `src/runtime/driver/npu_driver.cc` | 新增 `RefreshDevProperties()` 实现 |
| `src/runtime/inc/driver.hpp`（如需） | 基类 `Driver` 新增 `RefreshDevProperties()` 虚方法声明 |
| `src/runtime/core/src/device/device.hpp` | 基类 `Device` 新增 `RefreshDevProperties()` 虚方法（默认空实现） |
| `src/runtime/core/src/device/raw_device.hpp` | `RawDevice` 覆写 `RefreshDevProperties()` |

#### 4.3.5 时序示意

**修改前（Runtime::Init 流程）**：
```
InitChipAndSocType()
  → GET_ALL_DEV_PROPERTIES(propertiesMap_)     // ① 拷贝原始值到 propertiesMap_
  → GET_DEV_PROPERTIES(chipType_, curChipProperties_)  // ② 拷贝原始值到 curChipProperties_
UpdateDevProperties(chipType_, socVersion)
  → UpdateDevPropertiesFromIniAttrs()          // ③ 更新 DevInfoManage（ini 覆盖）
  → devPropsUpdateFunc()                       // ④ 更新 DevInfoManage（910B 动态修正）
  → starsPendingMax_ = ...                     // ⑤ 仅更新了 starsPendingMax_
// ⚠️ propertiesMap_ 和 curChipProperties_ 仍是 ①② 的原始值
```

**修改后**：
```
InitChipAndSocType()
  → GET_ALL_DEV_PROPERTIES(propertiesMap_)     // ① 拷贝原始值
  → GET_DEV_PROPERTIES(chipType_, curChipProperties_)  // ② 拷贝原始值
UpdateDevProperties(chipType_, socVersion)
  → UpdateDevPropertiesFromIniAttrs()          // ③ 更新 DevInfoManage
  → devPropsUpdateFunc()                       // ④ 更新 DevInfoManage
  → starsPendingMax_ = ...                     // ⑤
  → propertiesMap_[chipType] = finalProps      // ⑥ 刷新 Runtime map 缓存
  → curChipProperties_ = finalProps            // ⑦ 刷新 Runtime 当前芯片缓存
  → npuDrv->RefreshDevProperties(finalProps)   // ⑧ 刷新 NpuDriver 缓存
  → 遍历 devices_[][] 刷新 RawDevice 缓存      // ⑨ 刷新已创建的 RawDevice 缓存
// ✅ 所有缓存副本与 DevInfoManage 一致
```

### 4.4 cce_file 目录名修改

将 `src/runtime/feature/cce_file/ascend950/` 重命名为 `src/runtime/feature/cce_file/dav_3510/`。

涉及修改：

| 文件 | 修改内容 |
| --- | --- |
| `src/runtime/feature/cce_file/ascend950/CMakeLists.txt` | 移动到 `dav_3510/CMakeLists.txt`，修改安装路径 `lib/ascend950` → `lib/dav_3510` |
| `src/runtime/feature/cce_file/ascend950/*.cce` | 移动到 `dav_3510/` 目录下 |
| 上层 CMakeLists.txt | 更新引用路径 |
| Runtime 加载逻辑 | 更新从 `lib/ascend950` 加载算子二进制的路径为 `lib/dav_3510` |

### 4.5 5 个接口删除（已完成）

5 个接口已在 commit `7f5acca1`（2026-01-04）中完成删除，详见 3.3 节。

**剩余清理项**：
- 删除 `rtGetMaxModelNum` 接口（`maxModelNum` 字段删除后，GE 已不再调用，接口同步删除）
- `rtGetAvailEventNum` / `aclrtGetEventAvailNum` 接口保留（`stubEventCount` 字段迁移到 DevProperties 后，接口改为从 DevProperties 读取）

## 5 实现计划

> **当前进度**：主体提交 `3f6b29d1`，后续修复提交 `ab1a7274`、`4f479d6a`、`acb659e7`。15/18 平台已完成迁移，mc32dm11a / bs9sx1a / xpu 待适配。

| 步骤 | 内容 | 状态 |
|------|------|------|
| 1 | RtMacroValue → RtIniAttributes（4 字段）| ✅ 已完成 |
| 2 | 各芯片 ini 文件确认 normal_stream_num 等 4 个字段已配置 | ✅ 已完成 |
| 3 | ParseIniFile 统一读取 → UpdateDevPropertiesFromIniAttrs 更新 DevProperties | ✅ 已完成（`ini_parse_utils.cc` + `runtime.cc`） |
| 4 | 16 个迁移字段在各平台 dev_info_reg.cc 中注册 | ✅ 15/18 平台完成（mc32dm11a / bs9sx1a / xpu 待适配） |
| 5 | 所有使用 macroValue_ 的地方改为 DevProperties 查询 | ✅ 已完成 |
| 6 | 删除 4 个废弃字段及使用方（含 rtGetMaxModelNum 接口） | ✅ 已完成 |
| 7 | 删除旧 MacroInit 硬编码函数 | ✅ 11 个平台已删除；910_B_93 新建 devPropsUpdateFunc；mc32dm11a 待适配 |
| 8 | DevDynInfoProcFunc.macroInitFunc → devPropsUpdateFunc | ✅ 已完成 |
| 9 | 5 个废弃接口已在 commit `7f5acca1` 中删除；rtGetMaxModelNum 同步删除 | ✅ 已完成 |
| 10 | cce_file 目录名改为 dav_3510 | 待确认 |
| 11 | UpdateDevProperties 后同步刷新 Runtime/NpuDriver/RawDevice 的 DevProperties 缓存副本 | ✅ 已完成 |

## 6 风险与约束

| 风险项 | 说明 | 应对措施 |
| --- | --- | --- |
| ini 字段值与硬编码值不一致 | 新增 ini 字段的值需与当前硬编码值严格对齐 | RtIniAttributes 更新 DevProperties 时做比对验证：值为 0 不更新（打 INFO 日志），值非 0 但不一致时打 WARNING 日志并以 ini 值为准更新 |
| `maxTaskNumPerStream` 三种场景 | 该字段存在三种赋值场景：固定值（6个平台）、rtsqDepth 减法（4个平台）、ini 覆盖（2个平台），需确保统一到 DevProperties 后各平台行为不变 | 场景一直接注册固定值；场景二通过 rtsqReservedTaskNum 计算；场景三注册默认值后从 ini 覆盖。详见 3.2.2 节 |
| `maxReportTimeoutCnt` 迁移 | 该字段非芯片规格但 MDC/STARS 仍在使用 | 迁移到 DevProperties 新增字段，由 `dev_info_reg.cc` 注册 |
| 外部接口删除/废弃影响 | 5 个接口已在 `7f5acca1` 中删除；`rtGetMaxModelNum` 同步删除；`rtGetAvailEventNum` / `aclrtGetEventAvailNum` 保留 | `rtGetMaxModelNum` 删除前已确认 GE 无调用方；`rtGetAvailEventNum` 因 `aclrtGetEventAvailNum` 已对外开放需保留，`stubEventCount` 迁移到 DevProperties |
| cce_file 路径变更 | 加载算子二进制的路径变更可能影响运行时 | 确保 Runtime 加载逻辑同步更新 |
| DevProperties 缓存副本不同步 | `UpdateDevProperties` 通过 `SET_DEV_PROPERTIES` 更新 `DevInfoManage` 后，`Runtime::curChipProperties_`、`Runtime::propertiesMap_`、`NpuDriver::properties_` 仍持有原始值 | 在 `UpdateDevProperties()` 末尾统一刷新三处缓存副本，详见 4.3 节 |
| 运行时切换 SoC version 属性读取路径差异 | 修改后属性读取侧存在两种路径（见 6.1 节详细分析），`device_->GetDevProperties()` 路径在运行时切换 SoC 时可能读到旧平台值 | 离线场景无真实 device 对象，不会走 `device_->GetDevProperties()` 路径，实际不会触发；在线场景不存在运行时切换 SoC 的用法 |

### 6.1 MacroInit → UpdateDevProperties 调用点等价性分析

#### 6.1.1 两个调用点

修改前 `MacroInit(chipType)` 和修改后 `UpdateDevProperties(chipType, socVersion)` 均在以下两个位置被调用：

| 调用点 | 场景 | 文件位置 |
| --- | --- | --- |
| `rtSetSocVersion()` | 离线场景，用户手动设置 SoC 版本 | `src/runtime/api/api_c_soc.cc` |
| `Runtime::Init()` → `InitChipAndSocType()` 之后 | 在线场景，Runtime 初始化 | `src/runtime/core/src/runtime.cc` |

两个调用点均走完全相同的 `UpdateDevProperties` 路径：

```
UpdateDevProperties(chipType, socVersion)                          // runtime.cc L302-L342
  → RtIniAttributes iniAttrs = {}               // L304: 局部变量
  → ParseIniFile(socVersion, iniAttrs)           // L305: 统一读 ini 文件
  → UpdateDevPropertiesFromIniAttrs(chipType, iniAttrs)  // L306: CompareAndUpdate 更新 DevProperties
  → devPropsUpdateFunc(props)                   // L308-L314: 仅 910_B_93：动态查驱动特性修正 baseAicpuStreamId
  → starsPendingMax_ = finalProps.rtsqDepth * 3/4  // L318
  → 刷新 propertiesMap_ / curChipProperties_     // L321-L324
  → 刷新 NpuDriver 缓存副本                      // L327-L330
  → 刷新已有 RawDevice 缓存副本（chipType 匹配）  // L333-L341
```

`REGISTER_DEV_PROPERTIES` 是静态初始化（全局变量，main 函数之前完成），因此两个调用点执行时 DevProperties 均已就绪，`GET_DEV_PROPERTIES` / `SET_DEV_PROPERTIES` 能正常工作。

#### 6.1.2 910_B_93 baseAicpuStreamId 动态修正

910_B_93 平台的 `baseAicpuStreamId` 需要运行时查询驱动特性，无法通过 ini 文件静态配置，因此需要额外的 `devPropsUpdateFunc` 回调：

**修改前**（在 `MacroInit910B` 中一个函数完成）：
```cpp
value.baseAicpuStreamId = BASE_AICPU_STREAM_ID_V2;  // 默认 2048
if (NpuDriver::CheckIsSupportFeature(0U, FEATURE_TRSDRV_SQ_SUPPORT_DYNAMIC_BIND)) {
    value.baseAicpuStreamId = BASE_AICPU_STREAM_ID_V2_MAX_STREAM;  // 支持动态绑定则 32768
}
```

**修改后**（拆为两层）：
- **第一层**：`dev_info_reg.cc` 静态注册默认值 `.baseAicpuStreamId = 2048U`
- **第二层**：`devPropsUpdateFunc`（`UpdateDevProps910B`）运行时查驱动特性，条件覆盖为 32768

其余已迁移平台的 `baseAicpuStreamId` 均为固定值（大部分为 1024），在 `dev_info_reg.cc` 中注册即可，无需 `devPropsUpdateFunc`。mc32dm11a 的 `baseAicpuStreamId = 1024` 也是固定值，迁移后无需保留 `devPropsUpdateFunc`。

#### 6.1.3 修改前后整体差异

| 对比项 | 修改前（MacroInit） | 修改后（UpdateDevProperties） |
| --- | --- | --- |
| 值的来源 | 运行时全量硬编码覆盖 `macroValue_` | 静态注册默认值（`dev_info_reg.cc`）+ 运行时 ini 增量覆盖 |
| 覆盖方式 | 全量：每次调用重置所有字段 | 增量：ini 值为 0 时跳过，值相同时跳过 |
| 默认值保障 | `MacroInitDefault()` 运行时兜底，填一整套默认值 | `REGISTER_DEV_PROPERTIES` 静态初始化，无运行时兜底（fallback 路径仅设置 `starsPendingMax_`） |
| 存储方式 | 单一全局静态变量 `macroValue_` | 按 chipType 索引的 `propertiesMap`（每平台独立） |
| 更新字段数 | 十几个字段全部硬编码赋值 | `UpdateDevPropertiesFromIniAttrs` 仅更新 5 个字段，其余 11 个由 `dev_info_reg.cc` 注册 |

#### 6.1.4 运行时切换 SoC version 的等价性

假设场景：`Runtime::Init()` 初始化为平台 A → 用户调用 `rtSetSocVersion` 切换到平台 B。

**修改前**：
```
Init(A)  → MacroInit(A) → macroValue_ = A 的值（全量覆盖）
SetSoc(B)→ MacroInit(B) → macroValue_ = B 的值（全量覆盖）
后续读 macroValue_ → 拿到 B 的值 ✓（单一全局变量，后者覆盖前者）
```

**修改后**：
```
Init(A)  → UpdateDevProperties(A, socVersionA) → 更新 propertiesMap[A]，chipType_ = A
SetSoc(B)→ UpdateDevProperties(B, socVersionB) → 更新 propertiesMap[B]
                               注意：chipType_ 未更新，只改了 GlobalContainer
```

修改后属性读取侧存在两种路径：

| 读取方式 | 用的 chipType | 切换后能拿到 B 的值？ | 涉及文件 |
| --- | --- | --- | --- |
| `GET_DEV_PROPERTIES(GetChipType(), props)` | `GetChipType()` 优先取 `GlobalContainer::GetRtChipType()` | **能** ✓ | `runtime.cc`（AllocAiCpuStreamId / FreeAiCpuStreamId / GetRuntimeStreamNum） |
| `device_->GetDevProperties()` | device 对象绑定的 chipType | **不一定** ⚠️ | `stream.cc` / `context.cc` / `task_allocator.cc` |

其中 `GetChipType()` 的实现保证了切换后能拿到正确的 chipType：
```cpp
rtChipType_t Runtime::GetChipType() const {
    if (GlobalContainer::GetSocType() != SOC_BEGIN) {
        return GlobalContainer::GetRtChipType();  // rtSetSocVersion 设了这个值
    }
    return chipType_;
}
```

而 `device_->GetDevProperties()` 取决于 device 对象创建时绑定的 chipType，如果 `rtSetSocVersion` 切换了平台但已有的 device 对象未更新其 DevProperties 引用，则读到的仍然是旧平台的值。

**实际影响评估**：`rtSetSocVersion` 主要用于**离线场景**（没有真实 device 对象），`device_->GetDevProperties()` 这些路径是**在线场景**（有真实 device）才会走到。在线场景不存在运行时切换 SoC version 的用法，因此该差异在实际运行中不会触发。

## 7 最终结论

### 7.1 RtMacroValue 重构为 RtIniAttributes

原 `RtMacroValue` 结构体重命名为 `RtIniAttributes`，原有 20 个字段全部删除，替换为 4 个从 ini 读取的字段。原字段按以下方式处置（迁移到 DevProperties 16 个（其中 5 个从 RtIniAttributes 赋值，11 个由 `dev_info_reg.cc` 注册）+ 直接删除 4 个 = 20）：

| 序号 | 原字段 | 处理方式 | 目标位置 | 来源 | 说明 | 问题 |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | `maxAllocStreamNum` | **迁移到 DevProperties** | DevProperties（从 `RtIniAttributes.normalStreamNum` 赋值） | ini `normal_stream_num` | 最大可分配普通流数 | - |
| 2 | `rtsqDepth` | **迁移到 DevProperties** | DevProperties（新增字段，从 `RtIniAttributes.normalStreamDepth` 赋值） | ini `normal_stream_depth` | 硬件 RTSQ 最大 SQE 深度 | - |
| 3 | `maxTaskNumPerStream` | **迁移到 DevProperties** | DevProperties（从 `RtIniAttributes.normalStreamDepth` 计算） | ini `normal_stream_depth`（部分平台需减去 rtsqReservedTaskNum） | 每条普通流最大任务数，详见 3.2.2 节 | - |
| 4 | `maxTaskNumPerHugeStream` | **迁移到 DevProperties** | DevProperties（从 `RtIniAttributes.hugeStreamDepth` 赋值） | ini `huge_stream_depth` | 每条大流最大任务数 | - |
| 5 | `maxAllocHugeStreamNum` | **迁移到 DevProperties** | DevProperties（已存在，从 `RtIniAttributes.hugeStreamNum` 赋值） | ini `huge_stream_num` | `macroValue_` 赋值后无读取方，DevProperties 已有该字段 | - |
| 6 | `maxPersistTaskNum` | **迁移到 DevProperties** | DevProperties（新增字段） | `dev_info_reg.cc` 注册 | 所有平台模型下沉流均使用 | 需问曾哥该字段是否还有存在的必要 |
| 7 | `maxSupportTaskNum` | **迁移到 DevProperties** | DevProperties（新增字段） | `dev_info_reg.cc` 注册 | 4 个使用场景，各平台取值差异大 | - |
| 8 | `stubEventCount` | **迁移到 DevProperties** | DevProperties（新增字段） | `dev_info_reg.cc` 注册 | `aclrtGetEventAvailNum` 已对外开放，不能删除。各平台取值不同（512/1024/65536/131072） | - |
| 9 | `maxReportTimeoutCnt` | **迁移到 DevProperties** | DevProperties（新增字段） | `dev_info_reg.cc` 注册 | 与已有 `reportWaitTimeout` 概念不同 | - |
| 10 | `rtcqDepth` | **迁移到 DevProperties** | DevProperties（新增字段） | `dev_info_reg.cc` 注册 | 不能与已有 `cqeDepth` 合并 | - |
| 11 | `baseAicpuStreamId` | **迁移到 DevProperties** | DevProperties（新增字段） | `dev_info_reg.cc` 注册 | 910_B_93 根据驱动特性动态选择（2048/32768） | - |
| 12 | `expandStreamRsvTaskNum` | **迁移到 DevProperties** | DevProperties（新增字段） | `dev_info_reg.cc` 注册 | 仅 950 平台为 8，其余为 0 | - |
| 13 | `expandStreamSqDepthAdapt` | **迁移到 DevProperties** | DevProperties（新增字段） | `dev_info_reg.cc` 注册 | 仅 950 平台为 7，其余为 0 | - |
| 14 | `expandStreamAdditionalSqeNum` | **迁移到 DevProperties** | DevProperties（新增字段） | `dev_info_reg.cc` 注册 | 仅 950 平台为 8，其余为 0 | - |
| 15 | `rsvAicpuStreamNum` | **迁移到 DevProperties** | DevProperties（新增字段） | `dev_info_reg.cc` 注册 | 910_B_93 为 1024，影响 RT_MAX_STREAM_ID | - |
| 16 | `maxPhysicalStreamNum` | **迁移到 DevProperties** | DevProperties（新增字段） | `dev_info_reg.cc` 注册 | 最大物理流数，910_B_93 为 2038，其余等于 normalStreamNum | - |
| 17 | `maxSinkTaskNum` | **直接删除** | - | - | 不应拦截用户 task 总数，使用方改为超大值 | - |
| 18 | `pctraceFileLength` | **直接删除** | - | - | 老算子注册接口 funcMode 已废弃，整体删除 | - |
| 19 | `pctraceFileHead` | **直接删除** | - | - | 同上 | - |
| 20 | `maxModelNum` | **直接删除** | - | - | 同步删除 rtGetMaxModelNum 接口 | - |
| - | `rtsqReservedTaskNum` | **新增辅助字段** | DevProperties（新增字段） | `dev_info_reg.cc` 注册 | 仅场景二平台注册非零值（35），其余为 0 | - |

### 7.2 整体迁移方案

1. **RtMacroValue → RtIniAttributes**：将 `RtMacroValue` 重命名为 `RtIniAttributes`，原有 20 个字段全部删除，替换为 4 个从 ini 读取的字段（`normalStreamNum`、`normalStreamDepth`、`hugeStreamNum`、`hugeStreamDepth`，初始值均为 0），复用原有的 ini 读取方式。

2. **统一 ini 读取**：已实现统一的 `ini_parse_utils`（`inc/device/ini_parse_utils.h` + `core/src/device/ini_parse_utils.cc`），所有芯片平台复用 `ParseIniFile` 模式，通过 `PlatformInfoManager` → `GetPlatformRes("SoCInfo", "字段名", str)` 从 ini 文件读取调度规格填入 `RtIniAttributes`。当前 15/18 个平台已完成迁移（mc32dm11a / bs9sx1a / xpu 待适配）。

3. **DevProperties 赋值更新**：`RtIniAttributes` 读取完成后，将值赋值更新到 DevProperties 中对应的 5 个字段（`maxAllocStreamNum`、`maxTaskNumPerStream`、`rtsqDepth`、`maxAllocHugeStreamNum`、`maxTaskNumPerHugeStream`）。

4. **迁移字段注册**：另外 11 个仍有使用方的原字段迁移到 DevProperties 新增字段，由各平台 `dev_info_reg.cc` 注册。

5. **已完成工作**：5 个无人调用的芯片规格查询接口已在 commit `7f5acca1`（2026-01-04）中完成删除，涉及 18 个文件 729 行代码。

### 7.3 关键设计决策

| 决策项 | 结论 | 理由 |
| --- | --- | --- |
| RtMacroValue 处理方式 | 重命名为 RtIniAttributes，原有字段全部删除或迁移到 DevProperties，替换为 4 个 ini 字段（初始值为 0） | 原结构体 20 个字段职责混杂，复用读取方式，仅承载 ini 配置读取 |
| RtIniAttributes 字段设计 | normalStreamNum / normalStreamDepth / hugeStreamNum / hugeStreamDepth | 围绕流（stream）的两个维度（数量 + 深度）× 两种类型（普通流 + 大流）设计，覆盖核心调度规格 |
| DevProperties 更新方式 | 5 个字段从 RtIniAttributes 赋值，11 个字段由 dev_info_reg.cc 注册 | RtIniAttributes 负责 ini 读取，DevProperties 负责运行时使用，职责分离 |
| maxPersistTaskNum 归属 | 迁移到 DevProperties | 所有平台模型下沉流均使用，非 ini 配置项 |
| maxAllocHugeStreamNum 处理 | 迁移到 DevProperties（已有字段），从 RtIniAttributes.hugeStreamNum 赋值 | `macroValue_` 赋值后无读取方，DevProperties 已有该字段 |
| baseAicpuStreamId 处理 | 迁移到 DevProperties | 910_B_93 平台取值不同（2048/32768，根据驱动特性动态选择），不能改为常量 |
| 复用方案选择 | 复用 adc/610_lite 的 ParseIniFile | 已经过现网验证，代码模式成熟稳定 |
