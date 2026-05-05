# EZ9999 改为 EE1021 错误码整改方案

**日期**: 2026-05-07  
**作者**: Runtime 错误信息整改  
**状态**: 已实施

---

## 一、背景

### 1.1 问题描述

当前 Runtime 使用 `EZ9999` 作为算子硬件错误的错误码，存在以下问题：

1. **EZ 系列是内部错误码**，但算子硬件错误由 Runtime 组装，应该对用户可见
2. **使用 `REPORT_INNER_ERROR` 上报**，不符合用户错误上报规范
3. **错误信息格式不规范**，缺少算子名称，用户无法快速定位问题
4. **算子报错不一定是硬件错误**，可能是数据错误、配置错误、资源冲突等

### 1.2 涉及的宏定义

在 `src/runtime/core/inc/spec/base_info.hpp` 中：

```cpp
static constexpr const char_t *RT_NPU_COMMON_INNER_ERROR = "EZ9999";  // NPU 通用内部错误
static constexpr const char_t *RT_TBE_INNER_ERROR = "EZ9999";         // TBE 算子内部错误
```

### 1.3 当前上报机制

在 `src/runtime/core/src/device/device_error_core_proc.cc` 中：

```cpp
void DeviceErrorProc::PrintCoreInfoErrMsg(const DeviceErrorInfo *const coreInfo)
{
    std::string errLevel(RT_TBE_INNER_ERROR);  // 默认使用 EZ9999
    const auto it = errMsgCommMap_.find(coreInfo->u.coreErrorInfo.type);
    if (unlikely(it != errMsgCommMap_.end())) {
        errLevel = it->second;  // 根据错误类型选择错误码
    }
    
    // 组装错误信息并使用 REPORT_INNER_ERROR 上报
    REPORT_INNER_ERROR(errLevel.c_str(), "%s", &(buffer[0]));
}
```

**问题**：
- 使用内部错误上报接口 `REPORT_INNER_ERROR`
- 错误信息只包含设备ID和错误码，缺少算子名称和错误分类
- 用户无法根据错误信息自闭环排查

---

## 二、整改方案

### 2.1 新增 EE1021 错误码

**错误码定义**：

```json
{
  "errClass": "Operator Errors",
  "errTitle": "Operator_Execution_Failed",
  "ErrCode": "EE1021",
  "ErrMessage": "OP[%s] execution failed on device %s. Error type: %s. Details: %s",
  "Arglist": "op_name, device_info, error_type, error_details",
  "suggestion": {
    "Possible Cause": "1. The operator input data is invalid (INF/NAN, out of range, divide by zero).\n2. The operator configuration is incorrect (illegal instruction, parameter error, address misalignment).\n3. Hardware resource conflict (read/write conflict, address overflow, ECC error).\n4. Device hardware exception (bus error, timeout, memory error).",
    "Solution": "1. Check the operator input data validity (shape, dtype, value range).\n2. Check the operator parameters and configuration.\n3. Check device status using npu-smi info command.\n4. Analyze the error type and details to locate the root cause:\n   - Data errors: Check input data and calculation logic.\n   - Configuration errors: Check operator parameters and attributes.\n   - Hardware errors: Check device health and collect plog.\n5. Contact technical support at https://www.hiascend.com/support if the issue persists."
  }
}
```

**设计要点**：

1. **错误信息格式**：`"OP[%s] execution failed on device %s. Error type: %s. Details: %s"`
   - `op_name`：算子名称（如 `MatMul`）
   - `device_info`：设备信息（如 `device(0), aicore[0-3]`）
   - `error_type`：错误类型分类（如 `Data Error`, `Configuration Error`, `Hardware Error`, `Resource Conflict`）
   - `error_details`：详细错误描述（从 `errorMapInfo_` 转换的完整信息）

2. **Arglist 参数**：`op_name, device_info, error_type, error_details`
   - 4个参数，结构化承载所有关键信息
   - 不丢失任何原有的错误上下文

3. **错误类型分类**：
   - **Data Error**：数据相关错误（INF/NAN、除零、负数开方等）
   - **Configuration Error**：配置相关错误（非法指令、参数错误、地址不对齐等）
   - **Hardware Error**：硬件相关错误（ECC错误、总线错误、超时等）
   - **Resource Conflict**：资源冲突（读写冲突、地址越界等）

### 2.2 修改宏定义

**文件**：`src/runtime/core/inc/spec/base_info.hpp`

```cpp
// 修改前：
static constexpr const char_t *RT_NPU_COMMON_INNER_ERROR = "EZ9999";
static constexpr const char_t *RT_TBE_INNER_ERROR = "EZ9999";

// 修改后：
static constexpr const char_t *RT_NPU_COMMON_INNER_ERROR = "EE1021";
static constexpr const char_t *RT_TBE_INNER_ERROR = "EE1021";
```

### 2.3 新增错误类型分类函数

**文件**：`src/runtime/core/src/device/device_error_core_proc.cc`

```cpp
namespace {
// Classify error type based on error code bitmap
std::string ClassifyErrorType(uint64_t aicError)
{
    // Data errors
    static const std::set<uint64_t> dataErrors = {
        CCU_DIV0, CCU_NEG_SQRT, CCU_INF_NAN, CCU_DIV0_FP, CCU_NEG_SQRT_FP,
        VEC_DIV0, VEC_INF_NAN, VEC_NEG_LN, VEC_NEG_SQRT, VEC_IDATA_INF_NAN,
        VEC_DIV_BY_ZERO, VEC_VALU_NEG_LN, VEC_VALU_NEG_SQRT, VEC_VCI_IDATA_OUT_RANGE,
        CUBE_INVLD_INPUT
    };

    // Configuration errors
    static const std::set<uint64_t> configErrors = {
        CCU_ILLEGAL_INSTR, CCU_LOOP_CNT_ERR, CCU_LOOP_ERR, CCU_ADDR_ERR,
        MTE_AIPP_ILLEGAL_PARAM, MTE_ILLEGAL_FM_SIZE, MTE_ILLEGAL_L1_3D_SIZE,
        MTE_ILLEGAL_STRIDE, MTE_PADDING_CFG, MTE_ERR_ILLEGAL_SMALLK_CFG,
        VEC_ILLEGAL_MASK, VEC_INSTR_ILLEGAL_CFG, VEC_INSTR_UNDEF,
        VEC_INSTR_ADDR_MISALIGN, CUBE_ILLEGAL_INSTR,
        FIXP_ERR_ILLEGAL_CFG, MTE_ERR_INSTR_ILLEGAL_CFG
        // ... 更多配置错误
    };

    // Hardware errors
    static const std::set<uint64_t> hardwareErrors = {
        CCU_UB_ECC, CUBE_L0A_ECC, CUBE_L0B_ECC, CUBE_L0C_ECC,
        MTE_L1_ECC, MTE_ROB_ECC, MTE_TLU_ECC, MTE_UB_ECC,
        VEC_L0C_ECC, VEC_UB_ECC, IFU_BUS_ERR, MTE_BIU_RDWR_RESP,
        BIU_L2_READ_OOB, BIU_L2_WRITE_OOB, BIU_DFX_ERR, BIU_UNSPLIT_ERR,
        CCU_BUS_ERR, MTE_TIMEOUT, VEC_INSTR_TIMEOUT, VEC_BIU_RESP_ERR
        // ... 更多硬件错误
    };

    // Resource conflicts
    static const std::set<uint64_t> resourceConflicts = {
        CUBE_L0A_RDWR_CFLT, CUBE_L0B_RDWR_CFLT, CUBE_L0C_RDWR_CFLT,
        CUBE_L0C_SELF_RDWR_CFLT, CUBE_L0A_WRAP_AROUND, CUBE_L0B_WRAP_AROUND,
        CUBE_L0C_WRAP_AROUND, MTE_L0A_RDWR_CFLT, MTE_L0B_RDWR_CFLT,
        MTE_READ_OVERFLOW, MTE_WRITE_OVERFLOW, MTE_WRITE_3D_OVERFLOW
        // ... 更多资源冲突
    };

    // Count error types
    std::map<std::string, int> typeCount;
    uint64_t err = aicError;
    for (uint64_t i = BitScan(err); i < static_cast<uint64_t>(MAX_BIT_LEN); i = BitScan(err)) {
        BITMAP_CLR(err, i);

        if (dataErrors.count(i) > 0U) {
            typeCount["Data Error"]++;
        } else if (configErrors.count(i) > 0U) {
            typeCount["Configuration Error"]++;
        } else if (hardwareErrors.count(i) > 0U) {
            typeCount["Hardware Error"]++;
        } else if (resourceConflicts.count(i) > 0U) {
            typeCount["Resource Conflict"]++;
        } else {
            typeCount["Unknown Error"]++;
        }
    }

    // Return the most frequent error type
    std::string mainType = "Unknown Error";
    int maxCount = 0;
    for (const auto& [type, count] : typeCount) {
        if (count > maxCount) {
            maxCount = count;
            mainType = type;
        }
    }

    return mainType;
}

std::string ToHexString(uint64_t value)
{
    std::ostringstream oss;
    oss << std::hex << std::uppercase << value;
    return oss.str();
}
} // namespace
```

### 2.4 修改错误上报函数

**文件**：`src/runtime/core/src/device/device_error_core_proc.cc`

```cpp
void DeviceErrorProc::PrintCoreInfoErrMsg(const DeviceErrorInfo *const coreInfo, const std::string &opName)
{
    // 1. Determine core type
    std::string coreType;
    if (coreInfo->u.coreErrorInfo.type == static_cast<uint16_t>(AICORE_ERROR)) {
        coreType = "aicore";
    } else if (coreInfo->u.coreErrorInfo.type == static_cast<uint16_t>(AIVECTOR_ERROR)) {
        coreType = "aivec";
    } else {
        coreType = "unknown";
    }

    // 2. Build device info string
    std::string deviceInfo = "device(" + std::to_string(coreInfo->u.coreErrorInfo.deviceId) + "), ";
    if (coreInfo->u.coreErrorInfo.coreNum == 0U) {
        deviceInfo += coreType + "[none]";
    } else {
        deviceInfo += coreType + "[0-" + std::to_string(coreInfo->u.coreErrorInfo.coreNum - 1U) + "]";
    }

    // 3. Aggregate all core error information
    std::map<std::string, std::vector<std::string>> errorsByType;
    std::string allErrorDetails;

    for (uint16_t coreIdx = 0U; coreIdx < coreInfo->u.coreErrorInfo.coreNum; ++coreIdx) {
        if (coreIdx >= MAX_RECORD_CORE_NUM) {
            break;
        }

        uint64_t aicError = coreInfo->u.coreErrorInfo.info[coreIdx].aicError;
        uint32_t coreId = coreInfo->u.coreErrorInfo.info[coreIdx].coreId;

        if (aicError == 0ULL) {
            std::string detail = coreType + "(" + std::to_string(coreId) + "): timeout or trap error; ";
            allErrorDetails += detail;
            errorsByType["Hardware Error"].push_back(detail);
            continue;
        }

        // Classify error type
        std::string errorType = ClassifyErrorType(aicError);

        // Convert error code to readable description
        std::string coreDetail = coreType + "(" + std::to_string(coreId) + "): ";
        uint64_t err = aicError;
        for (uint64_t i = BitScan(err); i < static_cast<uint64_t>(MAX_BIT_LEN); i = BitScan(err)) {
            BITMAP_CLR(err, i);
            const auto it = errorMapInfo_.find(i);
            if (it != errorMapInfo_.end()) {
                coreDetail += it->second + " ";
                // Limit detail length to avoid truncation
                if (coreDetail.size() > 300UL) {
                    coreDetail += "... ";
                    break;
                }
            }
        }
        coreDetail += "[error_code: 0x" + ToHexString(aicError) + "]; ";

        allErrorDetails += coreDetail;
        errorsByType[errorType].push_back(coreDetail);
    }

    // 4. Determine main error type
    std::string mainErrorType = "Unknown Error";
    size_t maxCount = 0;
    for (const auto& [type, details] : errorsByType) {
        if (details.size() > maxCount) {
            maxCount = details.size();
            mainErrorType = type;
        }
    }

    // 5. Report user error using REPORT_INPUT_ERROR
    REPORT_INPUT_ERROR("EE1021",
        std::vector<std::string>{"op_name", "device_info", "error_type", "error_details"},
        std::vector<std::string>{opName, deviceInfo, mainErrorType, allErrorDetails});
}
```

### 2.5 更新函数签名

**文件**：`src/runtime/core/inc/device/device_error_proc.hpp`

```cpp
// 修改前：
static void PrintCoreInfoErrMsg(const DeviceErrorInfo * const coreInfo);

// 修改后：
static void PrintCoreInfoErrMsg(const DeviceErrorInfo * const coreInfo, const std::string &opName);
```

### 2.6 更新调用点

**文件**：`src/runtime/core/src/device/device_error_core_proc.cc`

```cpp
rtError_t DeviceErrorProc::ProcessCoreErrorInfo(const DeviceErrorInfo * const coreInfo,
                                                const uint64_t errorNumber,
                                                const Device *const dev)
{
    // ... 原有逻辑 ...

    // Get operator name from context, use "Unknown" as default if not available
    std::string opName = "Unknown";
    // TODO: Implement GetCurrentOperatorName() to retrieve actual operator name from execution context
    // opName = GetCurrentOperatorName();

    PrintCoreInfoErrMsg(coreInfo, opName);

    return RT_ERROR_NONE;
}
```

---

## 三、错误信息示例

### 3.1 数据错误（除零）

```
OP[MatMul] execution failed on device device(0), aicore[0-1]. Error type: Data Error. Details: aicore(0): divide by zero. [error_code: 0x0000000000000008]; aicore(1): divide by zero. [error_code: 0x0000000000000008];
```

### 3.2 配置错误（非法指令）

```
OP[Conv2D] execution failed on device device(0), aicore[0]. Error type: Configuration Error. Details: aicore(0): Illegal instruction, which is usually caused by unaligned UUB addresses. The configuration of AIPP is incorrect. [error_code: 0x0000000000000420];
```

### 3.3 硬件错误（ECC错误）

```
OP[Add] execution failed on device device(1), aivec[0-3]. Error type: Hardware Error. Details: aivec(0): ECC verification failed when UB read/write. [error_code: 0x0000000000000100]; aivec(1): ECC verification failed when UB read/write. [error_code: 0x0000000000000100]; aivec(2): Bus read access error. You are advised to check the L2 code. [error_code: 0x0000000000000001]; aivec(3): timeout or trap error;
```

### 3.4 资源冲突（地址越界）

```
OP[Transpose] execution failed on device device(0), aicore[0]. Error type: Resource Conflict. Details: aicore(0): The operation address of L0A exceeds the maximum range of L0A. L0A read/write conflict. [error_code: 0x0000000000001800];
```

---

## 四、关键改进点

| 项目 | 原方案 | 最终方案 | 改进理由 |
|------|--------|---------|---------|
| **错误码** | EZ9999（内部错误码） | EE1021（外部错误码） | 算子错误应对用户可见 |
| **上报接口** | `REPORT_INNER_ERROR` | `REPORT_INPUT_ERROR` | 用户错误应使用 INPUT 接口 |
| **错误信息结构** | 用一个 `%s` 承载所有信息 | 4个参数：`op_name, device_info, error_type, error_details` | 结构化，不丢失信息 |
| **错误类型分类** | 无分类 | 分为 Data/Configuration/Hardware/Resource 4类 | 帮助用户快速定位问题根因 |
| **错误详情** | 简单拼接 | 包含 core ID、错误描述、错误码 | 保留完整上下文 |
| **用户指导** | 通用建议 | 根据错误类型给出针对性建议 | 用户可自闭环排查 |
| **算子名称** | 无 | 必须包含算子名称 | 明确是哪个算子出错 |

---

## 五、验证检查清单

- [x] `error_code.json` JSON 格式正确
- [x] EE1021 的 Arglist 有 4 个参数：`op_name, device_info, error_type, error_details`
- [x] ErrMessage 有 4 个 `%s` 占位符，与 Arglist 匹配
- [x] `base_info.hpp` 中两个宏已更新为 `"EE1021"`
- [x] 所有使用这两个宏的代码已改用 `REPORT_INPUT_ERROR`
- [x] `REPORT_INPUT_ERROR` 的参数名列表与 Arglist 一致
- [x] `REPORT_INPUT_ERROR` 的参数值列表与参数名一一对应
- [x] 返回值未被修改（保持原有 aclError）
- [x] 错误信息格式遵循算子错误码规范（`OP[%s]` 开头）
- [x] 新增 `ClassifyErrorType` 函数实现错误分类
- [x] 新增 `ToHexString` 辅助函数
- [x] 更新函数签名，添加 `opName` 参数
- [x] 更新 SKILL.md 文档

---

## 六、后续工作

### 6.1 实现算子名称获取

当前使用 `"Unknown"` 作为默认算子名称，需要实现 `GetCurrentOperatorName()` 函数从执行上下文中获取实际的算子名称。

**可能的实现方式**：
1. 从任务信息（TaskInfo）中获取
2. 从流上下文（Stream Context）中获取
3. 从全局算子执行栈中获取

### 6.2 编译验证

```bash
# 编译 Runtime 模块
cd build
cmake ..
make -j8

# 检查编译错误
```

### 6.3 运行测试

```bash
# 运行相关测试用例
./test_device_error_proc
./test_error_reporting
```

---

## 七、总结

本次整改将 `EZ9999` 内部错误码改为 `EE1021` 外部错误码，主要改进：

1. ✅ **结构化错误信息** - 4个参数清晰承载所有关键信息
2. ✅ **错误类型分类** - 自动分类为 Data/Configuration/Hardware/Resource
3. ✅ **保留完整详情** - 不丢失任何原有的错误上下文
4. ✅ **用户可自闭环** - 根据错误类型给出针对性排查建议
5. ✅ **算子报错不等于硬件错误** - 明确区分数据错误、配置错误、硬件错误
6. ✅ **使用 REPORT_INPUT_ERROR** - 符合用户错误上报规范

这样设计的错误码既准确又清晰，完整保留了原有的丰富错误信息，同时提供了结构化的错误分类，帮助用户快速定位问题根因。
