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
- 为所有实际使用的 ini 文件补齐 `chipType` 字段，并保证取值正确。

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

因此本次重构必须新增独立的 `chipType` 字段，不能复用 `Arch_type`。

## 4. 重构原则

### 4.1 单一数据源

对“通过 `socVersion` 反查 `chipType`”这类场景，统一以 ini 中的 `chipType` 为准。

### 4.2 910C 前后分流

- `910C` 及之后芯片：通过 `halGetSocVersion` 获取 `socVersion`，再从 ini 获取 `chipType`。
- `910C` 之前芯片：通过 `halGetDeviceInfo(... INFO_TYPE_VERSION ...)` 获取 `hardwareVersion`，由 `hardwareVersion` 直接得到 `chipType_`；`socVersion_` 的反推仍由 `GetSocVersionByHardwareVer` 负责。

### 4.3 配置优先，代码瘦身

`socVersion -> chipType` 映射迁移到 ini 后，`DevInfoManage` 中与 `socInfo/devInfo` 相关的注册、存储、查询逻辑应整体删除，避免代码残留两套来源。

## 5. 总体方案

## 5.1 新增统一的 ini 读取接口

建议在 `src/runtime/core/src/common/soc_info.h/.cc` 中新增统一接口：

```cpp
rtError_t GetChipTypeFromIniBySocVersion(const char_t * const socName, rtChipType_t &chipType);
rtError_t GetChipTypeFromIniBySocVersion(const std::string &socName, rtChipType_t &chipType);
```

接口行为：

1. 调用 `PlatformManagerV2::Instance().GetSocSpec(socName, "version", "chipType", value)` 读取 ini。
2. 将读取结果解析为十进制整数。
3. 校验取值范围必须在 `[CHIP_BEGIN, CHIP_END)`。
4. 解析失败、字段缺失、越界时返回错误。

建议：

- ini 字段名按本次需求统一为 `chipType`。
- 为避免和平台模块已有 `Chip_type` 解析逻辑割裂，平台侧结构化解析可同时兼容 `chipType` 和 `Chip_type` 两种拼写，但 Runtime 侧以 `chipType` 为主。

## 5.2 Runtime 初始化改造

### 5.2.1 新流程

`Runtime::InitSocVersionAndChipType` 调整后建议如下：

1. 先调用 `halGetSocVersion`。
2. 如果 `halGetSocVersion` 成功且返回非空：
   - 直接记录 `socVersion_`；
   - 通过 `GetChipTypeFromIniBySocVersion(socVersion_, chipType_)` 获取 `chipType_`；
   - 初始化结束，不再访问 `DevInfoManage::GetDevInfo`。
3. 如果 `halGetSocVersion` 不支持或返回空：
   - 调用 `halGetDeviceInfo(... INFO_TYPE_VERSION ...)` 获取 `hardwareVersion`；
   - 通过 `PLAT_GET_CHIP(hardwareVersion)` 直接得到 `chipType_`；
   - 判断该 `chipType_` 是否属于 `910C` 之前芯片：
     - 若是，则继续进入 `GetSocVersionByHardwareVer`；
     - 若否，则直接报错返回，不再尝试通过旧逻辑反推 `socVersion_`。

### 5.2.2 910C 及之后芯片集合

按本次需求，以下芯片视为 `910C` 及之后芯片：

- `CHIP_910_B_93`
- `CHIP_DAVID`
- `CHIP_CLOUD_V5`
- `CHIP_MC62CM12A`
- `CHIP_MC32DM11A`

建议新增辅助函数：

```cpp
bool IsSocVersionFromHalChip(rtChipType_t chipType);
```

用于统一判断该芯片是否必须依赖 `halGetSocVersion` 获取 `socVersion`。

### 5.2.3 失败策略

当 `chipType_` 属于上述集合，但 `halGetSocVersion` 不支持或返回空时，不再走 legacy 反推逻辑，而是直接返回错误。

原因是：

- 该类芯片的 SoC 形态已经不应该再由 `hardwareVersion` 推断；
- 继续保留 fallback 会让新旧逻辑并存，和本次重构目标冲突；
- 一旦驱动或配置异常，应该尽早暴露问题，而不是用过期逻辑兜底。

## 5.3 `GetSocVersionByHardwareVer` 收敛

本函数的定位调整为：

- 仅服务 `910C` 之前芯片；
- 仅负责 `hardwareVersion -> socVersion_`；
- 不再承担 `910C` 及之后产品形态的 SoC 推断。

### 5.3.1 需要删除的后 910C 分支

当前 `GetSocVersionByHardwareVer` 中，按你给定的 `910C` 及之后芯片集合，实际涉及的后 910C 分支有：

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
- `CHIP_MINI`

说明：

- `chipType_` 仍由 `hardwareVersion` 直接得到；
- 本函数只需要把 `socVersion_` 补齐；
- 不应再在此函数里为后 910C 芯片硬编码 `socVersion_`。

## 5.4 `rtSetSocVersion` 改造

新流程建议如下：

1. 参数判空校验保持不变。
2. 用 `GetChipTypeFromIniBySocVersion(ver, chipType)` 替换 `GetSocInfoFromRuntimeByName(ver, socInfo)`。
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

建议在每个 SoC 对应 ini 的 `[version]` 段新增：

```ini
[version]
SoC_version=Ascend910_9362
Short_SoC_version=Ascend910B
Arch_type=4
NpuArch=2201
chipType=5
```

约束：

- 字段名：`chipType`
- 字段值：`rtChipType_t` 的十进制枚举值
- `chipType` 与 `Arch_type` 含义独立，不可混用

## 6.2 现有 ini 文件补齐映射

下表是当前已存在 ini 的建议补齐值，取值依据均来自各平台 `dev_info_reg.cc` 中原有的 `BATCH_REGISTER_DEV_INFO/BATCH_REGISTER_SOC_INFO` 映射。

| ini 范围 | chipType 枚举 | 数值 |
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

如果本次重构最终要求“所有受支持 `socVersion` 都从 ini 获取 `chipType`”，则除了给现有 ini 补字段外，还必须处理当前“有注册映射、但没有对应 ini 文件”的 SoC 名称。

当前已发现的缺口如下：

| SoC 名称 | chipType 枚举 | 数值 |
|---|---:|---:|
| `Ascend310` | `CHIP_MINI` | `0` |
| `Ascend610`、`BS9SX1AA`、`BS9SX1AB`、`BS9SX1AC` | `CHIP_ADC` | `2` |
| `AS31XM1X` | `CHIP_AS31XM1` | `11` |
| `Ascend610Lite` | `CHIP_610LITE` | `12` |
| `Ascend910_5591` | `CHIP_CLOUD_V5` | `16` |
| `MC62CM12AA`、`MC62CM12AC`、`MC62CM12AD`、`MC62CM12AE`、`MC62CM12AF`、`MC62CM13AA`、`MC62CM13AB`、`MC62CM22AA`、`MC62CM22AC`、`MC62CM22AD`、`MC62CM22AE`、`MC62CM22AF`、`MC62CM23AA`、`MC62CM23AB` | `CHIP_MC62CM12A` | `17` |
| `MC32DM11AA` | `CHIP_MC32DM11A` | `18` |
| `Ascend950PR_958a` | `CHIP_DAVID` | `15` |

建议在实现前明确这批 SoC 的处理策略：

1. 补建同名 ini。
2. 或收敛支持范围，删除无效/废弃映射。

否则在删除 `DEV_INFO/SOC_INFO` 注册表后，这些 SoC 将无法通过 ini 取得 `chipType`。

## 7. 代码改动建议

## 7.1 建议改动点

### Runtime 侧

- `src/runtime/core/src/common/soc_info.h/.cc`
  - 新增 `GetChipTypeFromIniBySocVersion`
  - 删除 `GetSocInfoFromRuntimeByName`
- `src/runtime/api/api_c_soc.cc`
  - `rtSetSocVersion` 改为从 ini 取 `chipType`
- `src/runtime/core/src/runtime.cc`
  - `InitSocVersionAndChipType` 改造
  - `GetSocVersionByHardwareVer` 删除后 910C 分支
  - 需要新增 `IsSocVersionFromHalChip` 判定
- `src/runtime/core/src/common/dev_info_manage.h/.cc`
  - 删除 `socInfo/devInfo` 相关注册与查询逻辑

### 平台配置侧

- `src/platform/platform_config/**/*.ini`
  - 所有已有 ini 补 `chipType`
- `src/platform/platform_info.cpp`
  - 建议同步支持 `chipType` 字段解析
  - 可兼容旧 `Chip_type` 拼写，避免后续平台结构化读取出现割裂

### 平台注册侧

- `src/runtime/config/*/dev_info_reg.cc`
  - 删除 `BATCH_REGISTER_DEV_INFO` 对应全局数组
  - 删除 `BATCH_REGISTER_SOC_INFO` 对应全局数组
  - 保留平台 so、feature、properties 注册

## 7.2 推荐实现顺序

1. 先补齐 ini 中的 `chipType` 字段。
2. 增加统一的 ini 读取接口和静态校验。
3. 修改 `rtSetSocVersion` 使用 ini 取 `chipType`。
4. 修改 Runtime 初始化路径。
5. 收敛 `GetSocVersionByHardwareVer`。
6. 删除 `DevInfoManage` 中 `socInfo/devInfo` 注册逻辑。
7. 删除各平台 `dev_info_reg.cc` 中的全局映射数组。

这样可以避免“读取逻辑先切换，但 ini 还没补齐”导致的大面积回归。

## 8. 兼容性与风险

## 8.1 兼容性收益

- `socVersion -> chipType` 规则从代码迁移到配置，新增 SoC 形态不必再改 Runtime 代码。
- `rtSetSocVersion` 与 Runtime 初始化使用同一来源，行为更一致。
- 删除 `DEV_INFO/SOC_INFO` 后，各平台注册文件职责更清晰。

## 8.2 主要风险

### 风险一：ini 缺失或值错误

影响：

- Runtime 初始化无法得到 `chipType`
- `rtSetSocVersion` 返回非法参数

措施：

- 增加配置静态校验脚本
- 增加 UT 覆盖“字段缺失/字段越界/字段非数字”场景

### 风险二：后 910C 芯片驱动未返回 `halGetSocVersion`

影响：

- 删除 legacy fallback 后，初始化会直接失败

措施：

- 在联调环境提前验证 `halGetSocVersion` 对 `CHIP_910_B_93`、`CHIP_DAVID`、`CHIP_CLOUD_V5`、`CHIP_MC62CM12A`、`CHIP_MC32DM11A` 的返回行为
- 在日志中明确打印“该芯片必须由 `halGetSocVersion` 返回 socVersion”

### 风险三：字段命名不统一

影响：

- Runtime 侧读取 `chipType`
- 平台结构化接口仍读取 `Chip_type`

措施：

- 在 `PlatformInfoManager::ParseVersion` 中同时兼容 `chipType` 和 `Chip_type`
- 文档与配置统一推荐使用 `chipType`

## 9. 验证方案

## 9.1 单元测试

至少覆盖以下场景：

1. `rtSetSocVersion("Ascend910B1")` 通过 ini 获取 `chipType=5` 成功。
2. `rtSetSocVersion("Ascend910A")` 通过 ini 获取 `chipType=1` 成功。
3. `rtSetSocVersion` 输入不存在的 SoC，返回失败。
4. ini 中 `chipType` 缺失、非数字、越界，返回失败。
5. Runtime 初始化中：
   - `halGetSocVersion` 成功，且 ini 中 `chipType` 正确；
   - `halGetSocVersion` 不支持，且芯片属于 legacy 路径；
   - `halGetSocVersion` 不支持，但芯片属于后 910C 集合，应直接失败。
6. `GetSocVersionByHardwareVer` 不再覆盖后 910C 芯片分支。

## 9.2 配置校验

建议增加一次性脚本校验：

1. 扫描 `src/platform/platform_config/**/*.ini`，检查每个 ini 的 `[version]` 段是否存在 `chipType`。
2. 对照 `dev_info_reg.cc` 原始映射，检查 `chipType` 数值是否一致。
3. 扫描当前仍需支持的 SoC 名称，确认是否存在同名 ini。

## 10. 结论

本次“soc version 重构优化二”的核心是把 `socVersion -> chipType` 的来源从平台注册全局变量迁移到 ini，并据此清理 Runtime 中已经过时的 `DEV_INFO/SOC_INFO` 查表逻辑。

最终效果应为：

- Runtime 初始化中，`halGetSocVersion` 成功后的 `chipType` 来自 ini。
- `rtSetSocVersion` 的 `chipType` 来自 ini。
- `910C` 之前芯片继续通过 `hardwareVersion` 获得 `chipType_`。
- `GetSocVersionByHardwareVer` 只服务 legacy 芯片。
- 各平台 `BATCH_REGISTER_DEV_INFO/BATCH_REGISTER_SOC_INFO` 全局变量彻底删除。

