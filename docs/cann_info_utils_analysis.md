# cann_info_utils.cpp 函数分析

## 文件路径
`D:\runtime\runtime\src\acl\utils\cann_info_utils.cpp`

## 概述
该文件实现了 CANN 信息工具类 `CannInfoUtils`，用于查询和管理 CANN 环境的属性信息，包括版本信息、NPU 特性支持等。

---

## 函数功能分析

### 1. GetAttributeList (44-54行)
**功能**: 获取当前 CANN 环境支持的属性列表

**参数**:
- `cannAttr`: 输出参数，返回属性数组指针
- `num`: 输出参数，返回属性数量

**返回值**: `aclError` - 成功返回 ACL_SUCCESS

**说明**: 返回所有可用属性的枚举值和数量

---

### 2. GetAttribute (56-71行)
**功能**: 获取指定属性的可用性

**参数**:
- `cannAttr`: 输入参数，要查询的属性枚举值
- `value`: 输出参数，返回属性可用性（0=不可用，1=可用）

**返回值**: `aclError` - 成功返回 ACL_SUCCESS，参数错误返回 ACL_ERROR_INVALID_PARAM

**说明**: 查询特定 CANN 属性在当前环境中是否可用

---

### 3. Initialize (73-110行)
**功能**: 初始化 CANN 信息工具（单例模式，线程安全）

**返回值**: `aclError` - 成功返回 ACL_SUCCESS

**执行流程**:
1. 获取配置文件路径和安装路径
2. 解析 `swFeatureList.json` 获取属性配置信息
3. 解析运行时版本信息
4. 检查并更新各属性的可用性

**说明**: 使用互斥锁保证线程安全，只初始化一次

---

### 4. GetConfigInstallPath (112-129行)
**功能**: 通过 `libascendcl.so` 路径推导配置文件和安装路径

**返回值**: `aclError` - 成功返回 ACL_SUCCESS

**说明**:
- 通过 `file_utils::GetSoRealPath` 获取动态库路径
- 从库路径向上推导出配置文件路径 `swConfigPath_`
- 推导出默认安装路径 `defaultInstallPath_`

---

### 5. ParseVersionInfo (131-153行)
**功能**: 从版本信息文件中解析版本字符串

**参数**:
- `path`: 版本信息文件路径
- `version`: 输出参数，返回解析后的版本值

**返回值**: `aclError` - 成功返回 ACL_SUCCESS

**说明**:
- 读取 `version.info` 文件
- 查找包含 "Version=" 的行
- 提取版本号并调用 `ParseVersionValue` 转换

---

### 6. ParseVersionValue (155-167行)
**功能**: 将版本字符串转换为整数

**参数**:
- `str`: 版本字符串（如 "7.0"）
- `value`: 输出参数，返回转换后的整数值

**返回值**: `aclError` - 成功返回 ACL_SUCCESS

**转换规则**: `version = 1000 * major + 10 * minor`
- "7.0" → 7000
- "7.1" → 7010

---

### 7. MatchVersionInfo (169-176行)
**功能**: 检查当前版本是否满足最低版本要求

**参数**:
- `configCannInfo`: 配置的 CANN 信息

**返回值**: `bool` - 满足返回 true，否则返回 false

**说明**:
- 如果配置未设置最低版本要求，直接返回 true
- 比较当前运行时版本是否 >= 配置的最低版本

---

### 8. CheckNPUFeatures (178-195行)
**功能**: 通过 `rtGetSocSpec` 查询 NPU 芯片特性支持情况

**参数**:
- `configInfo`: 配置信息（包含 socSpecLabel 和 socSpecKey）

**返回值**: `bool` - 支持返回 true，否则返回 false

**说明**:
- 如果 label 或 key 为空，说明特性与芯片无关，返回 true
- 调用 `rtGetSocSpec` 查询芯片规格
- 返回值为 "1" 表示支持

---

### 9. CheckAndUpdateAttrAvailability (197-208行)
**功能**: 遍历所有属性，检查版本和 NPU 特性，更新可用性

**说明**:
- 遍历 `attrToCannInfo_` 中的所有属性
- 对每个属性调用 `MatchVersionInfo` 和 `CheckNPUFeatures`
- 如果都满足，标记为可用并添加到 `attrArray_`

---

## 调用关系图

```
GetAttributeList → Initialize
GetAttribute → Initialize

Initialize → GetConfigInstallPath
          → JsonParser::GetAttrConfigFromFile (外部)
          → ParseVersionInfo
          → CheckAndUpdateAttrAvailability

ParseVersionInfo → ParseVersionValue

CheckAndUpdateAttrAvailability → MatchVersionInfo
                          → CheckNPUFeatures
                          → rtGetSocSpec (外部)
```

---

## 初始化流程

```
Initialize()
  │
  ├─ GetConfigInstallPath()
  │   └─ 获取 libascendcl.so 路径
  │       └─ 推导配置文件路径和安装路径
  │
  ├─ JsonParser::GetAttrConfigFromFile()
  │   └─ 解析 swFeatureList.json
  │       └─ 填充 attrToCannInfo_
  │
  ├─ ParseVersionInfo()
  │   └─ 读取 version.info 文件
  │       └─ ParseVersionValue()
  │           └─ 转换版本号为整数
  │
  └─ CheckAndUpdateAttrAvailability()
      ├─ MatchVersionInfo() - 检查版本要求
      └─ CheckNPUFeatures() - 检查 NPU 特性
          └─ rtGetSocSpec() - 查询芯片规格
```

---

## 静态成员变量

| 变量名 | 类型 | 说明 |
|--------|------|------|
| `mutex_` | `std::mutex` | 互斥锁，保证线程安全 |
| `initFlag_` | `bool` | 初始化标志位 |
| `currentRuntimeVersion_` | `int32_t` | 当前运行时版本 |
| `swConfigPath_` | `std::string` | 软件配置文件路径 |
| `defaultInstallPath_` | `std::string` | 默认安装路径 |
| `attrArray_` | `aclCannAttr[]` | 可用属性数组 |
| `attrNum_` | `size_t` | 可用属性数量 |
| `attrToCannInfo_` | `std::map` | 属性到 CANN 信息的映射 |

---

## 配置文件路径

### 单元测试环境
- `SW_CONFIG_FILE`: `tmp_run_data/ascendcl_config/swFeatureList.json`
- `RUNTIME_VERSION_PATH`: `tests/tmp_run_data/share/info/runtime/version.info`

### 正式环境
- `SW_CONFIG_FILE`: `data/ascendcl_config/swFeatureList.json`
- `RUNTIME_VERSION_PATH`: `share/info/runtime/version.info`

---

## 支持的 CANN 属性

| 属性枚举 | 名称 | SoCInfo Label | SoCInfo Key |
|----------|------|---------------|-------------|
| `ACL_CANN_ATTR_INF_NAN` | INF_NAN | SoCInfo | support_inf_nan |
| `ACL_CANN_ATTR_BF16` | BF16 | SoCInfo | support_bf16 |
| `ACL_CANN_ATTR_JIT_COMPILE` | JIT_COMPILE | - | - |
