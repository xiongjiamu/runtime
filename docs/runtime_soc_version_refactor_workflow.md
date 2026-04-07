# Runtime SocVersion 重构 Workflow

> 基于 [runtime_soc_version_refactor_design.md](runtime_soc_version_refactor_design.md) 拆分的实施工作流。
> 原则：**先删除废弃字段 → 再迁移字段到 DevProperties → 最后新增 RtIniAttributes**。
>
> **当前进度**：主体提交 `3f6b29d1`，后续修复 `ab1a7274`、`4f479d6a`、`acb659e7`。
> 15/18 平台已完成迁移，mc32dm11a / bs9sx1a / xpu 待适配。

---

## 阶段一：删除废弃字段和接口

> 目标：清理已废弃的 4 个字段及相关接口和代码，减少后续迁移的工作量。

### Step 1.1 删除 maxSinkTaskNum

- [x] `task_allocator.cc` 中 `AllocId()` 的下沉 task 数量上限判断改为 `UINT32_MAX`
- [x] 删除 `RtMacroValue.maxSinkTaskNum` 字段
- [x] 删除各平台 `dev_info_proc_func.cc` 中 `maxSinkTaskNum` 的赋值代码
- [x] 删除 `runtime.cc` 中 `MacroInit` 对 `maxSinkTaskNum` 的默认赋值

### Step 1.2 删除 pctraceFileLength / pctraceFileHead

- [x] 删除 `context.cc` 中 `ConfigPCTraceTask()` 函数
- [x] 删除 `context.cc` 中 offline pctrace 代码块
- [x] 删除 `RtMacroValue.pctraceFileLength` 和 `RtMacroValue.pctraceFileHead` 字段
- [x] 删除各平台 `dev_info_proc_func.cc` 中对这两个字段的赋值代码
- [x] 删除 `runtime.cc` 中 `MacroInit` 对这两个字段的默认赋值

### Step 1.3 删除 maxModelNum 及 rtGetMaxModelNum 接口

- [x] 删除 `ApiImpl::GetMaxModelNum()` 实现
- [x] 删除 `ApiDecorator::GetMaxModelNum()` 装饰器
- [x] 删除 `api_c.cc` 中 `rtGetMaxModelNum` C API 入口
- [x] 删除头文件中 `rtGetMaxModelNum` 声明
- [x] 清理 DevProperties 中 `resetMaxModelNum` 字段及相关常量
- [x] 清理各平台 `dev_info_reg.cc` 中 `resetMaxModelNum` 的注册代码
- [x] 删除 `RtMacroValue.maxModelNum` 字段
- [x] 删除各平台 `dev_info_proc_func.cc` 中 `maxModelNum` 的赋值代码
- [x] 删除相关 UT 用例

### Step 1.4 删除 5 个废弃接口（已完成）

- [x] 5 个接口已在 commit `7f5acca1`（2026-01-04）中完成删除
- [x] `rtGetAiCoreMemoryRates` / `rtSetAiCoreMemorySizes` / `rtGetMemoryConfig` / `rtGetAiCoreSpec` / `rtAiCoreMemorySizes`

---

## 阶段二：迁移字段到 DevProperties（由 dev_info_reg.cc 注册，11 个）

> 目标：将 11 个仍有使用方的字段从 RtMacroValue 迁移到 DevProperties，由各平台 `config/*/dev_info_reg.cc` 硬编码注册。
>
> **状态**：✅ 全部完成（15/18 平台已注册，mc32dm11a / bs9sx1a / xpu 待适配）

### Step 2.1 迁移 maxPersistTaskNum

- [x] 在 `device_properties.h` 中新增 `maxPersistTaskNum` 字段（L312）
- [x] 各平台 `dev_info_reg.cc` 注册对应值（DC: 32760, cloud: 60000, mini: 65535 等）
- [x] `stream.cc` 中 `IsPersistentTaskFull()` 改为从 DevProperties 读取
- [x] 删除 `RtMacroValue.maxPersistTaskNum` 字段及各平台赋值代码
- [x] 更新 UT
- [ ] ⚠️ mc32dm11a / bs9sx1a / xpu 待注册

### Step 2.2 迁移 maxSupportTaskNum

- [x] 在 `device_properties.h` 中新增 `maxSupportTaskNum` 字段（L313）
- [x] 各平台 `dev_info_reg.cc` 注册对应值
- [x] 4 个使用场景改为从 DevProperties 读取
- [x] 删除 `RtMacroValue.maxSupportTaskNum` 字段及各平台赋值代码
- [ ] ⚠️ mc32dm11a / bs9sx1a / xpu 待注册

### Step 2.3 迁移 stubEventCount

- [x] 在 `device_properties.h` 中新增 `stubEventCount` 字段（L314）
- [x] 各平台 `dev_info_reg.cc` 注册对应值（512/1024/65536/131072）
- [x] `ApiImpl::GetAvailEventNum()` 改为从 DevProperties 读取
- [x] 删除 `RtMacroValue.stubEventCount` 字段及各平台赋值代码
- [ ] ⚠️ mc32dm11a / bs9sx1a / xpu 待注册

### Step 2.4 迁移 maxReportTimeoutCnt

- [x] 在 `device_properties.h` 中新增 `maxReportTimeoutCnt` 字段（L315）
- [x] 各平台 `dev_info_reg.cc` 注册对应值（36/360/1）
- [x] `ReportTimeoutProc()` 改为从 DevProperties 读取
- [x] 删除 `RtMacroValue.maxReportTimeoutCnt` 字段及各平台赋值代码
- [ ] ⚠️ mc32dm11a / bs9sx1a / xpu 待注册

### Step 2.5 迁移 rtcqDepth

- [x] 在 `device_properties.h` 中新增 `rtcqDepth` 字段（L316）
- [x] 各平台 `dev_info_reg.cc` 注册对应值
- [x] `NpuDriver::NormalSqCqAllocate()` 改为从 DevProperties 读取
- [x] 删除 `RtMacroValue.rtcqDepth` 字段及各平台赋值代码
- [ ] ⚠️ mc32dm11a / bs9sx1a / xpu 待注册

### Step 2.6 迁移 baseAicpuStreamId

- [x] 在 `device_properties.h` 中新增 `baseAicpuStreamId` 字段（L317）
- [x] 各平台 `dev_info_reg.cc` 注册对应值（大部分: 1024, 910_B_93: 2048）
- [x] 910_B_93 平台动态逻辑迁移到 `config/910_B_93/dev_info_proc_func.cc` 的 `devPropsUpdateFunc`（`UpdateDevProps910B`）
- [x] 使用方改为从 DevProperties 读取
- [x] 删除 `RtMacroValue.baseAicpuStreamId` 字段及各平台赋值代码
- [ ] ⚠️ mc32dm11a / bs9sx1a / xpu 待注册

### Step 2.7-2.11 迁移 expandStreamRsvTaskNum / expandStreamSqDepthAdapt / expandStreamAdditionalSqeNum / rsvAicpuStreamNum / maxPhysicalStreamNum

- [x] 在 `device_properties.h` 中新增 5 个字段（L318-L322）
- [x] 各平台 `dev_info_reg.cc` 注册对应值
- [x] 使用方改为从 DevProperties 读取
- [x] 删除 `RtMacroValue` 中对应字段及各平台赋值代码
- [ ] ⚠️ mc32dm11a / bs9sx1a / xpu 待注册

---

## 阶段三：迁移字段到 DevProperties（值从 RtIniAttributes 赋值，5 个）

> 目标：将 5 个需要从 ini 读取的字段迁移到 DevProperties。
>
> **状态**：✅ 全部完成（15/18 平台已注册）

### Step 3.1 迁移 maxAllocStreamNum

- [x] 在 `device_properties.h` 中新增 `maxAllocStreamNum` 字段（L323）
- [x] 各平台 `dev_info_reg.cc` 注册当前硬编码值
- [x] 使用方改为从 DevProperties 读取
- [x] 删除 `RtMacroValue.maxAllocStreamNum` 字段及各平台赋值代码

### Step 3.2 迁移 rtsqDepth

- [x] 在 `device_properties.h` 中新增 `rtsqDepth` 字段（L324）
- [x] 各平台 `dev_info_reg.cc` 注册当前硬编码值
- [x] 同步新增 `rtsqReservedTaskNum` 辅助字段（L327），场景二平台（950/910_B_93/910_96/mc62cm12a）注册 35，其余注册 0
- [x] 使用方改为从 DevProperties 读取
- [x] 删除 `RtMacroValue.rtsqDepth` 字段及各平台赋值代码

### Step 3.3 迁移 maxTaskNumPerStream

- [x] 在 `device_properties.h` 中新增 `maxTaskNumPerStream` 字段（L325）
- [x] 各平台 `dev_info_reg.cc` 按三种场景注册：
  - 场景一（固定值）：mini=65500, tiny/mini_v3=2010, cloud/dc=2042, as31xm1=4058
  - 场景二（预计算）：950=2014, 910_B_93=2013, 910_96=2014, mc62cm12a=4054（rtsqDepth - 35）
  - 场景三（默认值）：adc=1018, 610_lite=1024
- [x] 使用方改为从 DevProperties 读取
- [x] 删除 `RtMacroValue.maxTaskNumPerStream` 字段及各平台赋值代码

### Step 3.4 迁移 maxAllocHugeStreamNum（DevProperties 已有该字段）

- [x] DevProperties 已有 `maxAllocHugeStreamNum` 字段，无需新增
- [x] 各平台 `dev_info_reg.cc` 已注册
- [x] 删除 `RtMacroValue.maxAllocHugeStreamNum` 字段及各平台赋值代码

### Step 3.5 迁移 maxTaskNumPerHugeStream

- [x] 在 `device_properties.h` 中新增 `maxTaskNumPerHugeStream` 字段（L326）
- [x] 各平台 `dev_info_reg.cc` 注册当前硬编码值（大部分: 0, 610_lite: 8192）
- [x] 使用方改为从 DevProperties 读取
- [x] 删除 `RtMacroValue.maxTaskNumPerHugeStream` 字段及各平台赋值代码

---

## 阶段四：新增 RtIniAttributes 并接入 ini 读取

> 目标：将 RtMacroValue 重命名为 RtIniAttributes，替换为 4 个 ini 读取字段，实现从 ini 读取后比对更新 DevProperties。
>
> **状态**：✅ 核心逻辑已完成

### Step 4.1 重命名 RtMacroValue 为 RtIniAttributes

- [x] RtMacroValue 中原有字段已全部删除/迁移
- [x] 在 `inc/device/dev_info.h` 中将 `RtMacroValue` 重命名为 `RtIniAttributes`
- [x] 新增 4 个字段（初始值均为 0U）：
  - `uint32_t normalStreamNum = 0U;`
  - `uint32_t normalStreamDepth = 0U;`
  - `uint32_t hugeStreamNum = 0U;`
  - `uint32_t hugeStreamDepth = 0U;`
- [x] 更新 `Runtime` 类中成员变量名 `macroValue_` → 已删除（`iniAttrs` 改为 `UpdateDevProperties` 中的局部变量）

### Step 4.2 实现 ParseIniFile 统一读取

- [x] 新建 `inc/device/ini_parse_utils.h`（头文件）
- [x] 新建 `core/src/device/ini_parse_utils.cc`（实现）
- [x] 实现 `ReadIniUint32()` — 统一的 uint32 读取函数（使用 `stoull` 防止 32 位平台溢出检测失效，含 UINT32_MAX 溢出检查）
- [x] 实现 `InitStreamInfo()` — 读取 4 个 ini 字段到 RtIniAttributes
- [x] 实现 `ParseIniFile(const std::string& socVersion, RtIniAttributes& iniAttrs)` — 入参从 `rtSocType_t` 改为 `socVersion` 字符串，通过 PlatformInfoManager 获取平台信息后调用 InitStreamInfo
- [x] ini 字段不存在或解析失败时，RtIniAttributes 中对应字段保持 0

### Step 4.3 实现比对更新逻辑

- [x] 实现 `CompareAndUpdate()`（`core/src/runtime.cc:255-269`）：
  - RtIniAttributes 值为 0 → 不更新，保留 DevProperties 原值（打 INFO 日志）
  - RtIniAttributes 值非 0 且与 DevProperties 值一致 → 无需更新（打 INFO 日志）
  - RtIniAttributes 值非 0 但与 DevProperties 值不一致 → 打 **WARNING** 日志，以 ini 值为准更新
- [x] 实现 `UpdateDevPropertiesFromIniAttrs()`（`core/src/runtime.cc:271-300`）：
  - [x] `maxAllocStreamNum` ← `normalStreamNum`
  - [x] `rtsqDepth` ← `normalStreamDepth`
  - [x] `maxTaskNumPerStream` ← `normalStreamDepth`（场景二先计算 `normalStreamDepth - rtsqReservedTaskNum`，含下溢防护：`normalStreamDepth <= rtsqReservedTaskNum` 时跳过更新）
  - [x] `maxAllocHugeStreamNum` ← `hugeStreamNum`
  - [x] `maxTaskNumPerHugeStream` ← `hugeStreamDepth`
- [x] 通过 `SET_DEV_PROPERTIES` 写回 `DevInfoManage`

### Step 4.4 各芯片 ini 文件配置确认

- [x] 确认各芯片 `Ascendxxx.ini` 的 `[SoCInfo]` 段中已配置 4 个字段
- [x] 610_lite 已有 `normal_stream_num` / `huge_stream_num` / `huge_stream_depth`，已补充 `normal_stream_depth`
- [x] 其余平台均已补充全部 4 个字段

### Step 4.5 删除 MacroInit 基础设施

- [x] 删除 11 个平台的旧 `core/platform/*/dev_info_proc_func.cc`（610_lite, 910_96, 910_B_93, 950, adc, as31xm1, cloud, dc, mini, mini_v3, tiny）
- [x] 将 `MACRO_VALUE_INIT_FUNC` 替换为 `DEV_PROPS_UPDATE_FUNC`
- [x] 将 `DevDynInfoProcFunc.macroInitFunc` 替换为 `DevDynInfoProcFunc.devPropsUpdateFunc`
- [x] 新建 `config/910_B_93/dev_info_proc_func.cc`（使用 `devPropsUpdateFunc` = `UpdateDevProps910B`）
- [x] 清理 `runtime.cc` 中 `MacroInit()` 函数，替换为 `UpdateDevProperties(chipType, socVersion)`（L302-L342），`iniAttrs` 为局部变量，`ParseIniFile` 入参从 `rtSocType_t` 改为 `socVersion` 字符串
- [ ] ⚠️ `config/mc32dm11a/dev_info_proc_func.cc` 仍使用旧 `macroInitFunc` 模式，待迁移或删除

---

## 阶段五：缓存同步与其他工作项

### Step 5.0 UpdateDevProperties 后同步刷新缓存副本

- [x] `UpdateDevProperties()` 末尾刷新 `propertiesMap_[chipType]` 和 `curChipProperties_`（`runtime.cc:321-324`）
- [x] `NpuDriver` 新增 `RefreshDevProperties()` 方法，在 `UpdateDevProperties()` 中调用（`runtime.cc:327-330`），仅在 `NpuDriver` 已构造时刷新
- [x] 遍历已创建的 `RawDevice` 对象，仅刷新 `chipType` 匹配的 device 缓存（`runtime.cc:333-341`）

### Step 5.1 cce_file 目录名修改

- [ ] `src/runtime/feature/cce_file/ascend950/` 重命名为 `dav_3510/`
- [ ] `CMakeLists.txt` 中安装路径 `lib/ascend950` → `lib/dav_3510`
- [ ] Runtime 加载逻辑更新路径

### Step 5.2 验证与回归

- [x] 本地构建通过（`bash build.sh` 编译链接无错误）
- [x] 各平台 UT 通过（涉及 macro_value 相关用例已适配 DevProperties 查询方式）
- [x] INI 覆盖场景验证
- [ ] 确认比对更新无异常 WARNING 日志（ini 值与硬编码值一致）

---

## 遗留工作

| 项目 | 说明 | 优先级 |
|------|------|--------|
| mc32dm11a 适配 | `dev_info_reg.cc` 需添加 16 个迁移字段；`dev_info_proc_func.cc` 需从 `macroInitFunc` 迁移到 `devPropsUpdateFunc` 或删除 | 高 |
| bs9sx1a 适配 | `dev_info_reg.cc` 需添加 16 个迁移字段 | 中 |
| xpu 适配 | `dev_info_reg.cc` 需添加 16 个迁移字段 | 中 |
| cce_file 目录名修改 | `ascend950` → `dav_3510` | 低 |
