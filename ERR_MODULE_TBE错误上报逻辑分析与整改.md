# ERR_MODULE_TBE 错误上报逻辑分析与整改

## 一、问题发现

### 当前代码存在冲突

在 `src/runtime/core/inc/spec/base_info.hpp` 中发现：

```cpp
// 第308行
static constexpr const char_t *RT_NPU_COMMON_INNER_ERROR = "EE1021";

// 第316行  
static constexpr const char_t *RT_TBE_INNER_ERROR = "EE1021";
```

**问题**：两个不同的错误码常量都定义为 `"EE1021"`，这会导致错误码冲突！

---

## 二、ERR_MODULE_TBE 上报机制分析

### 1. 模块错误码映射

**文件**：`src/runtime/core/inc/base.hpp:165-169`

```cpp
// ERR_MODULE 枚举索引对应错误码
static constexpr const char_t *RT_MODULE_TYPE_TO_ERR_MSG[ERR_MODULE_MAX] = {
    RT_AICPU_INNER_ERROR,      // index 0 (ERR_MODULE_AICPU)      -> E39999
    RT_DRV_INNER_ERROR,        // index 1 (ERR_MODULE_DRV)        -> EL9999
    RT_HCCL_INNER_ERROR,       // index 2 (ERR_MODULE_HCCL)       -> EI9999
    RT_INNER_ERROR,            // index 3 (ERR_MODULE_GE)         -> EE9999
    RT_PROFILE_INNER_ERROR,    // index 4 (ERR_MODULE_PROFILE)    -> EK9999
    RT_TBE_INNER_ERROR,        // index 5 (ERR_MODULE_TBE)        -> EE1021 ⚠️
    RT_SYSTEM_INNER_ERROR,     // index 6 (ERR_MODULE_SYSTEM)     -> EE9999
    RT_INNER_ERROR,            // index 7 (ERR_MODULE_RTS)        -> EE9999
    RT_FE_INNER_ERROR,         // index 8 (ERR_MODULE_FE)         -> E29999
    RT_AICPU_TIMEOUT_ERROR,    // index 9 (ERR_MODULE_AICPU_TIMEOUT) -> E30008
    RT_INVALID_ARGUMENT_ERROR  // index 10 (ERR_MODULE_INVALID_ARGUMENT) -> EE1001
};
```

**ERR_MODULE 枚举定义**：`src/runtime/core/inc/spec/base_info.hpp:254-266`

```cpp
enum ErrModuleType : std::uint8_t {
    ERR_MODULE_AICPU = 0U,
    ERR_MODULE_DRV = 1U,
    ERR_MODULE_HCCL = 2U,
    ERR_MODULE_GE = 3U,
    ERR_MODULE_PROFILE = 4U,
    ERR_MODULE_TBE = 5U,     // TBE算子模块 ⚠️
    ERR_MODULE_SYSTEM = 6U,
    ERR_MODULE_RTS = 7U,
    ERR_MODULE_FE = 8U,
    ERR_MODULE_AICPU_TIMEOUT = 9U,
    ERR_MODULE_INVALID_ARGUMENT = 10U,
    ERR_MODULE_MAX = 11U,
};
```

### 2. RT_LOG_CALL_MSG 上报机制

**文件**：`src/runtime/core/inc/base.hpp:184-188`

```cpp
#define RT_LOG_CALL_MSG(module_type, format, ...) \
    do { \
        RT_LOG(RT_LOG_ERROR, format, ##__VA_ARGS__);               \
        REPORT_CALL_ERROR(RT_MODULE_TYPE_TO_ERR_MSG[(module_type)], format, ##__VA_ARGS__);      \
    } while (false)
```

**执行流程**：
1. 记录 RT_LOG_ERROR 日志
2. 调用 `REPORT_CALL_ERROR`（实际是 `REPORT_INNER_ERROR`）
3. 使用 `RT_MODULE_TYPE_TO_ERR_MSG[(module_type)]` 获取错误码
4. 对于 `ERR_MODULE_TBE` (index=5)，错误码为 `RT_TBE_INNER_ERROR` = "EE1021"

---

## 三、ERR_MODULE_TBE 使用场景分析

### 使用位置统计

通过代码搜索发现 `ERR_MODULE_TBE` 在以下场景使用：

| 文件 | 使用次数 | 主要场景 |
|------|---------|---------|
| device_error_core_proc.cc | 5次 | AI Core硬件错误详细日志 |
| davinci_kernel_task.cc | 11次 | 算子执行后信息记录 |
| device_error_proc_c.cc | 3次 | 设备错误处理 |
| ccu_device_error_proc.cc | 1次 | CCU错误上报 |
| error_code.cc | 17次 | 错误码映射（AICORE/VECTOR异常） |

### 典型使用案例

**案例1：PrintCoreErrorInfo 函数**

`src/runtime/core/src/device/device_error_core_proc.cc:312-329`

```cpp
RT_LOG_CALL_MSG(ERR_MODULE_TBE,
    "The error from device(%hu), serial number is %" PRIu64 ", "
    "there is an error of %s, core id is %" PRIu64 ", "
    "error code = %#" PRIx64 ", dump info: "
    "pc start: %#" PRIx64 ", current: %#" PRIx64 ", "
    "vec error info: %#" PRIx64 ", mte error info: %#" PRIx64 ", "
    "ifu error info: %#" PRIx64 ", ccu error info: %#" PRIx64 ", "
    "cube error info: %#" PRIx64 ", biu error info: %#" PRIx64 ", "
    "aic error mask: %#" PRIx64 ", para base: %#" PRIx64 ", errorStr: %s",
    ...);
```

**上报内容**：
- 设备ID、序列号
- Core类型、Core ID
- 错误码、PC地址、寄存器信息
- 详细的硬件寄存器dump信息

**案例2：错误码映射表**

`src/runtime/core/src/common/error_code.cc:113-304`

```cpp
{TS_ERROR_AICORE_TIMEOUT, RT_ERROR_TSFW_AICORE_TIMEOUT, ERR_MODULE_TBE, "aicore timeout"},
{TS_ERROR_AICORE_EXCEPTION, RT_ERROR_TSFW_AICORE_EXCEPTION, ERR_MODULE_TBE, "aicore exception"},
{TS_ERROR_AICORE_TRAP_EXCEPTION, RT_ERROR_TSFW_AICORE_TRAP_EXCEPTION, ERR_MODULE_TBE, "aicore trap exception"},
{TS_ERROR_VECTOR_CORE_TIMEOUT, RT_ERROR_TSFW_VECTOR_CORE_TIMEOUT, ERR_MODULE_TBE, "vector core timeout"},
{TS_ERROR_VECTOR_CORE_EXCEPTION, RT_ERROR_TSFW_VECTOR_CORE_EXCEPTION, ERR_MODULE_TBE, "vector core exception"},
{TS_ERROR_AICORE_OVERFLOW, RT_ERROR_TSFW_AICORE_OVER_FLOW_FAIL, ERR_MODULE_TBE, "aicore overflow"},
{TS_ERROR_AIVEC_OVERFLOW, RT_ERROR_TSFW_AIVEC_OVER_FLOW_FAIL, ERR_MODULE_TBE, "aivec overflow"},
// ... 等17处映射
```

---

## 四、错误码使用冲突分析

### 当前状态（有问题）

| 错误码常量 | 当前定义 | 使用位置 | 错误码冲突 |
|-----------|---------|---------|-----------|
| RT_NPU_COMMON_INNER_ERROR | **EE1021** | device_error_proc.cc:46-47 | ✅ 与RT_TBE_INNER_ERROR冲突 |
| RT_TBE_INNER_ERROR | **EE1021** | base.hpp:167 | ✅ 与RT_NPU_COMMON_INNER_ERROR冲突 |

### 问题根源

1. **RT_NPU_COMMON_INNER_ERROR** 原本是 `"EZ9999"`（内部错误）
2. **RT_TBE_INNER_ERROR** 原本可能也是 `"EZ9999"`
3. 之前的修改可能将两个错误码都改为 `"EE1021"`，导致冲突

---

## 五、整改方案（修复冲突）

### 方案A：分离错误码（推荐）

**原则**：
- EE1021 专用于 ERR_MODULE_TBE（算子硬件异常）
- RT_NPU_COMMON_INNER_ERROR 使用其他错误码

#### 修改点1：恢复 RT_NPU_COMMON_INNER_ERROR 定义

**文件**：`src/runtime/core/inc/spec/base_info.hpp:308`

**当前代码（错误）**：
```cpp
static constexpr const char_t *RT_NPU_COMMON_INNER_ERROR = "EE1021";  // ❌ 冲突
```

**修改方案1（保持内部错误码）**：
```cpp
static constexpr const char_t *RT_NPU_COMMON_INNER_ERROR = "EZ9999";  // ✅ 保持内部错误
```

**修改方案2（使用新EE错误码）**：
```cpp
static constexpr const char_t *RT_NPU_COMMON_INNER_ERROR = "EE1022";  // ✅ 新增用户错误码
```

#### 修改点2：确保 RT_TBE_INNER_ERROR 定义正确

**文件**：`src/runtime/core/inc/spec/base_info.hpp:316`

**当前代码（已正确）**：
```cpp
static constexpr const char_t *RT_TBE_INNER_ERROR = "EE1021";  // ✅ 保持不变
```

#### 修改点3：在 error_code.json 中新增 EE1022 定义

**文件**：`src/runtime/src/dfx/error_manager/error_code.json`

**插入位置**：EE1021 之后

```json
    {
      "errClass": "RTS Errors",
      "errTitle": "Execution_Error_Device_Hardware_Exception",
      "ErrCode": "EE1022",
      "ErrMessage": "Device hardware exception occurred on device %s. Core list: %s. Error codes: %s.",
      "Arglist": "device_id, core_list, error_codes",
      "suggestion": {
        "Possible Cause": "Device hardware failure or abnormal operation.",
        "Solution": "Collect device logs and contact technical support at https://www.hiascend.com/support."
      }
    },
```

---

### 方案B：合并使用场景（不推荐）

**风险**：
- 将 RT_NPU_COMMON_INNER_ERROR 也映射到 ERR_MODULE_TBE
- 需要修改 device_error_proc.cc 的上报逻辑
- 可能导致错误类型混淆

---

## 六、推荐的完整整改步骤（方案A）

### 步骤1：修复错误码定义冲突

**文件**：`src/runtime/core/inc/spec/base_info.hpp`

```cpp
// 第308行 - 恢复为内部错误码或使用新EE错误码
static constexpr const char_t *RT_NPU_COMMON_INNER_ERROR = "EZ9999";  // 或 "EE1022"

// 第316行 - 保持不变（已正确）
static constexpr const char_t *RT_TBE_INNER_ERROR = "EE1021";
```

### 步骤2：确认 ERR_MODULE_TBE 上报逻辑正确

**文件**：`src/runtime/core/inc/base.hpp:167`

```cpp
static constexpr const char_t *RT_MODULE_TYPE_TO_ERR_MSG[ERR_MODULE_MAX] = {
    ...
    RT_TBE_INNER_ERROR,        // index 5 (ERR_MODULE_TBE) -> EE1021 ✅
    ...
};
```

**确认**：ERR_MODULE_TBE (index=5) 映射到 RT_TBE_INNER_ERROR ("EE1021")

### 步骤3：验证 RT_LOG_CALL_MSG 使用正确

**文件**：多处使用 ERR_MODULE_TBE

**验证点**：
- `RT_LOG_CALL_MSG(ERR_MODULE_TBE, ...)` 会使用错误码 "EE1021"
- 错误信息通过 `REPORT_INNER_ERROR` 上报
- 错误信息为详细的硬件寄存器信息（适合内部调试）

### 步骤4：评估是否需要改为 REPORT_INPUT_ERROR

**判断依据**：

根据 skill 规范的三问判断法：

| 判断维度 | ERR_MODULE_TBE场景 | 结论 |
|---------|-------------------|------|
| 参数来源 | 算子代码/硬件参数 | 混合（用户算子+硬件） |
| 可控性 | 用户可优化算子部分 | ✅ 部分可控 |
| 自闭环 | 需排查算子+技术支持 | 部分闭环 |

**结论**：
- ERR_MODULE_TBE 的错误信息包含详细的硬件寄存器dump（适合内部调试）
- **建议保持使用 REPORT_INNER_ERROR（内部接口）**
- 如果需要用户可见，应提供简化的用户友好错误描述（通过 PrintCoreInfoErrMsg 中已经整改的 REPORT_INPUT_ERROR）

---

## 七、最终整改方案

### 推荐：保持 ERR_MODULE_TBE 使用内部上报

**原因**：
1. ERR_MODULE_TBE 的错误信息为硬件寄存器详细dump（不适合用户直接阅读）
2. 用户错误已通过 PrintCoreInfoErrMsg 中的 REPORT_INPUT_ERROR(EE1021) 上报
3. 避免重复上报相同错误

**整改重点**：
- **修复 RT_NPU_COMMON_INNER_ERROR 与 RT_TBE_INNER_ERROR 的错误码冲突**
- **RT_NPU_COMMON_INNER_ERROR** 改为 "EZ9999" 或新定义 "EE1022"
- **RT_TBE_INNER_ERROR** 保持 "EE1021"（用于 ERR_MODULE_TBE）
- **PrintCoreInfoErrMsg** 中使用 REPORT_INPUT_ERROR(EE1021) 向用户上报

---

## 八、修改影响范围

| 修改项 | 影响范围 | 风险等级 |
|-------|---------|---------|
| base_info.hpp 错误码定义修复 | 低（仅常量定义） | 低 |
| error_code.json 新增 EE1022（可选） | 低（JSON配置） | 低 |
| ERR_MODULE_TBE 上报逻辑保持不变 | 无（仅验证） | 无 |

---

## 九、验证检查清单

1. ✅ 错误码定义不冲突（RT_NPU_COMMON_INNER_ERROR != RT_TBE_INNER_ERROR）
2. ✅ ERR_MODULE_TBE 映射正确（base.hpp:167）
3. ✅ RT_LOG_CALL_MSG(ERR_MODULE_TBE) 使用正确错误码
4. ✅ 用户错误通过 PrintCoreInfoErrMsg 的 REPORT_INPUT_ERROR 上报
5. ✅ 内部调试信息通过 RT_LOG_CALL_MSG(ERR_MODULE_TBE) 记录
6. ✅ 不重复上报相同错误

---

## 十、关键文件路径

| 文件 | 用途 |
|------|------|
| base_info.hpp | 错误码常量定义（修复冲突） |
| base.hpp | ERR_MODULE到错误码的映射 |
| error_code.json | 错误码配置文档 |
| device_error_core_proc.cc | PrintCoreErrorInfo/PrintCoreInfoErrMsg实现 |

---

## 十一、总结

**核心问题**：RT_NPU_COMMON_INNER_ERROR 和 RT_TBE_INNER_ERROR 都定义为 EE1021，导致错误码冲突。

**解决方案**：
1. RT_TBE_INNER_ERROR 保持为 EE1021（用于 ERR_MODULE_TBE）
2. RT_NPU_COMMON_INNER_ERROR 改为 EZ9999 或新增 EE1022
3. ERR_MODULE_TBE 的内部调试日志保持使用 RT_LOG_CALL_MSG
4. 用户错误通过 PrintCoreInfoErrMsg 的 REPORT_INPUT_ERROR(EE1021) 上报

**关键原则**：
- 内部调试信息（硬件寄存器dump）使用内部上报（RT_LOG_CALL_MSG + REPORT_INNER_ERROR）
- 用户友好错误信息使用外部上报（REPORT_INPUT_ERROR）
- 避免错误码定义冲突
- 确保错误码语义清晰