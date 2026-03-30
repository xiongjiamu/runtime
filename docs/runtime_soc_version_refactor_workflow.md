# Runtime SocVersion 重构 Workflow

> 基于 [runtime_soc_version_refactor_design.md](runtime_soc_version_refactor_design.md) 拆分的实施工作流。
> 原则：**先删除废弃字段 → 再迁移字段到 DevProperties → 最后新增 RtIniAttributes**。

---

## 阶段一：删除废弃字段和接口

> 目标：清理已废弃的 4 个字段及相关接口和代码，减少后续迁移的工作量。

### Step 1.1 删除 maxSinkTaskNum

- [ ] `task_allocator.cc` 中 `AllocId()` 的下沉 task 数量上限判断改为 `UINT32_MAX`
- [ ] 删除 `RtMacroValue.maxSinkTaskNum` 字段
- [ ] 删除各平台 `dev_info_proc_func.cc` 中 `maxSinkTaskNum` 的赋值代码（12 个平台）
- [ ] 删除 `runtime.cc` 中 `MacroInit` 对 `maxSinkTaskNum` 的默认赋值

### Step 1.2 删除 pctraceFileLength / pctraceFileHead

- [ ] 删除 `context.cc` 中 `ConfigPCTraceTask()` 函数
- [ ] 删除 `context.cc` 中 offline pctrace 代码块（`if (device_->Driver_()->GetRunMode() == RT_RUN_MODE_OFFLINE)` 分支）
- [ ] 删除 `RtMacroValue.pctraceFileLength` 和 `RtMacroValue.pctraceFileHead` 字段
- [ ] 删除各平台 `dev_info_proc_func.cc` 中对这两个字段的赋值代码
- [ ] 删除 `runtime.cc` 中 `MacroInit` 对这两个字段的默认赋值

### Step 1.3 删除 maxModelNum 及 rtGetMaxModelNum 接口

- [ ] 删除 `ApiImpl::GetMaxModelNum()` 实现（`api_impl.cc`）
- [ ] 删除 `ApiDecorator::GetMaxModelNum()` 装饰器（`api_decorator.cc` / `.hpp`）
- [ ] 删除 `api_c.cc` 中 `rtGetMaxModelNum` C API 入口
- [ ] 删除 `pkg_inc/runtime/runtime/` 和 `src/inc/runtime/` 中 `rtGetMaxModelNum` 声明
- [ ] 清理 DevProperties 中 `resetMaxModelNum` 字段声明（`device_properties.h`）
- [ ] 清理 `NUM_RESET_WITH_FIXED_VALUE` / `NUM_RESET_WITH_DRIVER` 常量（`device_properties.h`）
- [ ] 清理 15 个平台 `dev_info_reg.cc` 中 `resetMaxModelNum` 的注册代码
- [ ] 删除 `RtMacroValue.maxModelNum` 字段
- [ ] 删除各平台 `dev_info_proc_func.cc` 中 `maxModelNum` 的赋值代码
- [ ] 删除相关 UT 用例

### Step 1.4 删除 5 个废弃接口（已完成）

- [x] 5 个接口已在 commit `7f5acca1`（2026-01-04）中完成删除
- [x] `rtGetAiCoreMemoryRates` / `rtSetAiCoreMemorySizes` / `rtGetMemoryConfig` / `rtGetAiCoreSpec` / `rtAiCoreMemorySizes`

---

## 阶段二：迁移字段到 DevProperties（由 dev_info_reg.cc 注册，11 个）

> 目标：将 11 个仍有使用方的字段从 RtMacroValue 迁移到 DevProperties，由各平台 `dev_info_reg.cc` 硬编码注册。每个字段独立提交，逐步减少 `macroValue_` 的使用。

### Step 2.1 迁移 maxPersistTaskNum

- [ ] 在 `device_properties.h` 中新增 `maxPersistTaskNum` 字段
- [ ] 各平台 `dev_info_reg.cc` 注册对应值（DC: 32760, cloud: 60000, mini: 65535 等）
- [ ] `stream.cc` 中 `IsPersistentTaskFull()` 改为从 DevProperties 读取
- [ ] 删除 `RtMacroValue.maxPersistTaskNum` 字段及各平台赋值代码
- [ ] 更新 UT

### Step 2.2 迁移 maxSupportTaskNum

- [ ] 在 `device_properties.h` 中新增 `maxSupportTaskNum` 字段
- [ ] 各平台 `dev_info_reg.cc` 注册对应值
- [ ] 4 个使用场景改为从 DevProperties 读取：
  - [ ] `TaskAllocator::AllocId()` —— 单算子 task 分配上限
  - [ ] `TaskFactory::Init()` —— TaskAllocator 初始化
  - [ ] `UbArgLoader::Init()` —— BufferAllocator 初始化
  - [ ] `UmaArgLoader::Init()` —— BufferAllocator/H2DCopyMgr 初始化
- [ ] 删除 `RtMacroValue.maxSupportTaskNum` 字段及各平台赋值代码

### Step 2.3 迁移 stubEventCount

- [ ] 在 `device_properties.h` 中新增 `stubEventCount` 字段
- [ ] 各平台 `dev_info_reg.cc` 注册对应值（512/1024/65536/131072）
- [ ] `ApiImpl::GetAvailEventNum()` 改为从 DevProperties 读取
- [ ] 删除 `RtMacroValue.stubEventCount` 字段及各平台赋值代码

### Step 2.4 迁移 maxReportTimeoutCnt

- [ ] 在 `device_properties.h` 中新增 `maxReportTimeoutCnt` 字段（注意不可与已有 `reportWaitTimeout` 合并）
- [ ] 各平台 `dev_info_reg.cc` 注册对应值（36/360/1）
- [ ] `ReportTimeoutProc()` 和 `Engine::ReportTimeoutProc()` 改为从 DevProperties 读取
- [ ] 删除 `RtMacroValue.maxReportTimeoutCnt` 字段及各平台赋值代码

### Step 2.5 迁移 rtcqDepth

- [ ] 在 `device_properties.h` 中新增 `rtcqDepth` 字段（不可与已有 `cqeDepth` 合并）
- [ ] 各平台 `dev_info_reg.cc` 注册对应值（950: 2049, 910_96: rtsqDepth, mc62cm12a: 1024, 其余: 0）
- [ ] `NpuDriver::NormalSqCqAllocate()` 改为从 DevProperties 读取
- [ ] 删除 `RtMacroValue.rtcqDepth` 字段及各平台赋值代码

### Step 2.6 迁移 baseAicpuStreamId

- [ ] 在 `device_properties.h` 中新增 `baseAicpuStreamId` 字段
- [ ] 各平台 `dev_info_reg.cc` 注册对应值（大部分: 1024, 910_B_93: 2048/32768）
- [ ] 910_B_93 平台根据驱动特性 `FEATURE_TRSDRV_SQ_SUPPORT_DYNAMIC_BIND` 动态设置的逻辑迁移到 `dev_info_reg.cc`
- [ ] `Runtime::AllocAiCpuStreamId()` / `FreeAiCpuStreamId()` 改为从 DevProperties 读取
- [ ] 删除 `RtMacroValue.baseAicpuStreamId` 字段及各平台赋值代码

### Step 2.7 迁移 expandStreamRsvTaskNum

- [ ] 在 `device_properties.h` 中新增 `expandStreamRsvTaskNum` 字段
- [ ] 各平台 `dev_info_reg.cc` 注册（950: 8, 其余: 0）
- [ ] 使用方改为从 DevProperties 读取（`aix_c.cc` / `context.cc` / `stream.cc`）
- [ ] 删除 `RtMacroValue.expandStreamRsvTaskNum` 字段及各平台赋值代码

### Step 2.8 迁移 expandStreamSqDepthAdapt

- [ ] 在 `device_properties.h` 中新增 `expandStreamSqDepthAdapt` 字段
- [ ] 各平台 `dev_info_reg.cc` 注册（950: 7, 其余: 0）
- [ ] `Stream::AllocSoftwareSqAddr()` 改为从 DevProperties 读取
- [ ] 删除 `RtMacroValue.expandStreamSqDepthAdapt` 字段及各平台赋值代码

### Step 2.9 迁移 expandStreamAdditionalSqeNum

- [ ] 在 `device_properties.h` 中新增 `expandStreamAdditionalSqeNum` 字段
- [ ] 各平台 `dev_info_reg.cc` 注册（950: 8, 其余: 0）
- [ ] `CaptureModel::AllocSqAddr()` 改为从 DevProperties 读取
- [ ] 删除 `RtMacroValue.expandStreamAdditionalSqeNum` 字段及各平台赋值代码

### Step 2.10 迁移 rsvAicpuStreamNum

- [ ] 在 `device_properties.h` 中新增 `rsvAicpuStreamNum` 字段
- [ ] 各平台 `dev_info_reg.cc` 注册（910_B_93: 1024, 其余: 0）
- [ ] `GetRuntimeStreamNum()` 改为从 DevProperties 读取
- [ ] 删除 `RtMacroValue.rsvAicpuStreamNum` 字段及各平台赋值代码

### Step 2.11 迁移 maxPhysicalStreamNum

- [ ] 在 `device_properties.h` 中新增 `maxPhysicalStreamNum` 字段
- [ ] 各平台 `dev_info_reg.cc` 注册（910_B_93: 2038, 其余等于 maxAllocStreamNum）
- [ ] `ApiImpl::GetMaxStreamAndTask()` 改为从 DevProperties 读取
- [ ] 删除 `RtMacroValue.maxPhysicalStreamNum` 字段及各平台赋值代码

---

## 阶段三：迁移字段到 DevProperties（值从 RtIniAttributes 赋值，5 个）

> 目标：将 5 个需要从 ini 读取的字段迁移到 DevProperties。此阶段先在 DevProperties 中新增字段并由 `dev_info_reg.cc` 注册原硬编码值，使用方改为从 DevProperties 读取，从 RtMacroValue 中删除对应字段。RtIniAttributes 赋值逻辑在阶段四统一实现。

### Step 3.1 迁移 maxAllocStreamNum

- [ ] 在 `device_properties.h` 中新增 `maxAllocStreamNum` 字段
- [ ] 各平台 `dev_info_reg.cc` 注册当前硬编码值
- [ ] 使用方改为从 DevProperties 读取：
  - [ ] `ApiImpl::GetMaxStreamAndTask()` / `ApiImpl::GetAvailStreamNum()`
  - [ ] `RawDevice::AllocSqIdMemAddr()`
  - [ ] `GetRuntimeStreamNum()`
- [ ] 删除 `RtMacroValue.maxAllocStreamNum` 字段及各平台赋值代码

### Step 3.2 迁移 rtsqDepth

- [ ] 在 `device_properties.h` 中新增 `rtsqDepth` 字段（不可与已有 `sqeDepth` 合并）
- [ ] 各平台 `dev_info_reg.cc` 注册当前硬编码值
- [ ] 9 条使用链路改为从 DevProperties 读取（Stream 初始化、NormalSqCqAllocate、DQS 初始化、AdjustRecycleTaskID、GetSqPosAddr、DavidArgManage、AllocMemForSqVirtualArr、UpdateTaskIdFlip、starsPendingMax 计算）
- [ ] 同步新增 `rtsqReservedTaskNum` 辅助字段到 DevProperties，场景二平台（950/910_B_93/910_96/mc62cm12a）注册 35，其余注册 0
- [ ] 删除 `RtMacroValue.rtsqDepth` 字段及各平台赋值代码

### Step 3.3 迁移 maxTaskNumPerStream

- [ ] 在 `device_properties.h` 中新增 `maxTaskNumPerStream` 字段
- [ ] 各平台 `dev_info_reg.cc` 按三种场景注册：
  - 场景一（固定值）：mini=65500, tiny/mini_v3=2010, cloud/dc=2042, as31xm1=4058
  - 场景二（计算）：950/910_B_93/910_96/mc62cm12a 注册 0（由 rtsqDepth - rtsqReservedTaskNum 计算）
  - 场景三（默认值）：adc=1018, 610_lite=1024
- [ ] `ApiImpl::GetMaxStreamAndTask()` 改为从 DevProperties 读取
- [ ] 删除 `RtMacroValue.maxTaskNumPerStream` 字段及各平台赋值代码

### Step 3.4 迁移 maxAllocHugeStreamNum（DevProperties 已有该字段）

- [ ] DevProperties 已有 `maxAllocHugeStreamNum` 字段，无需新增
- [ ] 确认各平台 `dev_info_reg.cc` 已注册（当前已有注册代码）
- [ ] 删除 `RtMacroValue.maxAllocHugeStreamNum` 字段及各平台赋值代码（`macroValue_` 赋值后无读取方）

### Step 3.5 迁移 maxTaskNumPerHugeStream

- [ ] 在 `device_properties.h` 中新增 `maxTaskNumPerHugeStream` 字段
- [ ] 各平台 `dev_info_reg.cc` 注册当前硬编码值（大部分: 0, 610_lite: 8192）
- [ ] 使用方改为从 DevProperties 读取（Stream::Setup、Stream::GetFinishedTaskIdBySqHead、StarsAddTaskToStream、Engine::SendTask、ApiImpl::GetMaxStreamAndTask）
- [ ] 删除 `RtMacroValue.maxTaskNumPerHugeStream` 字段及各平台赋值代码

---

## 阶段四：新增 RtIniAttributes 并接入 ini 读取

> 目标：将 RtMacroValue 重命名为 RtIniAttributes，替换为 4 个 ini 读取字段，实现从 ini 读取后比对更新 DevProperties。

### Step 4.1 重命名 RtMacroValue 为 RtIniAttributes

- [ ] 此时 RtMacroValue 中应已无任何字段（阶段一至三已全部删除）
- [ ] 在 `dev_info.h` 中将 `RtMacroValue` 重命名为 `RtIniAttributes`
- [ ] 新增 4 个字段（初始值均为 0）：
  - `uint32_t normalStreamNum;`（ini `normal_stream_num`）
  - `uint32_t normalStreamDepth;`（ini `normal_stream_depth`）
  - `uint32_t hugeStreamNum;`（ini `huge_stream_num`）
  - `uint32_t hugeStreamDepth;`（ini `huge_stream_depth`）
- [ ] 更新 `Runtime` 类中成员变量名 `macroValue_` → `iniAttrs_`

### Step 4.2 实现 ParseIniFile 统一读取

- [ ] 复用 adc/610_lite 已有的 `ParseIniFile` 模式
- [ ] 所有 12 个平台统一通过 `PlatformInfoManager` → `GetPlatformRes("SoCInfo", ...)` 读取 4 个 ini 字段
- [ ] ini 字段不存在或解析失败时，`RtIniAttributes` 中对应字段保持 0

### Step 4.3 实现比对更新逻辑

- [ ] 实现 `CompareAndUpdate()` 函数：
  - `RtIniAttributes` 值为 0 → 不更新，保留 DevProperties 原值
  - `RtIniAttributes` 值非 0 且与 DevProperties 值一致 → 无需更新
  - `RtIniAttributes` 值非 0 但与 DevProperties 值不一致 → 打印 Error 日志（含两者的值），以 ini 值为准更新
- [ ] 比对更新完成后，通过 `SET_DEV_PROPERTIES` 将更新后的 props 写回 `DevInfoManage`
- [ ] 对 5 个字段执行比对更新：
  - [ ] `maxAllocStreamNum` ← `normalStreamNum`
  - [ ] `rtsqDepth` ← `normalStreamDepth`
  - [ ] `maxTaskNumPerStream` ← `normalStreamDepth`（场景二需先计算 `normalStreamDepth - rtsqReservedTaskNum`）
  - [ ] `maxAllocHugeStreamNum` ← `hugeStreamNum`
  - [ ] `maxTaskNumPerHugeStream` ← `hugeStreamDepth`

### Step 4.4 各芯片 ini 文件配置确认

- [ ] 确认各芯片 `Ascendxxx.ini` 的 `[SoCInfo]` 段中已配置以下字段，且值与原硬编码一致：
  - `normal_stream_num`
  - `normal_stream_depth`
  - `huge_stream_num`
  - `huge_stream_depth`
- [ ] 610_lite 已有 `normal_stream_num` / `huge_stream_num` / `huge_stream_depth`，需补充 `normal_stream_depth`
- [ ] 其余平台均需补充全部 4 个字段

### Step 4.5 删除 MacroInit 基础设施

- [ ] 删除所有 12 个平台 `dev_info_proc_func.cc` 中的 MacroInit 硬编码函数
- [ ] 删除 `DevDynInfoProcFunc` 结构体
- [ ] 删除 `MACRO_VALUE_INIT_FUNC` 类型定义
- [ ] 清理 `runtime.cc` 中 `MacroInit()` 函数及调用链

---

## 阶段五：其他工作项

### Step 5.1 cce_file 目录名修改

- [ ] `src/runtime/feature/cce_file/ascend950/` 重命名为 `dav_3510/`
- [ ] `CMakeLists.txt` 中安装路径 `lib/ascend950` → `lib/dav_3510`
- [ ] Runtime 加载逻辑更新路径

### Step 5.2 验证与回归

- [ ] 全量 UT 通过
- [ ] 各平台集成测试通过
- [ ] 确认比对更新无 Error 日志（ini 值与硬编码值一致）
- [ ] 验证通过后，可去掉比对逻辑改为直接赋值（后续 MR）
