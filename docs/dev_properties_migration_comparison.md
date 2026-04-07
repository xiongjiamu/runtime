# DevProperties 字段迁移对比文档

> 对应提交: `3f6b29d1 refactor: 将RtMacroValue字段迁移到DevProperties，重构SoC版本属性管理`
>
> **适配进度**: 15/18 平台已完成迁移。mc32dm11a、bs9sx1a、xpu 三个平台的 `dev_info_reg.cc` 尚未添加迁移字段。

## 一、变更概述

### 1.1 架构变化

| 项目 | 修改前 | 修改后 |
|------|--------|--------|
| 属性存储 | `RtMacroValue`（全局静态变量） | `DevProperties`（按芯片类型存储在Map中） |
| 初始化入口 | `MacroInit()` → `MacroInitDefault()` → 平台 `macroInitFunc()` | `UpdateDevProperties()` → `ParseIniFile()` → `UpdateDevPropertiesFromIniAttrs()` → 平台 `devPropsUpdateFunc()` |
| 默认值来源 | `MacroInitDefault()` 硬编码 + 平台 `proc_func` 覆盖 | `config/*/dev_info_reg.cc` 静态初始化（编译期确定） |
| INI覆盖 | 仅部分平台（610_lite、adc）在 `proc_func` 中调用 `ParseIniFile` | 所有平台统一在 `UpdateDevProperties()` 中通过 `ParseIniFile` + `CompareAndUpdate` 覆盖 |
| 动态调整 | 在 `macroInitFunc` 中完成所有动态逻辑 | 静态值在 `config/*/dev_info_reg.cc`，仅保留必须运行时查询的动态逻辑在 `devPropsUpdateFunc`（当前仅 910_B_93 使用） |

### 1.2 字段分类

| 分类 | 字段 | 说明 |
|------|------|------|
| **迁移字段** | maxPersistTaskNum, maxSupportTaskNum, stubEventCount, maxReportTimeoutCnt, rtcqDepth, baseAicpuStreamId, expandStreamRsvTaskNum, expandStreamSqDepthAdapt, expandStreamAdditionalSqeNum, rsvAicpuStreamNum, maxPhysicalStreamNum, maxAllocStreamNum, rtsqDepth, maxTaskNumPerStream, maxTaskNumPerHugeStream | 从 `RtMacroValue` 迁移到 `DevProperties` |
| **新增字段** | rtsqReservedTaskNum | 新增，用于计算 `maxTaskNumPerStream = normalStreamDepth - rtsqReservedTaskNum` |
| **重命名字段** | taskPoolSizeFromMacroValue → taskPoolSizeFromRtsqDepth | 语义更清晰 |
| **删除字段** | maxSinkTaskNum, pctraceFileLength, pctraceFileHead, maxModelNum, resetMaxModelNum | 不再需要或已废弃 |

### 1.3 初始化时序

```
修改前:
  Runtime::Init()
    → MacroInit(chipType)
        → macroValue_.rtsqDepth = 4096 (默认值)
        → GET_DEV_INFO_PROC_FUNC → macroInitFunc(socType, macroValue_)
            → 平台函数设置所有字段（部分平台调用ParseIniFile覆盖）
        → starsPendingMax_ = macroValue_.rtsqDepth * 3/4

修改后 (runtime.cc L302-L342):
  Runtime::Init() (L1334)
    → UpdateDevProperties(chipType, socVersion)                 // L302
        → RtIniAttributes iniAttrs = {}                         // L304: 局部变量
        → ParseIniFile(socVersion, iniAttrs)                    // L305: 从INI文件读取流配置
        → UpdateDevPropertiesFromIniAttrs(chipType, iniAttrs)   // L306: INI值覆盖DevProperties
            → GET_DEV_PROPERTIES → CompareAndUpdate各字段 → SET_DEV_PROPERTIES  // L271-L299
        → GET_DEV_INFO_PROC_FUNC → devPropsUpdateFunc(props)   // L308-L314: 平台动态调整
            → SET_DEV_PROPERTIES
        → starsPendingMax_ = finalProps.rtsqDepth * 3/4         // L318
        → 刷新 propertiesMap_ / curChipProperties_ 缓存         // L321-L324
        → 刷新 NpuDriver 缓存副本                                // L327-L330
        → 刷新已有 RawDevice 缓存副本（仅匹配 chipType）          // L333-L341
```

---

## 二、各平台字段对比

> **表格说明**:
> - "修改前来源"列说明该值在旧代码中的赋值位置
> - "修改后来源"列说明该值在新代码中的赋值位置
> - "何时变化"说明该字段值在什么条件下会被覆盖
> - `MacroInitDefault` 指 `runtime.cc` 中的默认值函数
> - `proc_func` 指各平台的 `dev_info_proc_func.cc`
> - `dev_info_reg` 指各平台的 `dev_info_reg.cc` 中的静态初始化
> - `devPropsUpdateFunc` 指新的平台动态调整函数
> - `INI覆盖` 指通过 `ParseIniFile` + `CompareAndUpdate` 进行的运行时覆盖

---

### 2.1 610_lite (CHIP_610LITE)

| 字段 | 修改前值 | 修改前来源 | 修改后值 | 修改后来源 | 何时变化 |
|------|----------|-----------|----------|-----------|---------|
| maxPersistTaskNum | 32760 | proc_func | 32760 | dev_info_reg 静态初始化 | 不变 |
| maxTaskNumPerStream | 1024 | proc_func | 1024 | dev_info_reg 静态初始化 | INI `normal_stream_depth` 非0时被覆盖 |
| maxSupportTaskNum | 2000000 | proc_func | 2000000 | dev_info_reg 静态初始化 | 不变 |
| stubEventCount | 512 | proc_func | 512 | dev_info_reg 静态初始化 | 不变 |
| maxReportTimeoutCnt | 1 | proc_func (MDC常量) | 1 | dev_info_reg 静态初始化 | 不变 |
| rtcqDepth | 0 | MacroInitDefault (未设置) | 0 | dev_info_reg 静态初始化 | 不变 |
| baseAicpuStreamId | 1024 | proc_func | 1024 | dev_info_reg 静态初始化 | 不变 |
| expandStreamRsvTaskNum | 0 | MacroInitDefault (未设置) | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamSqDepthAdapt | 0 | MacroInitDefault (未设置) | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamAdditionalSqeNum | 0 | MacroInitDefault (未设置) | 0 | dev_info_reg 静态初始化 | 不变 |
| rsvAicpuStreamNum | 0 | MacroInitDefault (未设置) | 0 | dev_info_reg 静态初始化 | 不变 |
| maxPhysicalStreamNum | 112 | proc_func (=maxAllocStreamNum) | 112 | dev_info_reg 静态初始化 | 不变 |
| maxAllocStreamNum | 112 | proc_func | 112 | dev_info_reg 静态初始化 | INI `normal_stream_num` 非0时被覆盖 |
| rtsqDepth | 4096 | MacroInit默认值 | 4096 | dev_info_reg 静态初始化 | INI `normal_stream_depth` 非0时被覆盖 |
| maxTaskNumPerHugeStream | 8192 | proc_func | 8192 | dev_info_reg 静态初始化 | INI `huge_stream_depth` 非0时被覆盖 |
| maxAllocHugeStreamNum | 16 | proc_func | 16 | dev_info_reg 静态初始化 | INI `huge_stream_num` 非0时被覆盖 |
| rtsqReservedTaskNum | - | 不存在 | 0 | dev_info_reg 静态初始化（新增） | 不变 |
| taskPoolSizeFromMacroValue/RtsqDepth | false | dev_info_reg | false | dev_info_reg（字段重命名） | 不变 |

**特殊说明**: 修改前该平台在 `proc_func` 中调用 `ParseIniFile` 对 maxAllocStreamNum、maxTaskNumPerStream、maxAllocHugeStreamNum、maxTaskNumPerHugeStream 进行INI覆盖。修改后此逻辑统一到 `UpdateDevProperties` 中，且 `devPropsUpdateFunc` 为 `nullptr`（无平台动态调整）。

---

### 2.2 910_96 (CHIP_CLOUD_V5)

| 字段 | 修改前值 | 修改前来源 | 修改后值 | 修改后来源 | 何时变化 |
|------|----------|-----------|----------|-----------|---------|
| maxPersistTaskNum | 60000 | proc_func | 60000 | dev_info_reg 静态初始化 | 不变 |
| maxTaskNumPerStream | 2014 (=2049-35) | proc_func 动态计算 | 2014 | dev_info_reg 静态初始化（预计算） | INI覆盖时重新计算 |
| maxSupportTaskNum | 1000000 | proc_func | 1000000 | dev_info_reg 静态初始化 | 不变 |
| stubEventCount | 131072 | proc_func | 131072 | dev_info_reg 静态初始化 | 不变 |
| maxReportTimeoutCnt | 36 | proc_func | 36 | dev_info_reg 静态初始化 | 不变 |
| rtcqDepth | 2049 (=rtsqDepth) | proc_func | 2049 | dev_info_reg 静态初始化 | 不变 |
| baseAicpuStreamId | 1024 | proc_func | 1024 | dev_info_reg 静态初始化 | 不变 |
| expandStreamRsvTaskNum | 0 | MacroInitDefault (未设置) | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamSqDepthAdapt | 0 | MacroInitDefault (未设置) | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamAdditionalSqeNum | 0 | MacroInitDefault (未设置) | 0 | dev_info_reg 静态初始化 | 不变 |
| rsvAicpuStreamNum | 0 | MacroInitDefault (未设置) | 0 | dev_info_reg 静态初始化 | 不变 |
| maxPhysicalStreamNum | 2016 (=maxAllocStreamNum) | proc_func | 2016 | dev_info_reg 静态初始化 | 不变 |
| maxAllocStreamNum | 2016 | proc_func | 2016 | dev_info_reg 静态初始化 | INI `normal_stream_num` 非0时被覆盖 |
| rtsqDepth | 2049 | proc_func | 2049 | dev_info_reg 静态初始化 | INI `normal_stream_depth` 非0时被覆盖 |
| maxTaskNumPerHugeStream | 0 | proc_func | 0 | dev_info_reg 静态初始化 | INI `huge_stream_depth` 非0时被覆盖 |
| maxAllocHugeStreamNum | 0 | proc_func | DEFAULT(0) | dev_info_reg 静态初始化 | INI `huge_stream_num` 非0时被覆盖 |
| rtsqReservedTaskNum | - | 不存在 | 35 | dev_info_reg 静态初始化（新增） | 不变 |
| taskPoolSizeFromMacroValue/RtsqDepth | true | dev_info_reg | true | dev_info_reg（字段重命名） | 不变 |

**特殊说明**: 修改前 `maxTaskNumPerStream = rtsqDepth - 35` 为运行时计算，修改后预计算为 `2049 - 35 = 2014`，并引入 `rtsqReservedTaskNum = 35` 供INI覆盖时重新计算。`devPropsUpdateFunc` 为 `nullptr`。

---

### 2.3 910_B_93 (CHIP_910_B_93) ⚠️ 含动态逻辑

| 字段 | 修改前值 | 修改前来源 | 修改后值 | 修改后来源 | 何时变化 |
|------|----------|-----------|----------|-----------|---------|
| maxPersistTaskNum | 60000 | proc_func | 60000 | dev_info_reg 静态初始化 | 不变 |
| maxTaskNumPerStream | **动态**: rtsqDepth-35 (4061或2013) | proc_func 动态计算 | 2013 | dev_info_reg 静态（假设rtsqDepth=2048） | INI覆盖时重新计算 |
| maxSupportTaskNum | 67108864 (=64\*1024\*1024) | proc_func | 67108864 | dev_info_reg 静态（预计算） | 不变 |
| stubEventCount | 65536 | proc_func | 65536 | dev_info_reg 静态初始化 | 不变 |
| maxReportTimeoutCnt | 360 | proc_func (STARS常量) | 360 | dev_info_reg 静态初始化 | 不变 |
| rtcqDepth | 0 | MacroInitDefault (未设置) | 0 | dev_info_reg 静态初始化 | 不变 |
| baseAicpuStreamId | **动态**: 2048 或 32768 | proc_func (依赖驱动特性查询) | 2048 (静态) → **动态调整**为32768 | dev_info_reg 静态 + devPropsUpdateFunc | `devPropsUpdateFunc`: 若驱动支持 `FEATURE_TRSDRV_SQ_SUPPORT_DYNAMIC_BIND` 则改为 32768 |
| expandStreamRsvTaskNum | 0 | proc_func | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamSqDepthAdapt | 0 | proc_func | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamAdditionalSqeNum | 1 | proc_func | 1 | dev_info_reg 静态初始化 | 不变 |
| rsvAicpuStreamNum | 1024 | proc_func | 1024 | dev_info_reg 静态初始化 | 不变 |
| maxPhysicalStreamNum | 2038 | proc_func | 2038 | dev_info_reg 静态初始化 | 不变 |
| maxAllocStreamNum | 32768 (=32\*1024) | proc_func | 32768 | dev_info_reg 静态（预计算） | INI `normal_stream_num` 非0时被覆盖 |
| rtsqDepth | **动态**: 4096 或 2048 | proc_func (依赖驱动特性查询) | 2048 | dev_info_reg 静态初始化 | INI `normal_stream_depth` 非0时被覆盖 |
| maxTaskNumPerHugeStream | 0 | proc_func | 0 | dev_info_reg 静态初始化 | INI `huge_stream_depth` 非0时被覆盖 |
| maxAllocHugeStreamNum | 0 | proc_func | DEFAULT(0) | dev_info_reg 静态初始化 | INI `huge_stream_num` 非0时被覆盖 |
| rtsqReservedTaskNum | - | 不存在 | 35 | dev_info_reg 静态初始化（新增） | 不变 |
| taskPoolSizeFromMacroValue/RtsqDepth | true | dev_info_reg | true | dev_info_reg（字段重命名） | 不变 |

**⚠️ 重要变化**:
1. **rtsqDepth**: 修改前根据驱动是否支持 `FEATURE_TRSDRV_SQ_DEVICE_MEM_PRIORITY` 动态选择4096或2048。修改后静态设为2048（即假设驱动支持该特性）。**该动态判断逻辑已被移除。**
2. **baseAicpuStreamId**: 修改前在 `macroInitFunc` 中动态判断，修改后拆分为：静态默认值2048 + `devPropsUpdateFunc` 中动态调整为32768。
3. **maxTaskNumPerStream**: 修改前随 rtsqDepth 动态计算，修改后固定为2013（=2048-35）。

---

### 2.4 950 (CHIP_DAVID)

| 字段 | 修改前值 | 修改前来源 | 修改后值 | 修改后来源 | 何时变化 |
|------|----------|-----------|----------|-----------|---------|
| maxPersistTaskNum | 60000 | proc_func | 60000 | dev_info_reg 静态初始化 | 不变 |
| maxTaskNumPerStream | 2014 (=2049-35) | proc_func 动态计算 | 2014 | dev_info_reg 静态（预计算） | INI覆盖时重新计算 |
| maxSupportTaskNum | 134215680 (=65535\*2048) | proc_func 动态计算 | 134215680 | dev_info_reg 静态（预计算） | 不变 |
| stubEventCount | 131072 | proc_func | 131072 | dev_info_reg 静态初始化 | 不变 |
| maxReportTimeoutCnt | 36 | proc_func | 36 | dev_info_reg 静态初始化 | 不变 |
| rtcqDepth | 2049 (=rtsqDepth) | proc_func | 2049 | dev_info_reg 静态初始化 | 不变 |
| baseAicpuStreamId | 1024 | proc_func | 1024 | dev_info_reg 静态初始化 | 不变 |
| expandStreamRsvTaskNum | 8 | proc_func | 8 | dev_info_reg 静态初始化 | 不变 |
| expandStreamSqDepthAdapt | 7 | proc_func | 7 | dev_info_reg 静态初始化 | 不变 |
| expandStreamAdditionalSqeNum | 8 | proc_func | 8 | dev_info_reg 静态初始化 | 不变 |
| rsvAicpuStreamNum | 0 | proc_func | 0 | dev_info_reg 静态初始化 | 不变 |
| maxPhysicalStreamNum | 2016 | proc_func | 2016 | dev_info_reg 静态初始化 | 不变 |
| maxAllocStreamNum | 65535 (=64\*1024-1) | proc_func | 65535 | dev_info_reg 静态（预计算） | INI `normal_stream_num` 非0时被覆盖 |
| rtsqDepth | 2049 | proc_func | 2049 | dev_info_reg 静态初始化 | INI `normal_stream_depth` 非0时被覆盖 |
| maxTaskNumPerHugeStream | 0 | proc_func | 0 | dev_info_reg 静态初始化 | INI覆盖 |
| maxAllocHugeStreamNum | 0 | proc_func | DEFAULT(0) | dev_info_reg 静态初始化 | INI覆盖 |
| rtsqReservedTaskNum | - | 不存在 | 35 | dev_info_reg 静态初始化（新增） | 不变 |
| taskPoolSizeFromMacroValue/RtsqDepth | true | dev_info_reg | true | dev_info_reg（字段重命名） | 不变 |

**特殊说明**: `devPropsUpdateFunc` 为 `nullptr`，无动态调整。

---

### 2.5 adc (CHIP_ADC)

| 字段 | 修改前值 | 修改前来源 | 修改后值 | 修改后来源 | 何时变化 |
|------|----------|-----------|----------|-----------|---------|
| maxPersistTaskNum | 32760 | proc_func | 32760 | dev_info_reg 静态初始化 | 不变 |
| maxTaskNumPerStream | 1018 | proc_func | 1018 | dev_info_reg 静态初始化 | INI覆盖（旧代码中也有INI覆盖） |
| maxSupportTaskNum | 2000000 | proc_func | 2000000 | dev_info_reg 静态初始化 | 不变 |
| stubEventCount | 1024 | proc_func | 1024 | dev_info_reg 静态初始化 | 不变 |
| maxReportTimeoutCnt | 1 | proc_func (MDC常量) | 1 | dev_info_reg 静态初始化 | 不变 |
| rtcqDepth | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| baseAicpuStreamId | 1024 | proc_func | 1024 | dev_info_reg 静态初始化 | 不变 |
| expandStreamRsvTaskNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamSqDepthAdapt | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamAdditionalSqeNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| rsvAicpuStreamNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| maxPhysicalStreamNum | 255 (=maxAllocStreamNum) | proc_func | 255 | dev_info_reg 静态初始化 | 不变 |
| maxAllocStreamNum | 255 | proc_func | 255 | dev_info_reg 静态初始化 | INI覆盖 |
| rtsqDepth | 4096 | MacroInit默认值 | 4096 | dev_info_reg 静态初始化 | INI覆盖 |
| maxTaskNumPerHugeStream | 0 | proc_func | 0 | dev_info_reg 静态初始化 | INI覆盖 |
| maxAllocHugeStreamNum | 0 | proc_func | DEFAULT(0) | dev_info_reg 静态初始化 | INI覆盖 |
| rtsqReservedTaskNum | - | 不存在 | 0 | dev_info_reg 静态初始化（新增） | 不变 |
| taskPoolSizeFromMacroValue/RtsqDepth | false | dev_info_reg | false | dev_info_reg（字段重命名） | 不变 |

**特殊说明**: 修改前该平台在 `proc_func` 中也调用了 `ParseIniFile`（仅覆盖 `maxTaskNumPerStream`）。修改后统一走 `UpdateDevProperties`。`devPropsUpdateFunc` 为 `nullptr`。

---

### 2.6 as31xm1 (CHIP_AS31XM1)

| 字段 | 修改前值 | 修改前来源 | 修改后值 | 修改后来源 | 何时变化 |
|------|----------|-----------|----------|-----------|---------|
| maxPersistTaskNum | 32760 | proc_func | 32760 | dev_info_reg 静态初始化 | 不变 |
| maxTaskNumPerStream | 4058 | proc_func | 4058 | dev_info_reg 静态初始化 | INI覆盖 |
| maxSupportTaskNum | 2000000 | proc_func | 2000000 | dev_info_reg 静态初始化 | 不变 |
| stubEventCount | 65536 | proc_func | 65536 | dev_info_reg 静态初始化 | 不变 |
| maxReportTimeoutCnt | 1 | proc_func (MDC常量) | 1 | dev_info_reg 静态初始化 | 不变 |
| rtcqDepth | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| baseAicpuStreamId | 1024 | proc_func | 1024 | dev_info_reg 静态初始化 | 不变 |
| expandStreamRsvTaskNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamSqDepthAdapt | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamAdditionalSqeNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| rsvAicpuStreamNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| maxPhysicalStreamNum | 64 (=maxAllocStreamNum) | proc_func | 64 | dev_info_reg 静态初始化 | 不变 |
| maxAllocStreamNum | 64 | proc_func | 64 | dev_info_reg 静态初始化 | INI覆盖 |
| rtsqDepth | 4096 | proc_func | 4096 | dev_info_reg 静态初始化 | INI覆盖 |
| maxTaskNumPerHugeStream | 0 | proc_func | 0 | dev_info_reg 静态初始化 | INI覆盖 |
| maxAllocHugeStreamNum | 0 | proc_func | DEFAULT(0) | dev_info_reg 静态初始化 | INI覆盖 |
| rtsqReservedTaskNum | - | 不存在 | 0 | dev_info_reg 静态初始化（新增） | 不变 |
| taskPoolSizeFromMacroValue/RtsqDepth | false | dev_info_reg | false | dev_info_reg（字段重命名） | 不变 |

---

### 2.7 cloud (CHIP_CLOUD)

| 字段 | 修改前值 | 修改前来源 | 修改后值 | 修改后来源 | 何时变化 |
|------|----------|-----------|----------|-----------|---------|
| maxPersistTaskNum | 60000 | proc_func | 60000 | dev_info_reg 静态初始化 | 不变 |
| maxTaskNumPerStream | 2042 | proc_func | 2042 | dev_info_reg 静态初始化 | INI覆盖 |
| maxSupportTaskNum | 4182016 (=2048\*2042) | proc_func 动态计算 | 4182016 | dev_info_reg 静态（预计算） | 不变 |
| stubEventCount | 65536 | proc_func | 65536 | dev_info_reg 静态初始化 | 不变 |
| maxReportTimeoutCnt | 36 | proc_func | 36 | dev_info_reg 静态初始化 | 不变 |
| rtcqDepth | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| baseAicpuStreamId | 1024 | proc_func | 1024 | dev_info_reg 静态初始化 | 不变 |
| expandStreamRsvTaskNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamSqDepthAdapt | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamAdditionalSqeNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| rsvAicpuStreamNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| maxPhysicalStreamNum | 2016 (=maxAllocStreamNum) | proc_func | 2016 | dev_info_reg 静态初始化 | 不变 |
| maxAllocStreamNum | 2016 | proc_func | 2016 | dev_info_reg 静态初始化 | INI覆盖 |
| rtsqDepth | 4096 | MacroInit默认值 | 4096 | dev_info_reg 静态初始化 | INI覆盖 |
| maxTaskNumPerHugeStream | 0 | proc_func | 0 | dev_info_reg 静态初始化 | INI覆盖 |
| maxAllocHugeStreamNum | 0 | proc_func | DEFAULT(0) | dev_info_reg 静态初始化 | INI覆盖 |
| rtsqReservedTaskNum | - | 不存在 | 0 | dev_info_reg 静态初始化（新增） | 不变 |
| taskPoolSizeFromMacroValue/RtsqDepth | false | dev_info_reg | false | dev_info_reg（字段重命名） | 不变 |

---

### 2.8 dc (CHIP_DC)

| 字段 | 修改前值 | 修改前来源 | 修改后值 | 修改后来源 | 何时变化 |
|------|----------|-----------|----------|-----------|---------|
| maxPersistTaskNum | 32760 | proc_func | 32760 | dev_info_reg 静态初始化 | 不变 |
| maxTaskNumPerStream | 2042 | proc_func | 2042 | dev_info_reg 静态初始化 | INI覆盖 |
| maxSupportTaskNum | 2091008 (=1024\*2042) | proc_func 动态计算 | 2091008 | dev_info_reg 静态（预计算） | 不变 |
| stubEventCount | 1024 | proc_func | 1024 | dev_info_reg 静态初始化 | 不变 |
| maxReportTimeoutCnt | 36 | proc_func | 36 | dev_info_reg 静态初始化 | 不变 |
| rtcqDepth | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| baseAicpuStreamId | 1024 | proc_func | 1024 | dev_info_reg 静态初始化 | 不变 |
| expandStreamRsvTaskNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamSqDepthAdapt | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamAdditionalSqeNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| rsvAicpuStreamNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| maxPhysicalStreamNum | 992 (=maxAllocStreamNum) | proc_func | 992 | dev_info_reg 静态初始化 | 不变 |
| maxAllocStreamNum | 992 | proc_func | 992 | dev_info_reg 静态初始化 | INI覆盖 |
| rtsqDepth | 2048 | proc_func | 2048 | dev_info_reg 静态初始化 | INI覆盖 |
| maxTaskNumPerHugeStream | 0 | proc_func | 0 | dev_info_reg 静态初始化 | INI覆盖 |
| maxAllocHugeStreamNum | 0 | proc_func | DEFAULT(0) | dev_info_reg 静态初始化 | INI覆盖 |
| rtsqReservedTaskNum | - | 不存在 | 0 | dev_info_reg 静态初始化（新增） | 不变 |
| taskPoolSizeFromMacroValue/RtsqDepth | false | dev_info_reg | false | dev_info_reg（字段重命名） | 不变 |

---

### 2.9 kirin9030 (CHIP_KIRIN9030)

| 字段 | 修改前值 | 修改前来源 | 修改后值 | 修改后来源 | 何时变化 |
|------|----------|-----------|----------|-----------|---------|
| maxPersistTaskNum | 15000 | MacroInitDefault | 15000 | dev_info_reg 静态初始化 | 不变 |
| maxTaskNumPerStream | 1018 | MacroInitDefault | 1018 | dev_info_reg 静态初始化 | INI覆盖 |
| maxSupportTaskNum | 65535 (=MAX_UINT16_NUM) | MacroInitDefault | 65535 | dev_info_reg 静态初始化 | 不变 |
| stubEventCount | 512 | MacroInitDefault | 512 | dev_info_reg 静态初始化 | 不变 |
| maxReportTimeoutCnt | 36 | MacroInitDefault | 36 | dev_info_reg 静态初始化 | 不变 |
| rtcqDepth | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| baseAicpuStreamId | 1024 | MacroInitDefault | 1024 | dev_info_reg 静态初始化 | 不变 |
| expandStreamRsvTaskNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamSqDepthAdapt | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamAdditionalSqeNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| rsvAicpuStreamNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| maxPhysicalStreamNum | 56 (=maxAllocStreamNum) | MacroInitDefault | 56 | dev_info_reg 静态初始化 | 不变 |
| maxAllocStreamNum | 56 | MacroInitDefault | 56 | dev_info_reg 静态初始化 | INI覆盖 |
| rtsqDepth | 4096 | MacroInit默认值 | 4096 | dev_info_reg 静态初始化 | INI覆盖 |
| maxTaskNumPerHugeStream | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | INI覆盖 |
| maxAllocHugeStreamNum | 0 | 未设置 | DEFAULT(0) | dev_info_reg 静态初始化 | INI覆盖 |
| rtsqReservedTaskNum | - | 不存在 | 0 | dev_info_reg 静态初始化（新增） | 不变 |
| taskPoolSizeFromMacroValue/RtsqDepth | true | dev_info_reg | true | dev_info_reg（字段重命名） | 不变 |

**特殊说明**: 修改前该平台无 `proc_func` 文件，使用 `MacroInitDefault` 默认值。修改后 `devPropsUpdateFunc` 为 `nullptr`。

---

### 2.10 kirinx90 (CHIP_KIRINX90)

与 kirin9030 完全一致，所有字段值相同。修改前同样无 `proc_func` 文件，使用 `MacroInitDefault`。

---

### 2.11 mc62cm12a (CHIP_MC62CM12A)

| 字段 | 修改前值 | 修改前来源 | 修改后值 | 修改后来源 | 何时变化 |
|------|----------|-----------|----------|-----------|---------|
| maxPersistTaskNum | 32760 | proc_func | 32760 | dev_info_reg 静态初始化 | 不变 |
| maxTaskNumPerStream | 4054 (=4089-35) | proc_func 动态计算 | 4054 | dev_info_reg 静态（预计算） | INI覆盖时重新计算 |
| maxSupportTaskNum | 2000000 | proc_func | 2000000 | dev_info_reg 静态初始化 | 不变 |
| stubEventCount | 512 | proc_func | 512 | dev_info_reg 静态初始化 | 不变 |
| maxReportTimeoutCnt | 1 | proc_func (MDC常量) | 1 | dev_info_reg 静态初始化 | 不变 |
| rtcqDepth | 1024 | proc_func | 1024 | dev_info_reg 静态初始化 | 不变 |
| baseAicpuStreamId | 1024 | proc_func | 1024 | dev_info_reg 静态初始化 | 不变 |
| expandStreamRsvTaskNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamSqDepthAdapt | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamAdditionalSqeNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| rsvAicpuStreamNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| maxPhysicalStreamNum | 159 (=maxAllocStreamNum) | proc_func | 159 | dev_info_reg 静态初始化 | 不变 |
| maxAllocStreamNum | 159 | proc_func | 159 | dev_info_reg 静态初始化 | INI覆盖 |
| rtsqDepth | 4089 | proc_func | 4089 | dev_info_reg 静态初始化 | INI覆盖 |
| maxTaskNumPerHugeStream | 0 | proc_func | 0 | dev_info_reg 静态初始化 | INI覆盖 |
| maxAllocHugeStreamNum | 0 | proc_func | DEFAULT(0) | dev_info_reg 静态初始化 | INI覆盖 |
| rtsqReservedTaskNum | - | 不存在 | 35 | dev_info_reg 静态初始化（新增） | 不变 |
| taskPoolSizeFromMacroValue/RtsqDepth | true | dev_info_reg | true | dev_info_reg（字段重命名） | 不变 |

---

### 2.12 mini (CHIP_MINI)

| 字段 | 修改前值 | 修改前来源 | 修改后值 | 修改后来源 | 何时变化 |
|------|----------|-----------|----------|-----------|---------|
| maxPersistTaskNum | 65535 | proc_func | 65535 | dev_info_reg 静态初始化 | 不变 |
| maxTaskNumPerStream | 65500 | proc_func | 65500 | dev_info_reg 静态初始化 | INI覆盖 |
| maxSupportTaskNum | 2000000 | proc_func | 2000000 | dev_info_reg 静态初始化 | 不变 |
| stubEventCount | 1024 | proc_func | 1024 | dev_info_reg 静态初始化 | 不变 |
| maxReportTimeoutCnt | 36 | proc_func | 36 | dev_info_reg 静态初始化 | 不变 |
| rtcqDepth | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| baseAicpuStreamId | 1024 | proc_func | 1024 | dev_info_reg 静态初始化 | 不变 |
| expandStreamRsvTaskNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamSqDepthAdapt | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamAdditionalSqeNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| rsvAicpuStreamNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| maxPhysicalStreamNum | 992 (=maxAllocStreamNum) | proc_func | 992 | dev_info_reg 静态初始化 | 不变 |
| maxAllocStreamNum | 992 | proc_func | 992 | dev_info_reg 静态初始化 | INI覆盖 |
| rtsqDepth | 4096 | MacroInit默认值 | 4096 | dev_info_reg 静态初始化 | INI覆盖 |
| maxTaskNumPerHugeStream | 0 | proc_func | 0 | dev_info_reg 静态初始化 | INI覆盖 |
| maxAllocHugeStreamNum | 0 | proc_func | DEFAULT(0) | dev_info_reg 静态初始化 | INI覆盖 |
| rtsqReservedTaskNum | - | 不存在 | 0 | dev_info_reg 静态初始化（新增） | 不变 |
| taskPoolSizeFromMacroValue/RtsqDepth | false | dev_info_reg | false | dev_info_reg（字段重命名） | 不变 |

---

### 2.13 mini_v3 (CHIP_MINI_V3)

| 字段 | 修改前值 | 修改前来源 | 修改后值 | 修改后来源 | 何时变化 |
|------|----------|-----------|----------|-----------|---------|
| maxPersistTaskNum | 65535 | proc_func | 65535 | dev_info_reg 静态初始化 | 不变 |
| maxTaskNumPerStream | 2010 | proc_func | 2010 | dev_info_reg 静态初始化 | INI覆盖 |
| maxSupportTaskNum | 2000000 | proc_func | 2000000 | dev_info_reg 静态初始化 | 不变 |
| stubEventCount | 65536 | proc_func | 65536 | dev_info_reg 静态初始化 | 不变 |
| maxReportTimeoutCnt | 360 | proc_func (STARS常量) | 360 | dev_info_reg 静态初始化 | 不变 |
| rtcqDepth | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| baseAicpuStreamId | 1024 | proc_func | 1024 | dev_info_reg 静态初始化 | 不变 |
| expandStreamRsvTaskNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamSqDepthAdapt | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamAdditionalSqeNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| rsvAicpuStreamNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| maxPhysicalStreamNum | 480 (=maxAllocStreamNum) | proc_func | 480 | dev_info_reg 静态初始化 | 不变 |
| maxAllocStreamNum | 480 | proc_func | 480 | dev_info_reg 静态初始化 | INI覆盖 |
| rtsqDepth | 2048 | proc_func | 2048 | dev_info_reg 静态初始化 | INI覆盖 |
| maxTaskNumPerHugeStream | 0 | proc_func | 0 | dev_info_reg 静态初始化 | INI覆盖 |
| maxAllocHugeStreamNum | 0 | proc_func | DEFAULT(0) | dev_info_reg 静态初始化 | INI覆盖 |
| rtsqReservedTaskNum | - | 不存在 | 0 | dev_info_reg 静态初始化（新增） | 不变 |
| taskPoolSizeFromMacroValue/RtsqDepth | false | dev_info_reg | false | dev_info_reg（字段重命名） | 不变 |

---

### 2.14 nano (CHIP_NANO)

与 kirin9030 / kirinx90 完全一致。修改前无 `proc_func` 文件，使用 `MacroInitDefault` 默认值。唯一差别是 `taskPoolSizeFromRtsqDepth = false`（kirin9030/kirinx90 为 true）。

| 字段 | 修改前值 | 修改后值 | 差异 |
|------|----------|---------|------|
| 所有迁移字段 | 同 kirin9030 | 同 kirin9030 | 无 |
| taskPoolSizeFromRtsqDepth | false | false | 无 |

---

### 2.15 tiny (CHIP_5612)

| 字段 | 修改前值 | 修改前来源 | 修改后值 | 修改后来源 | 何时变化 |
|------|----------|-----------|----------|-----------|---------|
| maxPersistTaskNum | 65535 | proc_func | 65535 | dev_info_reg 静态初始化 | 不变 |
| maxTaskNumPerStream | 2010 | proc_func | 2010 | dev_info_reg 静态初始化 | INI覆盖 |
| maxSupportTaskNum | 2000000 | proc_func | 2000000 | dev_info_reg 静态初始化 | 不变 |
| stubEventCount | 1024 | proc_func | 1024 | dev_info_reg 静态初始化 | 不变 |
| maxReportTimeoutCnt | 360 | proc_func (STARS常量) | 360 | dev_info_reg 静态初始化 | 不变 |
| rtcqDepth | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| baseAicpuStreamId | 1024 | proc_func | 1024 | dev_info_reg 静态初始化 | 不变 |
| expandStreamRsvTaskNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamSqDepthAdapt | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| expandStreamAdditionalSqeNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| rsvAicpuStreamNum | 0 | 未设置 | 0 | dev_info_reg 静态初始化 | 不变 |
| maxPhysicalStreamNum | 480 (=maxAllocStreamNum) | proc_func | 480 | dev_info_reg 静态初始化 | 不变 |
| maxAllocStreamNum | 480 | proc_func | 480 | dev_info_reg 静态初始化 | INI覆盖 |
| rtsqDepth | 2048 | proc_func | 2048 | dev_info_reg 静态初始化 | INI覆盖 |
| maxTaskNumPerHugeStream | 0 | proc_func | 0 | dev_info_reg 静态初始化 | INI覆盖 |
| maxAllocHugeStreamNum | 0 | proc_func | DEFAULT(0) | dev_info_reg 静态初始化 | INI覆盖 |
| rtsqReservedTaskNum | - | 不存在 | 0 | dev_info_reg 静态初始化（新增） | 不变 |
| taskPoolSizeFromMacroValue/RtsqDepth | false | dev_info_reg | false | dev_info_reg（字段重命名） | 不变 |

---

### 2.16 mc32dm11a (CHIP_MC32DM11A) ⚠️ 待适配

> **当前状态**: 该平台的 `dev_info_proc_func.cc` 仍使用旧 `macroInitFunc(rtSocType_t, RtMacroValue&)` 模式，`dev_info_reg.cc` 未添加迁移字段。需要完成以下适配：
> 1. 在 `dev_info_reg.cc` 的 `CHIP_MC32DM11A_PROPERTIES` 中添加 16 个迁移字段
> 2. 将 `dev_info_proc_func.cc` 迁移到 `devPropsUpdateFunc` 模式或删除（若无动态逻辑）

**旧代码中的值**（来自 `config/mc32dm11a/dev_info_proc_func.cc` 的 `MacroInitMC32DM11A`）：

| 字段 | 旧值 | 旧来源 | 迁移目标值 | 备注 |
|------|------|--------|-----------|------|
| maxPersistTaskNum | 32760 | proc_func | 32760 | 待注册到 dev_info_reg |
| maxTaskNumPerStream | 4054 (=4089-35) | proc_func 动态计算 | 4054 | 待注册，rtsqReservedTaskNum=35 |
| maxSupportTaskNum | 2000000 | proc_func | 2000000 | 待注册 |
| stubEventCount | 512 | proc_func | 512 | 待注册 |
| maxReportTimeoutCnt | 1 | proc_func (MDC常量) | 1 | 待注册 |
| rtcqDepth | 1024 | proc_func | 1024 | ⚠️ dev_info_reg.cc 中 cqeDepth 已有 1024，需确认是否冲突 |
| baseAicpuStreamId | 1024 | proc_func | 1024 | 待注册 |
| expandStreamRsvTaskNum | 0 | 未设置 | 0 | 待注册 |
| expandStreamSqDepthAdapt | 0 | 未设置 | 0 | 待注册 |
| expandStreamAdditionalSqeNum | 0 | 未设置 | 0 | 待注册 |
| rsvAicpuStreamNum | 0 | 未设置 | 0 | 待注册 |
| maxPhysicalStreamNum | 159 (=maxAllocStreamNum) | proc_func | 159 | 待注册 |
| maxAllocStreamNum | 159 | proc_func | 159 | 待注册 |
| rtsqDepth | 4089 | proc_func | 4089 | 待注册 |
| maxTaskNumPerHugeStream | 0 | proc_func | 0 | 待注册 |
| rtsqReservedTaskNum | - | 不存在 | 35 | 新增字段，待注册 |

**旧代码中的已删除字段**：
- maxSinkTaskNum = 1000000
- pctraceFileHead = 32
- pctraceFileLength = (4\*1024)+6 = 4102
- maxModelNum = 256

---

### 2.17 bs9sx1a / xpu ⚠️ 待适配

这两个平台的 `dev_info_reg.cc` 尚未添加 16 个迁移字段，且没有 `dev_info_proc_func.cc`。需在 `dev_info_reg.cc` 中补充所有迁移字段的默认值。

---

## 三、各平台横向汇总表

### 3.1 迁移字段值汇总（修改后 dev_info_reg.cc 静态值）

| 字段 | 610_lite | 910_96 | 910_B_93 | 950 | adc | as31xm1 | cloud | dc | kirin9030 | kirinx90 | mc62cm12a | mini | mini_v3 | nano | tiny |
|------|---------|--------|----------|-----|-----|---------|-------|----|---------|---------|---------|----|---------|------|------|
| maxPersistTaskNum | 32760 | 60000 | 60000 | 60000 | 32760 | 32760 | 60000 | 32760 | 15000 | 15000 | 32760 | 65535 | 65535 | 15000 | 65535 |
| maxSupportTaskNum | 2000000 | 1000000 | 67108864 | 134215680 | 2000000 | 2000000 | 4182016 | 2091008 | 65535 | 65535 | 2000000 | 2000000 | 2000000 | 65535 | 2000000 |
| stubEventCount | 512 | 131072 | 65536 | 131072 | 1024 | 65536 | 65536 | 1024 | 512 | 512 | 512 | 1024 | 65536 | 512 | 1024 |
| maxReportTimeoutCnt | 1 | 36 | 360 | 36 | 1 | 1 | 36 | 36 | 36 | 36 | 1 | 36 | 360 | 36 | 360 |
| rtcqDepth | 0 | 2049 | 0 | 2049 | 0 | 0 | 0 | 0 | 0 | 0 | 1024 | 0 | 0 | 0 | 0 |
| baseAicpuStreamId | 1024 | 1024 | 2048† | 1024 | 1024 | 1024 | 1024 | 1024 | 1024 | 1024 | 1024 | 1024 | 1024 | 1024 | 1024 |
| expandStreamRsvTaskNum | 0 | 0 | 0 | 8 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| expandStreamSqDepthAdapt | 0 | 0 | 0 | 7 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| expandStreamAdditionalSqeNum | 0 | 0 | 1 | 8 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| rsvAicpuStreamNum | 0 | 0 | 1024 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| maxPhysicalStreamNum | 112 | 2016 | 2038 | 2016 | 255 | 64 | 2016 | 992 | 56 | 56 | 159 | 992 | 480 | 56 | 480 |
| maxAllocStreamNum | 112 | 2016 | 32768 | 65535 | 255 | 64 | 2016 | 992 | 56 | 56 | 159 | 992 | 480 | 56 | 480 |
| rtsqDepth | 4096 | 2049 | 2048 | 2049 | 4096 | 4096 | 4096 | 2048 | 4096 | 4096 | 4089 | 4096 | 2048 | 4096 | 2048 |
| maxTaskNumPerStream | 1024 | 2014 | 2013 | 2014 | 1018 | 4058 | 2042 | 2042 | 1018 | 1018 | 4054 | 65500 | 2010 | 1018 | 2010 |
| maxTaskNumPerHugeStream | 8192 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| rtsqReservedTaskNum | 0 | 35 | 35 | 35 | 0 | 0 | 0 | 0 | 0 | 0 | 35 | 0 | 0 | 0 | 0 |
| taskPoolSizeFromRtsqDepth | false | true | true | true | false | false | false | false | true | true | true | false | false | false | false |

> † 910_B_93 的 `baseAicpuStreamId` 静态值为2048，但 `devPropsUpdateFunc` 可能在运行时将其改为 32768。
>
> **注意**: 上表仅包含已完成迁移的 15 个平台。mc32dm11a、bs9sx1a、xpu 三个平台尚未添加迁移字段，其预期值参见 2.16 和 2.17 节。

### 3.2 已删除字段旧值汇总

| 字段 | 610_lite | 910_96 | 910_B_93 | 950 | adc | as31xm1 | cloud | dc | kirin9030 | kirinx90 | mc62cm12a | mini | mini_v3 | nano | tiny |
|------|---------|--------|----------|-----|-----|---------|-------|----|---------|---------|---------|----|---------|------|------|
| maxSinkTaskNum | 1000000 | 500000 | 67108864 | 134215680 | 1000000 | 1000000 | 4182016 | 2091008 | 15000† | 15000† | 1000000 | 1000000 | 1000000 | 15000† | 1000000 |
| pctraceFileLength | 4102 | 4864 | 4864 | 4864 | 4102 | 4102 | 4864 | 4102 | 4102† | 4102† | 4102 | 4102 | 4102 | 4102† | 4102 |
| pctraceFileHead | 32 | 128 | 128 | 128 | 32 | 32 | 128 | 32 | 32† | 32† | 32 | 32 | 32 | 32† | 32 |
| maxModelNum | 256 | 2048 | 2048 | 2048 | 256 | 64 | 1024 | 1024 | 1024† | 1024† | 256 | 1024 | 2048 | 1024† | 2048 |
| resetMaxModelNum | DEFAULT | DRIVER | DRIVER | - | DEFAULT | DEFAULT | DEFAULT | DEFAULT | DRIVER | DRIVER | - | DEFAULT | DEFAULT | DEFAULT | - |

> † 使用 `MacroInitDefault` 默认值的平台（无 `proc_func` 文件）。

---

## 四、INI覆盖机制对比

### 4.1 修改前（仅部分平台支持）

| 平台 | 是否支持INI覆盖 | 覆盖字段 |
|------|----------------|---------|
| 610_lite | ✅ | maxAllocStreamNum, maxTaskNumPerStream, maxAllocHugeStreamNum, maxTaskNumPerHugeStream |
| adc | ✅ | maxTaskNumPerStream（仅此一个） |
| 其他平台 | ❌ | 无 |

### 4.2 修改后（所有平台统一支持）

所有平台统一通过 `UpdateDevProperties()` → `ParseIniFile()` → `UpdateDevPropertiesFromIniAttrs()` 支持以下字段的INI覆盖：

| INI字段 (SoCInfo节) | 覆盖的DevProperties字段 | 覆盖条件 |
|---------------------|----------------------|---------|
| normal_stream_num | maxAllocStreamNum | INI值非0且与当前值不同 |
| normal_stream_depth | rtsqDepth | INI值非0且与当前值不同 |
| normal_stream_depth | maxTaskNumPerStream | INI值非0时，若 rtsqReservedTaskNum > 0 则为 `normalStreamDepth - rtsqReservedTaskNum`，否则直接使用 normalStreamDepth |
| huge_stream_num | maxAllocHugeStreamNum | INI值非0且与当前值不同 |
| huge_stream_depth | maxTaskNumPerHugeStream | INI值非0且与当前值不同 |

---

## 五、动态调整逻辑对比

### 5.1 修改前：所有动态逻辑在 macroInitFunc 中

| 平台 | 动态逻辑 |
|------|---------|
| 910_B_93 | rtsqDepth 依赖 `FEATURE_TRSDRV_SQ_DEVICE_MEM_PRIORITY`；baseAicpuStreamId 依赖 `FEATURE_TRSDRV_SQ_SUPPORT_DYNAMIC_BIND` |
| 610_lite | maxAllocStreamNum 等依赖 INI 文件 |
| adc | maxTaskNumPerStream 依赖 INI 文件 |
| 其他平台 | 无动态逻辑 |

### 5.2 修改后：静态默认 + 可选动态调整

| 平台 | devPropsUpdateFunc | 动态逻辑 | 状态 |
|------|-------------------|---------|------|
| 910_B_93 | `UpdateDevProps910B` | 仅保留 baseAicpuStreamId 的驱动特性查询（`FEATURE_TRSDRV_SQ_SUPPORT_DYNAMIC_BIND`），若支持则改为 32768 | ✅ 已迁移 |
| mc32dm11a | `MacroInitMC32DM11A`（旧模式） | ⚠️ 仍使用旧 `macroInitFunc` 模式，未迁移到 `devPropsUpdateFunc` | ❌ 待适配 |
| bs9sx1a | - | `dev_info_reg.cc` 尚未添加迁移字段 | ❌ 待适配 |
| xpu | - | `dev_info_reg.cc` 尚未添加迁移字段 | ❌ 待适配 |
| 其他已迁移平台 | `nullptr` | 无动态调整，所有值在编译期确定 | ✅ 已迁移 |

**⚠️ 注意**:
1. 910_B_93 平台修改前的 `FEATURE_TRSDRV_SQ_DEVICE_MEM_PRIORITY` 特性判断（影响 rtsqDepth 和 maxTaskNumPerStream）已被移除，修改后静态假设 rtsqDepth = 2048（即默认支持设备内存优先）。
2. mc32dm11a 的 `dev_info_proc_func.cc`（`config/mc32dm11a/dev_info_proc_func.cc`）仍引用已删除的 `RtMacroValue` 结构和 `macroInitFunc` 类型，需迁移到新的 `devPropsUpdateFunc` 模式或删除。
3. mc32dm11a 的 `dev_info_reg.cc` 未包含 16 个迁移字段（maxPersistTaskNum 等），需补充注册。

---

## 六、全局变量访问方式变更

### 6.1 修改前

```cpp
// 直接访问全局静态变量
Runtime::macroValue_.baseAicpuStreamId
Runtime::macroValue_.maxAllocStreamNum
Runtime::macroValue_.rsvAicpuStreamNum
// ... 等
```

### 6.2 修改后

```cpp
// 通过 DevInfoManage 按芯片类型查询
DevProperties props;
GET_DEV_PROPERTIES(chipType, props);
props.baseAicpuStreamId
props.maxAllocStreamNum
props.rsvAicpuStreamNum
// ... 等
```

**优势**: 支持多芯片类型并存场景，属性按芯片隔离管理。
