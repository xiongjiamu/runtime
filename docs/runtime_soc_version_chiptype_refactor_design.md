# Runtime SoC Version / ChipType 重构优化二设计

## 1. 背景

当前 Runtime 中 `chipType` 的来源仍然存在两套：

1. Runtime 初始化阶段，优先通过 `halGetSocVersion` 获取 `socVersion`，再通过各平台 `dev_info_reg.cc` 中 `BATCH_REGISTER_DEV_INFO` 注册的全局表反查 `chipType`。
2. `rtSetSocVersion` 阶段，通过各平台 `dev_info_reg.cc` 中 `BATCH_REGISTER_SOC_INFO` 注册的全局表反查 `chipType`。

这套方案的问题是：

- `socVersion -> chipType` 映射分散在各平台静态全局数组中，新增/修改产品形态时需要同时改代码和配置。
- Runtime 已经引入了基于 ini 的平台配置读取能力，但 `chipType` 还没有归一到 ini。
- `DEV_INFO` 和 `SOC_INFO` 两套表逻辑重复，维护成本高。
- `GetSocVersionByHardwareVer` 中仍保留了部分 `910C` 及之后芯片的分支，和新规则不一致。

本次重构的目标是：把“根据全局变量表获取 `chipType`”的路径干掉，改为从 ini 文件读取 `chipType`；同时清理不再需要的平台注册全局变量。

## 2. 设计目标

### 2.1 目标

- 将 `rtSetSocVersion` 中 `socVersion -> chipType` 的来源改为 ini。
- 将 Runtime 初始化中“`halGetSocVersion` 成功后的 `socVersion -> chipType`”来源改为 ini。
- 删除各平台中用于 `BATCH_REGISTER_DEV_INFO`、`BATCH_REGISTER_SOC_INFO` 的全局 `rtSocInfo_t` 数组及其注册代码。
- 对 `910C` 之前芯片，保留 `hardwareVersion -> chipType_` 的现有能力。
- 收敛 `GetSocVersionByHardwareVer`，只保留 `910C` 之前芯片需要的分支。
- 为所有 ini 文件补齐 `[version]` 段的 `Chip_type` 字段，并保证取值正确。

### 2.2 非目标

- 不调整 `REGISTER_PLATFORM_LIB_INFO`、`REGISTER_CHIP_FEATURE_SET`、`REGISTER_DEV_PROPERTIES` 等其他平台注册机制。
- 不改变 `Arch_type`、`NpuArch` 的既有语义。
- 不在本次重构中顺带修改芯片能力、属性、平台 so 名称等逻辑。

## 3. 现状分析

### 3.1 Runtime 初始化现状

当前主流程位于 `src/runtime/core/src/runtime.cc` 中的 `Runtime::InitSocVersionAndChipType`：

1. 调用 `halGetSocVersion(deviceId, socVersion, SOC_VERSION_LEN)`。
2. 若成功，则调用 `DevInfoManage::GetDevInfo(socVersion, info)`。
3. `GetDevInfo` 从各平台 `BATCH_REGISTER_DEV_INFO` 注册的全局表中查到 `chipType`。
4. 若 `halGetSocVersion` 不支持或查表失败，则退回 `halGetDeviceInfo(..., INFO_TYPE_VERSION, &hardwareVersion)`。
5. 通过 `PLAT_GET_CHIP(hardwareVersion)` 得到 `chipType_`。
6. 再通过 `GetSocVersionByHardwareVer` 反推 `socVersion_`。

这里的问题是：步骤 2/3 仍然依赖平台注册的全局静态表。

### 3.2 `rtSetSocVersion` 现状

当前流程位于 `src/runtime/api/api_c_soc.cc`：

1. `rtSetSocVersion(ver)` 调用 `GetSocInfoFromRuntimeByName(ver, socInfo)`。
2. `GetSocInfoFromRuntimeByName` 内部调用 `DevInfoManage::GetSocInfo`。
3. `GetSocInfo` 从各平台 `BATCH_REGISTER_SOC_INFO` 注册的全局表中查到 `chipType`。
4. 再将 `chipType` 写入 `GlobalContainer`，并调用 `Runtime::UpdateDevProperties`。

这里的问题同样是：`socVersion -> chipType` 依赖平台注册全局表，而不是平台配置。

### 3.3 `Arch_type` 不是 `chipType`

当前 ini 中的 `Arch_type` 不能直接等价为 `chipType`。

- `Arch_type` 与 `chipType` 在平台代码中是两个独立字段。
- 例如 `Ascend910_9362.ini` 中 `Arch_type=4`，但 Runtime 中对应的 `chipType` 是 `CHIP_910_B_93=5`。

因此本次重构必须在 ini 的 `[version]` 段新增独立的 `Chip_type` 字段来表示 `chipType`，不能复用 `Arch_type`。

## 4. 重构原则

### 4.1 单一数据源

对“通过 `socVersion` 反查 `chipType`”这类场景，统一以 ini 的 `[version]` 段中的 `Chip_type` 为准。

### 4.2 910C 前后分流

- `910C` 及之后芯片：通过 `halGetSocVersion` 获取 `socVersion`，再从 ini 获取 `chipType`。
- `910C` 之前芯片：通过 `halGetDeviceInfo(... INFO_TYPE_VERSION ...)` 获取 `hardwareVersion`，由 `hardwareVersion` 直接得到 `chipType_`；`socVersion_` 的反推仍由 `GetSocVersionByHardwareVer` 负责。

### 4.3 配置优先，代码瘦身

`socVersion -> chipType` 映射迁移到 ini 后，`DevInfoManage` 中与 `socInfo/devInfo` 相关的注册、存储、查询逻辑应整体删除，避免代码残留两套来源。

## 5. 总体方案

## 5.1 新增统一的平台读取接口

建议在 `src/runtime/core/src/common/soc_info.h/.cc` 中新增统一接口：

```cpp
rtError_t GetChipTypeFromPlatform(const char_t * const socName, rtChipType_t &chipType);
rtError_t GetChipTypeFromPlatform(const std::string &socName, rtChipType_t &chipType);
```

接口行为：

1. 调用 `PlatformManagerV2::Instance().GetSocSpec(socName, "version", "Chip_type", value)` 读取 ini 中 `[version]` 段的配置。
2. 将读取结果解析为十进制整数。
3. 校验取值范围必须在 `[CHIP_BEGIN, CHIP_END)`。
4. 解析失败、字段缺失、越界时返回错误。

建议：

- ini 新增字段统一放在 `[version]` 段，字段名按本次需求统一为 `Chip_type`，例如 `Chip_type=5`。
- Runtime 侧语义仍然使用 `chipType`，但配置落盘字段统一使用 `Chip_type`。
- ini 中不允许出现 `chipType` 这种拼写，平台侧结构化解析也不再为 ini 配置兼容该拼写。

## 5.2 Runtime 初始化改造

### 5.2.1 新流程

`Runtime::InitSocVersionAndChipType` 调整后建议如下：

1. 先调用 `halGetSocVersion`。
2. 如果 `halGetSocVersion` 成功且返回非空：
   - 直接记录 `socVersion_`；
   - 通过 `GetChipTypeFromPlatform(socVersion_, chipType_)` 获取 `chipType_`；
   - 初始化结束，不再访问 `DevInfoManage::GetDevInfo`。
3. 如果 `halGetSocVersion` 不支持或返回空：
   - 调用 `halGetDeviceInfo(... INFO_TYPE_VERSION ...)` 获取 `hardwareVersion`；
   - 通过 `PLAT_GET_CHIP(hardwareVersion)` 直接得到 `chipType_`；
   - 继续进入 `GetSocVersionByHardwareVer` 补齐 `socVersion_`。
   - 该 fallback 路径的设计覆盖范围仅限 legacy 芯片，不覆盖 `910C` 及之后芯片。

### 5.2.2 910C 及之后芯片集合

按本次需求，以下芯片视为 `910C` 及之后芯片：

- `CHIP_910_B_93`
- `CHIP_DAVID`
- `CHIP_CLOUD_V5`
- `CHIP_MC62CM12A`
- `CHIP_MC32DM11A`

设计约束：

- `910C` 及之后芯片通过 `halGetSocVersion` 获取 `socVersion`，并通过 ini 获取 `chipType`。
- `MC62/MC32` 等 `910C` 及之后芯片依赖 `halGetSocVersion` 成功返回有效 `socVersion`，不属于 fallback 路径的设计覆盖范围。
- `910C` 及之后芯片使用的 ini 可来自当前仓，也可来自 `modext` 仓；只要 `halGetSocVersion` 成功返回，后续统一通过平台配置读取 `Chip_type`。
- `halGetSocVersion` 不支持或返回空后的分支默认视为 legacy 路径，不再额外增加一层“是否属于 `910C` 及之后芯片”的运行时判断。

## 5.3 `GetSocVersionByHardwareVer` 收敛

本函数的定位调整为：

- 仅服务 `910C` 之前芯片；
- 仅负责 `hardwareVersion -> socVersion_`；
- 不再承担 `910C` 及之后产品形态的 SoC 推断。

### 5.3.1 需要删除的 `910C` 及之后芯片分支

当前 `GetSocVersionByHardwareVer` 中，按你给定的 `910C` 及之后芯片集合，实际涉及的 `910C` 及之后芯片分支有：

- `CHIP_910_B_93`
- `CHIP_MC62CM12A`
- `CHIP_MC32DM11A`

其中：

- `CHIP_DAVID`
- `CHIP_CLOUD_V5`

当前不在这个 `switch` 中，因此无需在该函数里额外删除分支。

### 5.3.2 保留的 legacy 分支

该函数应只保留 `910C` 之前的有效 legacy 路径，例如：

- `CHIP_CLOUD`
- `CHIP_DC`
- `CHIP_MINI_V3`
- `CHIP_ASCEND_031`
- `CHIP_ADC`
- `CHIP_AS31XM1`
- `CHIP_610LITE`
- `CHIP_X90`
- `CHIP_9030`

说明：

- `chipType_` 仍由 `hardwareVersion` 直接得到；
- 本函数只需要把 `socVersion_` 补齐；
- 不应再在此函数里为 `910C` 及之后芯片硬编码 `socVersion_`。
- `CHIP_MINI -> Ascend310` 属于废弃形态，本次要求在代码中删除对应 legacy 分支，不再保留。

## 5.4 `rtSetSocVersion` 改造

新流程建议如下：

1. 参数判空校验保持不变。
2. 用 `GetChipTypeFromPlatform(ver, chipType)` 替换 `GetSocInfoFromRuntimeByName(ver, socInfo)`。
3. 如果 ini 中找不到 `socVersion` 对应的 `chipType`，直接返回 `RT_ERROR_INVALID_VALUE`。
4. 保持现有 `hardwareSocVersion` 一致性校验逻辑不变。
5. 成功后：
   - `GlobalContainer::SetRtChipType(chipType)`
   - `GlobalContainer::SetUserSocVersion(ver)`
   - `GlobalContainer::SetSocVersion(ver)`
   - `Runtime::UpdateDevProperties(chipType, ver)`

改造后，`rtSetSocVersion` 不再依赖 `SOC_INFO` 注册表。

## 5.5 DevInfoManage 清理

由于 `DEV_INFO/SOC_INFO` 注册表不再使用，建议同步删除以下内容：

- `DevInfoManage::RegisterSocInfo`
- `DevInfoManage::BatchRegSocInfo`
- `DevInfoManage::GetSocInfo`
- `DevInfoManage::RegisterDevInfo`
- `DevInfoManage::BatchRegDevInfo`
- `DevInfoManage::GetDevInfo`
- `socInfos` / `devInfos` 容器
- 对应的锁 `socInfoLock` / `devInfoLock`
- 宏：
  - `REGISTER_SOC_INFO`
  - `BATCH_REGISTER_SOC_INFO`
  - `REGISTER_DEV_INFO`
  - `BATCH_REGISTER_DEV_INFO`

各平台 `dev_info_reg.cc` 中对应的 `rtSocInfo_t` 全局数组也一并删除。

保留项：

- `REGISTER_PLATFORM_LIB_INFO`
- `REGISTER_CHIP_FEATURE_SET`
- `REGISTER_DEV_PROPERTIES`
- `REGISTER_DEV_INFO_PROC_FUNC`

## 6. ini 设计

## 6.1 字段位置与格式

要求每个 SoC 对应 ini 的 `[version]` 段都必须新增 `Chip_type` 字段，用于保存 Runtime 所需的 `chipType` 枚举值：

```ini
[version]
SoC_version=Ascend910_9362
Short_SoC_version=Ascend910B
Arch_type=4
NpuArch=2201
Chip_type=5
```

约束：

- 字段所在章节：`[version]`
- 字段名：`Chip_type`
- 字段值：`rtChipType_t` 的十进制枚举值
- `Chip_type` 表示 Runtime 侧使用的 `chipType`
- `Chip_type` 与 `Arch_type` 含义独立，不可混用

## 6.2 现有 ini 文件补齐映射

下表是当前已存在 ini 的建议补齐值，取值依据均来自各平台 `dev_info_reg.cc` 中原有的 `BATCH_REGISTER_DEV_INFO/BATCH_REGISTER_SOC_INFO` 映射。

| ini 范围 | `Chip_type` 对应枚举 | 数值 |
|---|---:|---:|
| `cann/Ascend910A.ini`、`Ascend910B.ini`、`Ascend910ProA.ini`、`Ascend910ProB.ini`、`Ascend910PremiumA.ini` | `CHIP_CLOUD` | `1` |
| `cann/Ascend310P1.ini`、`Ascend310P3.ini`、`Ascend310P5.ini`、`Ascend310P7.ini` | `CHIP_DC` | `4` |
| `cann/Ascend910B1.ini`、`Ascend910B2.ini`、`Ascend910B2C.ini`、`Ascend910B3.ini`、`Ascend910B4.ini`、`Ascend910B4-1.ini`、`Ascend910_9362.ini`、`Ascend910_9372.ini`、`Ascend910_9381.ini`、`Ascend910_9382.ini`、`Ascend910_9391.ini`、`Ascend910_9392.ini` | `CHIP_910_B_93` | `5` |
| `cann/Ascend310B1.ini`、`Ascend310B2.ini`、`Ascend310B3.ini`、`Ascend310B4.ini` | `CHIP_MINI_V3` | `7` |
| `cann/Ascend031.ini` | `CHIP_ASCEND_031` | `8` |
| `cann/Ascend035.ini`、`Ascend035A.ini`、`Ascend035B.ini` | `CHIP_NANO` | `9` |
| `cann-dev/Ascend950*.ini` | `CHIP_DAVID` | `15` |
| `kirin/KirinX90.ini` | `CHIP_X90` | `19` |
| `kirin/Kirin9030.ini` | `CHIP_9030` | `20` |

## 6.3 当前配置缺口

如果本次重构最终要求“所有受支持 `socVersion` 都从 ini 获取 `chipType`”，则除了给现有 ini 补 `[version]` 段的 `Chip_type` 字段外，还必须处理当前“有注册映射、但没有对应 ini 文件”的 SoC 名称。

当前已发现的缺口如下：

| SoC 名称 | chipType 枚举 | 数值 | 备注 |
|---|---:|---:|---|
| `Ascend310` | `CHIP_MINI` | `0` | 废弃形态，本次要求在代码中删除 `CHIP_MINI -> Ascend310` 相关分支和映射，不再补建 ini。 |
| `Ascend610`、`BS9SX1AA`、`BS9SX1AB`、`BS9SX1AC` | `CHIP_ADC` | `2` | 这 4 个形态对应的 ini 文件位于另一个代码库 `modext` 中，不在当前仓。 |
| `AS31XM1X` | `CHIP_AS31XM1` | `11` | 该形态对应的 ini 文件位于另一个代码库 `modext` 中，不在当前仓。 |
| `Ascend610Lite` | `CHIP_610LITE` | `12` | 该形态对应的 ini 文件位于另一个代码库 `modext` 中，不在当前仓。 |
| `Ascend910_5591` | `CHIP_CLOUD_V5` | `16` | 原所罗门，废弃形态，本次要求在代码中删除该形态相关映射和支持逻辑，不再补建 ini。 |
| `MC62CM12AA`、`MC62CM12AC`、`MC62CM12AD`、`MC62CM12AE`、`MC62CM12AF`、`MC62CM13AA`、`MC62CM13AB`、`MC62CM22AA`、`MC62CM22AC`、`MC62CM22AD`、`MC62CM22AE`、`MC62CM22AF`、`MC62CM23AA`、`MC62CM23AB` | `CHIP_MC62CM12A` | `17` | 这些形态对应的 ini 文件位于另一个代码库 `modext` 中，不在当前仓。 |
| `MC32DM11AA` | `CHIP_MC32DM11A` | `18` | 该形态对应的 ini 文件位于另一个代码库 `modext` 中，不在当前仓。 |
| `Ascend950PR_958a` | `CHIP_DAVID` | `15` | 废弃形态，本次要求在代码中删除该形态相关映射和支持逻辑，不再补建 ini。 |

建议在实现前明确这批 SoC 的处理策略：

1. 补建同名 ini。
2. 或收敛支持范围，删除无效/废弃映射。

其中 `Ascend310`、`Ascend910_5591`、`Ascend950PR_958a` 不纳入补建 ini 范围，而是要求在代码中删除对应形态支持；其余仍需支持且当前仓内不存在 ini 的 SoC，如果既不在当前仓或 `modext` 仓补齐 ini、也不收敛支持范围，那么在删除 `DEV_INFO/SOC_INFO` 注册表后将无法通过 ini 取得 `chipType`。

## 6.4 当前仓与 `modext` 仓的配置责任边界

需要明确以下边界，避免“源码目录验收通过，但运行时实际找不到配置”的问题：

- Runtime 运行时真正读取的目标不是源码树，而是最终安装产物中的 `data/platform_config/<socVersion>.ini`。
- `PlatformManagerV2` 按 `socVersion` 精确拼接文件名读取配置，不区分该 ini 来自当前仓还是 `modext` 仓。
- 当前仓 `src/platform/platform_config` 只承载本仓维护的 ini；`Ascend610`、`BS9SX1AA/AB/AC`、`AS31XM1X`、`Ascend610Lite`、`MC62*`、`MC32*` 等仍需支持但配置位于 `modext` 仓的 SoC，由 `modext` 仓负责补齐 `[version].Chip_type`。
- 打包/安装阶段必须将当前仓与 `modext` 仓的 ini 聚合到同一个 `data/platform_config` 目录，Runtime 统一从该聚合目录读取。

因此，本次改造的最终验收口径不能只看 `src/platform/platform_config/**/*.ini`，还必须检查最终安装产物里的聚合 `data/platform_config/**/*.ini`。

## 7. 代码改动建议

## 7.1 建议改动点

### Runtime 侧

- `src/runtime/core/src/common/soc_info.h/.cc`
  - 新增 `GetChipTypeFromPlatform`
  - 删除 `GetSocInfoFromRuntimeByName`
- `src/runtime/api/api_c_soc.cc`
  - `rtSetSocVersion` 改为从 ini 取 `chipType`
- `src/runtime/core/src/runtime.cc`
  - `InitSocVersionAndChipType` 改造
  - `GetSocVersionByHardwareVer` 删除 `910C` 及之后芯片分支
  - 删除废弃形态 `Ascend310`、`Ascend910_5591`、`Ascend950PR_958a` 的相关代码分支和映射
- `src/runtime/core/src/common/dev_info_manage.h/.cc`
  - 删除 `socInfo/devInfo` 相关注册与查询逻辑

### 平台配置侧

- `src/platform/platform_config/**/*.ini`
  - 所有 ini 都必须在 `[version]` 段补齐 `Chip_type`
- `src/platform/platform_info.cpp`
  - 建议同步支持 `Chip_type` 字段解析
  - 不再兼容 ini 中 `chipType` 的旧拼写

### 测试侧

- `tests/ut/runtime/runtime/test/rt_utest_api.cc`、`rt_utest_api_impl.cc` 等涉及 `BS9SX1AA/AB/AC`、`Ascend610Lite`、`AS31XM1X`、`MC62CM12AA`、`MC32DM11AA` 的用例，需要从依赖 `dev_info_reg` 静态注册表，改为验证“平台配置/平台 stub -> `Chip_type`”的新调用链。
- `tests/ut/runtime/runtime/test/common/dev_info_manage_test.cc` 中与 `socInfo/devInfo` 查询相关的 case，需要删除或改写为新平台读取接口测试，不再继续校验 `GetSocInfo/GetDevInfo` 的旧行为。
- 单仓 UT 不要求引入 `modext` 仓源码；对当前仓不存在 ini、但仍需支持的 SoC，统一通过 `tests/ut/runtime/runtime/stub/platform_stub.cc` 中的 `PlatformManagerV2::GetSocSpec` stub 提供 `[version].Chip_type` 和必要的 `SoCInfo` 字段，保证 Runtime 仓单独执行 UT 时不依赖外部仓。
- 集成/打包测试则必须直接使用最终聚合后的 `data/platform_config`，验证跨仓 SoC 在真实安装形态下可以被 `PlatformManagerV2` 正常加载。

### 平台注册侧

- `src/runtime/config/*/dev_info_reg.cc`
  - 删除 `BATCH_REGISTER_DEV_INFO` 对应全局数组
  - 删除 `BATCH_REGISTER_SOC_INFO` 对应全局数组
  - 保留平台 so、feature、properties 注册

## 7.2 推荐实现顺序

1. 先补齐当前仓 ini 中 `[version]` 段的 `Chip_type` 字段，并和 `modext` 仓 owner 对齐跨仓 SoC 的补齐计划。
2. 增加统一的 ini 读取接口，并补齐当前仓源码校验与聚合产物校验脚本。
3. 先适配 Runtime 单测 stub 与相关 UT，用例不再依赖 `dev_info_reg` 的 `socVersion -> chipType` 静态注册表。
4. 修改 `rtSetSocVersion` 使用 ini 取 `chipType`。
5. 修改 Runtime 初始化路径。
6. 收敛 `GetSocVersionByHardwareVer`。
7. 删除 `DevInfoManage` 中 `socInfo/devInfo` 注册逻辑。
8. 删除各平台 `dev_info_reg.cc` 中的全局映射数组。

这样可以避免“读取逻辑先切换，但 ini 还没补齐”导致的大面积回归。

## 7.3 测试适配实现清单

为避免删除 `DEV_INFO/SOC_INFO` 注册表后 Runtime 单测大面积失效，建议按以下顺序逐项改造。

### 7.3.1 第一步：补齐公共 stub 能力

目标文件：

- `tests/ut/runtime/runtime/stub/platform_stub.cc`

实现项：

1. 将 `PlatformManagerV2::GetSocSpec` 的返回能力从当前零散 `if/else` 扩展为统一的 SoC 配置表，至少覆盖：
   - `Ascend910A`
   - `Ascend910B1`
   - `Ascend610`
   - `BS9SX1AA`
   - `BS9SX1AB`
   - `BS9SX1AC`
   - `AS31XM1X`
   - `Ascend610Lite`
   - `MC62CM12AA`
   - `MC32DM11AA`
   - `Ascend950PR_9599`
2. stub 至少支持以下查询键：
   - `label="version", key="Chip_type"`
   - `label="version", key="NpuArch"`
   - `label="SoCInfo", key="normal_stream_num"`
   - `label="SoCInfo", key="normal_stream_depth"`
   - `label="SoCInfo", key="huge_stream_num"`
   - `label="SoCInfo", key="huge_stream_depth"`
   - 对确实被现有 UT 用到的 `ai_core_cnt`、`vector_core_cnt`、`ai_cpu_cnt`
3. 为负向用例预留专用测试 SoC 名称或开关，支持稳定注入以下场景：
   - `Chip_type` 不存在
   - `Chip_type` 非数字
   - `Chip_type` 越界
   - `GetSocSpec` 返回 `RT_ERROR_NOT_FOUND`
   - `GetSocSpec` 返回其他错误码
4. 对“跨仓 SoC”的 stub 目标要明确：单仓 UT 只需模拟 `PlatformManagerV2` 的查询结果，不要求真的把 `modext` 仓 ini 拉进当前测试目录。
5. 保持现有 `LLT_ParseIniFile_*` 三组 `SoCInfo` 测试入口可用，避免影响 `ParseIniFile` 相关 case。

建议实现方式：

- 在 stub 中增加统一的 `std::map<std::string, std::map<std::string, std::map<std::string, std::string>>>` 或等价静态表，避免继续堆叠 `if/else`。
- 常规成功场景默认走表驱动；只有错误注入场景使用特殊 SoC 名称或额外 mock 覆盖。

### 7.3.2 第二步：迁移 `rtSetSocVersion` 主链路测试

目标文件：

- `tests/ut/runtime/runtime/test/rt_utest_api_impl.cc`
- `tests/ut/runtime/runtime/test/platform/910B/rt_utest_api_impl.cc`

实现项：

1. 删除或改写名称中仍带 `FeInit/FeGetPlatformInfo` 语义的 case，测试对象改为 `PlatformManagerV2::GetSocSpec` / `GetChipTypeFromPlatform` 链路。
2. 成功场景至少保留：
   - `rtSetSocVersion("Ascend910A")` 成功
   - `rtSetSocVersion("Ascend610Lite")` 成功
   - `rtSetSocVersion("BS9SX1AA")` 成功
3. 失败场景至少覆盖：
   - `Chip_type` 不存在
   - `Chip_type` 非数字
   - `Chip_type` 越界
   - `PlatformManagerV2::GetSocSpec` 返回错误码
4. `hardwareSocVersion` 不一致校验保留，但前置依赖要从旧 `socInfo` 查表改为新 `Chip_type` 查询。
5. 对当前两个测试文件中“同名但期望值不同”的 case，要统一为新设计下的同一行为，不再保留一套期望成功、一套期望失败的旧路径语义。

建议实现方式：

- 成功场景优先直接走 `platform_stub.cc` 的默认配置表。
- 错误注入场景优先用 `MOCKER_CPP(&PlatformManagerV2::GetSocSpec)` 覆盖；仓内已有先例，可复用 `tests/ut/runtime/runtime/test/platform/910B/rt_utest_api.cc` 中的 mock 写法。

### 7.3.3 第三步：迁移 `InitSocVersionAndChipType` / `rtGetSocVersion` 相关测试

目标文件：

- `tests/ut/runtime/runtime/test/rt_utest_api.cc`
- `tests/ut/runtime/runtime/test/platform/others/rt_utest_api.cc`

实现项：

1. 保留 `drvStubInit("BS9SX1AA/AB/AC") -> InitSocVersion -> rtGetSocVersion` 的正向校验，但要确保当 `halGetSocVersion` 返回这些 SoC 名称时，stub 能提供对应的 `Chip_type`。
2. `rtSetSocVersion("BS9SX1AA/AB/AC")` 成功用例继续保留，但成功来源改为 `PlatformManagerV2` 的 `Chip_type` 查询，不再依赖 `BATCH_REGISTER_SOC_INFO`。
3. `rtSetSocVersion("ERROR")` 失败用例继续保留，用来校验 `Chip_type` 查询失败后的统一返回码。
4. 若后续 `InitSocVersionAndChipType` 对非 legacy fallback 路径引入显式报错，需同步为 `halGetSocVersion` 失败/空字符串场景补一组失败断言。

### 7.3.4 第四步：替换 `DevInfoManage` 旧接口测试

目标文件：

- `tests/ut/runtime/runtime/test/common/dev_info_manage_test.cc`

实现项：

1. 删除以下与本次重构目标直接冲突的 case：
   - `DevInfoManageDevInfo`
   - `DevInfoManageSocInfo`
   - `GetSocInfo`
   - `GetSocInfo_David_V120_test`
   - `get_david_v120_dev_info_test`
   - 以及所有直接校验 `GetSocInfo/GetDevInfo/GetSocInfoFromRuntimeByName` 的辅助函数
2. 保留与本次重构无关、仍然有效的测试：
   - `RegPlatformSoNameInfo/GetPlatformSoName`
   - `RegChipFeatureSet/IsSupportChipFeature`
   - `GetDevProperties`
3. 新增或迁移为以下新接口测试：
   - `GetChipTypeFromPlatform("Ascend910A")`
   - `GetChipTypeFromPlatform("Ascend610Lite")`
   - `GetChipTypeFromPlatform("BS9SX1AA")`
   - `GetChipTypeFromPlatform` 的字段缺失/非数字/越界/查询错误场景
   - `GetNpuArchByName` 保留并补一个跨仓 SoC 样例

### 7.3.5 第五步：补齐直接依赖 ini 属性的运行时测试

目标文件：

- `tests/ut/runtime/runtime/test/platform/others/rt_utest_runtime.cc`
- `tests/ut/runtime/runtime/test/platform/others/rt_utest_api_impl.cc`
- `tests/ut/runtime/runtime/test/platform/others/rt_utest_v201_task.cc`
- `tests/ut/runtime/runtime/test/platform/others/rt_utest_v201L_task.cc`

实现项：

1. 对 `UpdateDevProperties(CHIP_AS31XM1, "AS31XM1X")`、`UpdateDevProperties(CHIP_610LITE, "Ascend610Lite")`、`UpdateDevProperties(CHIP_MC62CM12A, "MC62CM12AA")`、`UpdateDevProperties(CHIP_MC32DM11A, "MC32DM11AA")` 相关测试，确保 stub 中提供必要的 `SoCInfo` 字段，避免切链后默认值变化导致隐性回归。
2. `rt_utest_v201_task.cc` 中 `rtSetSocVersion("MC62CM12AA")` 的初始化路径，改为显式依赖 stub 提供的 `version.Chip_type`。
3. `rt_utest_v201L_task.cc` 中 `MC32DM11AA` 的准备路径，同样补齐 `version.Chip_type` 与需要的 `SoCInfo`。
4. 如果这些测试只关心 `UpdateDevProperties` 结果、不关心 `Chip_type` 查询本身，可以在用例注释中明确“依赖 `platform_stub.cc` 中的静态平台配置表”。

### 7.3.6 第六步：清理重复模式并固化测试约束

建议同步做以下收尾：

1. 在 Runtime UT 中统一约定：
   - 功能正确性用例优先走 `platform_stub.cc` 的默认表驱动配置；
   - 错误处理用例使用 `MOCKER_CPP(&PlatformManagerV2::GetSocSpec)` 做局部覆盖。
2. 在新增用例命名中显式区分：
   - `ByPlatformConfig`
   - `ChipTypeMissing`
   - `ChipTypeInvalid`
   - `ChipTypeOutOfRange`
   - `GetSocSpecFailed`
3. 对所有跨仓 SoC 的单仓 UT，在用例注释中注明“配置由 stub 模拟，真实 ini 由 `modext` 仓在集成环境提供”，避免后续维护者误判为“当前仓缺文件”。

## 8. 兼容性与风险

## 8.1 兼容性收益

- `socVersion -> chipType` 规则从代码迁移到配置，新增 SoC 形态不必再改 Runtime 代码。
- `rtSetSocVersion` 与 Runtime 初始化使用同一来源，行为更一致。
- 删除 `DEV_INFO/SOC_INFO` 后，各平台注册文件职责更清晰。

## 8.2 主要风险

### 风险一：ini 中 `Chip_type` 缺失或值错误

影响：

- Runtime 初始化无法得到 `chipType`
- `rtSetSocVersion` 返回非法参数

措施：

- 增加配置静态校验脚本
- 增加 UT 覆盖“`Chip_type` 缺失/字段越界/字段非数字”场景

### 风险二：字段命名不统一

影响：

- Runtime 侧按设计读取 `Chip_type`
- 若仍有 ini 使用 `chipType` 旧拼写，将导致解析失败或配置验收失败

措施：

- 在 `PlatformInfoManager::ParseVersion` 等相关逻辑中统一只按 `Chip_type` 解析
- 配置静态校验中增加禁止项，ini 中一旦出现 `chipType` 键名即报错
- 文档与配置统一只允许使用 `Chip_type`

### 风险三：跨仓配置未完成聚合

影响：

- 当前仓源码目录中的校验通过，但最终安装产物 `data/platform_config` 中缺少来自 `modext` 仓的同名 ini
- `rtSetSocVersion("BS9SX1AA")`、`rtSetSocVersion("Ascend610Lite")`、`rtSetSocVersion("AS31XM1X")` 等当前仍需支持的场景在真实环境下回归

措施：

- 将校验口径拆分为“当前仓源码校验”和“最终聚合产物校验”两层
- 打包/安装流程中增加当前仓与 `modext` 仓 ini 聚合检查
- 集成测试中覆盖 `BS9SX1AA`、`Ascend610Lite`、`AS31XM1X`、`MC62CM12AA`、`MC32DM11AA` 等跨仓 SoC

### 风险四：单仓 UT 仍依赖旧注册表

影响：

- 当前单测中的 `BS9SX1AA`、`Ascend610Lite` 等 case 主要依赖 `dev_info_reg` 静态注册表，删除注册表后会大面积失败
- 即使功能代码已切换到 ini，新旧测试口径不一致也会误导实现回退

措施：

- 适配 `rt_utest_api.cc`、`rt_utest_api_impl.cc`、`common/dev_info_manage_test.cc` 等相关用例
- 对跨仓 SoC 在单仓 UT 中统一使用 `PlatformManagerV2::GetSocSpec` stub 提供 `Chip_type`
- 旧的 `socInfo/devInfo` 查询用例删除或迁移为新平台读取接口测试

## 9. 验证方案

## 9.1 单元测试

至少覆盖以下场景：

1. `rtSetSocVersion("Ascend910B1")` 通过 ini 获取 `chipType=5` 成功。
2. `rtSetSocVersion("Ascend910A")` 通过 ini 获取 `chipType=1` 成功。
3. `rtSetSocVersion` 输入不存在的 SoC，返回失败。
4. ini 中 `[version]` 段的 `Chip_type` 缺失、非数字、越界，返回失败。
5. Runtime 初始化中：
   - `halGetSocVersion` 成功，且 ini 中 `[version]` 段的 `Chip_type` 正确；
   - `halGetSocVersion` 不支持，走 legacy 路径并通过 `GetSocVersionByHardwareVer` 补齐 `socVersion_`。
   - `MC62/MC32` 等 `910C` 及之后芯片联调时，`halGetSocVersion` 必须成功返回，且可从当前仓或 `modext` 仓对应 ini 中读取 `Chip_type`。
6. `GetSocVersionByHardwareVer` 不再覆盖 `910C` 及之后芯片分支。
7. 对废弃形态 `Ascend310`、`Ascend910_5591`、`Ascend950PR_958a`：
   - `rtSetSocVersion` 输入这些形态时返回失败；
   - `GetSocVersionByHardwareVer` 不再产出 `Ascend310`；
   - 对应注册表项、映射关系和相关代码分支已被删除。
8. 现有依赖旧注册表的单测需要同步适配：
   - `tests/ut/runtime/runtime/test/rt_utest_api.cc` 中 `BS9SX1AA/AB/AC` 的 `rtSetSocVersion/rtGetSocVersion` 用例，改为验证新的平台配置读取链路；
   - `tests/ut/runtime/runtime/test/rt_utest_api_impl.cc` 中 `Ascend610Lite`、`BS9SX1AA` 等 case，改为按新设计校验平台配置成功/失败时的返回行为；
   - `tests/ut/runtime/runtime/test/common/dev_info_manage_test.cc` 中 `socInfo/devInfo` 查询 case 删除或迁移。
9. 单仓 UT 中，对于当前仓不存在 ini、但仍需支持的跨仓 SoC：
   - 通过 `tests/ut/runtime/runtime/stub/platform_stub.cc` 中的 `PlatformManagerV2::GetSocSpec` stub 提供 `Chip_type`；
   - 不要求 UT 直接依赖 `modext` 仓源码。
10. 集成/打包测试中，必须基于最终聚合后的 `data/platform_config` 验证 `BS9SX1AA`、`Ascend610Lite`、`AS31XM1X`、`MC62CM12AA`、`MC32DM11AA` 等跨仓 SoC。

## 9.2 配置校验

必须增加两层脚本校验，作为本次改造的验收门禁：

1. 当前仓源码校验：扫描 `src/platform/platform_config/**/*.ini`，要求当前仓维护的所有 ini 文件的 `[version]` 段都必须存在 `Chip_type`，缺失任意一个即验收失败。
2. 当前仓源码校验：扫描 `src/platform/platform_config/**/*.ini`，要求 ini 文件中不允许出现 `chipType` 键名，出现任意一个即验收失败。
3. 最终聚合产物校验：扫描最终安装产物 `data/platform_config/**/*.ini`，要求聚合后的所有 ini 文件的 `[version]` 段都必须存在 `Chip_type`，缺失任意一个即验收失败。
4. 最终聚合产物校验：扫描最终安装产物 `data/platform_config/**/*.ini`，要求 ini 文件中不允许出现 `chipType` 键名，出现任意一个即验收失败。
5. 最终聚合产物校验：扫描当前仍需支持的 SoC 名称，确认在聚合后的 `data/platform_config` 中存在同名 ini，不存在即验收失败。
6. 对照迁移前从 `dev_info_reg.cc` 导出的基线映射表，检查 `Chip_type` 数值是否一致，不一致即验收失败。

## 9.3 验收标准

本次改造至少满足以下验收标准：

1. `src/platform/platform_config/**/*.ini` 下所有 ini 文件都必须在 `[version]` 段包含 `Chip_type` 字段。
2. 最终安装产物 `data/platform_config/**/*.ini` 中，所有当前仍需支持的 SoC（包括由 `modext` 仓提供 ini 的 SoC）都必须存在同名 ini。
3. 任意源码侧或聚合产物侧 ini 文件缺少 `[version]` 段或缺少 `Chip_type` 字段，都视为本次改造未完成。
4. 任意源码侧或聚合产物侧 ini 文件中出现 `chipType` 这种键名，都视为本次改造未完成。
5. `rtSetSocVersion` 与 Runtime 初始化路径都统一通过 ini 的 `[version]` 段读取 `Chip_type`，不再依赖 `DEV_INFO/SOC_INFO` 注册表获取 `chipType`。
6. Runtime 单仓 UT 不再依赖 `BATCH_REGISTER_SOC_INFO/BATCH_REGISTER_DEV_INFO` 的旧注册表行为；跨仓 SoC 在单仓 UT 中通过 stub 验证，在集成/打包测试中通过最终聚合配置验证。

## 10. 结论

本次“soc version 重构优化二”的核心是把 `socVersion -> chipType` 的来源从平台注册全局变量迁移到 ini，并据此清理 Runtime 中已经过时的 `DEV_INFO/SOC_INFO` 查表逻辑。

最终效果应为：

- Runtime 初始化中，`halGetSocVersion` 成功后的 `chipType` 来自 ini。
- `rtSetSocVersion` 的 `chipType` 来自 ini。
- `910C` 之前芯片继续通过 `hardwareVersion` 获得 `chipType_`。
- `GetSocVersionByHardwareVer` 只服务 legacy 芯片。
- 各平台 `BATCH_REGISTER_DEV_INFO/BATCH_REGISTER_SOC_INFO` 全局变量彻底删除。
