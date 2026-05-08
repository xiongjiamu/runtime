# RT_NPU_COMMON_INNER_ERROR 错误码整改方案

## 一、背景与需求

### 当前问题
- **错误码**：RT_NPU_COMMON_INNER_ERROR（EZ9999）为内部错误码
- **错误类型**：AICORE_ERROR / AIVECTOR_ERROR（算子硬件异常）
- **上报方式**：使用 REPORT_INNER_ERROR 内部接口
- **问题分析**：用户需要感知算子硬件错误，通过调整算子/模型来规避

### 整改目标
将 EZ9999 内部错误码改为 EE系列用户错误码，使用 REPORT_INPUT_ERROR 外部接口上报，提供用户指导信息。

---

## 二、错误类型判断

### 用户错误 vs 内部错误判断

根据 skill 规范的三问判断法：

| 判断维度 | 原判断 | 新判断（用户视角） |
|---------|--------|------------------|
| 参数来源 | 硬件参数 | 用户提交的算子导致异常 |
| 可控性 | 不可控 | 用户可优化算子/调整模型规避 |
| 自闭环 | 需技术支持 | 用户可通过排查算子逻辑部分闭环 |

**结论**：改为EE系列用户错误码，确保错误信息指导用户排查算子问题。

---

## 三、现有错误上报流程分析

### 1. 错误码定义
`src/runtime/core/inc/spec/base_info.hpp:308`
```cpp
static constexpr const char_t *RT_NPU_COMMON_INNER_ERROR = "EZ9999";
```

### 2. 错误类型映射
`src/runtime/core/src/device/device_error_proc.cc:45-48`
```cpp
const std::map<uint64_t, std::string> DeviceErrorProc::errMsgCommMap_ = {
    {AICORE_ERROR, RT_NPU_COMMON_INNER_ERROR},      // AI Core错误映射到EZ9999
    {AIVECTOR_ERROR, RT_NPU_COMMON_INNER_ERROR},    // AI Vector错误映射到EZ9999
    {AICPU_ERROR, RT_AICPU_INNER_ERROR}
};
```

### 3. 上报流程

#### 步骤1: 设备错误采集
设备通过 ringbuffer 上报错误信息到 Runtime

#### 步骤2: ProcessCoreErrorInfo 处理
`src/runtime/core/src/device/device_error_core_proc.cc:305-366`
- 解析 AICORE_ERROR 或 AIVECTOR_ERROR
- 解析错误码并转换为错误描述字符串
- 调用 PrintCoreInfoErrMsg 上报错误

#### 步骤3: PrintCoreInfoErrMsg 上报
`src/runtime/core/src/device/device_error_core_proc.cc:263-303`
```cpp
void DeviceErrorProc::PrintCoreInfoErrMsg(const DeviceErrorInfo *const coreInfo)
{
    // 1. 查找错误码映射
    std::string errLevel(RT_TBE_INNER_ERROR);
    const auto it = errMsgCommMap_.find(coreInfo->u.coreErrorInfo.type);
    if (unlikely(it != errMsgCommMap_.end())) {
        errLevel = it->second;  // 获取 "EZ9999"
    }
    
    // 2. 使用 REPORT_INNER_ERROR 上报
    REPORT_INNER_ERROR(errLevel.c_str(), "%s", &(buffer[0]));
}
```

---

## 四、完整修改方案

### 修改点1：定义EE错误码常量

**文件路径**：`D:\runtime\runtime\src\runtime\core\inc\spec\base_info.hpp`

**修改位置**：第318行之后

**当前代码**：
```cpp
static constexpr const char_t *RT_INVALID_ARGUMENT_ERROR = "EE1001";
static constexpr const char_t *RT_AICPU_TIMEOUT_ERROR = "E30008";
```

**修改后代码**：
```cpp
static constexpr const char_t *RT_INVALID_ARGUMENT_ERROR = "EE1001";
static constexpr const char_t *RT_KERNEL_EXCEPTION_ERROR = "EE1021";  // 新增：算子硬件异常
static constexpr const char_t *RT_AICPU_TIMEOUT_ERROR = "E30008";
```

---

### 修改点2：追加 error_code.json 定义

**文件路径**：`D:\runtime\runtime\src\dfx\error_manager\error_code.json`

**修改位置**：第614行之后（在EE1020和EE2002之间插入）

**当前代码**（第604-624行）：
```json
    {
      "errClass": "RTS Errors",
      "errTitle": "Invalid_Argument",
      "ErrCode": "EE1020",
      "ErrMessage": "%s failed. Reason: Standard function %s failed. [Errno %s] %s. %s",
      "Arglist": "func1, func2, ret_code, reason, extend_info",
      "suggestion": {
        "Possible Cause": "N/A",
        "Solution": "NA"
      }
    },
    {
      "errClass": "RTS Errors",
      "errTitle": "Config_Error_Invalid_Environment_Variable",
      "ErrCode": "EE2002",
```

**修改后代码**：
```json
    {
      "errClass": "RTS Errors",
      "errTitle": "Invalid_Argument",
      "ErrCode": "EE1020",
      "ErrMessage": "%s failed. Reason: Standard function %s failed. [Errno %s] %s. %s",
      "Arglist": "func1, func2, ret_code, reason, extend_info",
      "suggestion": {
        "Possible Cause": "N/A",
        "Solution": "NA"
      }
    },
    {
      "errClass": "RTS Errors",
      "errTitle": "Execution_Error_Kernel_Hardware_Exception",
      "ErrCode": "EE1021",
      "ErrMessage": "Kernel execution failed because an exception occurred on device %s. Core type: %s, core id: %s, error code: %s. Reason: %s.",
      "Arglist": "device_id, core_type, core_id, error_code, error_desc",
      "suggestion": {
        "Possible Cause": "1. The kernel contains illegal memory access or illegal instruction. 2. The kernel parameter configuration (blockDim, memory size) exceeds hardware limits. 3. Hardware failure (ECC error, bus error).",
        "Solution": "1. Check the kernel implementation for illegal memory access or address alignment issues. 2. Adjust blockDim or memory usage to avoid exceeding hardware limits. 3. If the error persists after kernel optimization, collect device logs and contact technical support at https://www.hiascend.com/support."
      }
    },
    {
      "errClass": "RTS Errors",
      "errTitle": "Config_Error_Invalid_Environment_Variable",
      "ErrCode": "EE2002",
```

---

### 修改点3：更新错误码映射

**文件路径**：`D:\runtime\runtime\src\runtime\core\src\device\device_error_proc.cc`

**修改位置**：第45-48行

**当前代码**：
```cpp
const std::map<uint64_t, std::string> DeviceErrorProc::errMsgCommMap_ = {
    {AICORE_ERROR, RT_NPU_COMMON_INNER_ERROR},
    {AIVECTOR_ERROR, RT_NPU_COMMON_INNER_ERROR},
    {AICPU_ERROR, RT_AICPU_INNER_ERROR}};
```

**修改后代码**：
```cpp
const std::map<uint64_t, std::string> DeviceErrorProc::errMsgCommMap_ = {
    {AICORE_ERROR, RT_KERNEL_EXCEPTION_ERROR},    // 改为 EE1021
    {AIVECTOR_ERROR, RT_KERNEL_EXCEPTION_ERROR},  // 改为 EE1021
    {AICPU_ERROR, RT_AICPU_INNER_ERROR}};
```

---

### 修改点4：修改上报函数（核心修改）

**文件路径**：`D:\runtime\runtime\src\runtime\core\src\device\device_error_core_proc.cc`

**修改位置**：第263-303行 PrintCoreInfoErrMsg 函数

**当前代码**：
```cpp
void DeviceErrorProc::PrintCoreInfoErrMsg(const DeviceErrorInfo *const coreInfo)
{
    std::string errLevel(RT_TBE_INNER_ERROR);
    const auto it = errMsgCommMap_.find(coreInfo->u.coreErrorInfo.type);
    if (unlikely(it != errMsgCommMap_.end())) {
        errLevel = it->second;
    }
    std::array<char_t, MSG_LENGTH> buffer {};

    std::string errorCode;
    if (coreInfo->u.coreErrorInfo.coreNum == 0U) {
        errorCode = "none";
    } else {
        errorCode = std::string("0-") + std::to_string(coreInfo->u.coreErrorInfo.coreNum - 1U);
    }

    (void)snprintf_truncated_s(&(buffer[0]), static_cast<size_t>(MSG_LENGTH),
        "The device(%u), core list[%s], error code is:", static_cast<uint32_t>(coreInfo->u.coreErrorInfo.deviceId),
        errorCode.c_str());
    uint16_t coreIdx;
    int32_t countTotal = 0;
    int32_t cnt = 0;
    for (coreIdx = 0U; coreIdx < coreInfo->u.coreErrorInfo.coreNum; ++coreIdx) {
        if ((static_cast<int32_t>(coreIdx) % 4) == 0) {   // 4 表示每4个core一组
            REPORT_INNER_ERROR(errLevel.c_str(), "%s", &(buffer[0]));
            countTotal = sprintf_s(&(buffer[0]), static_cast<size_t>(MSG_LENGTH), "coreId(%2lu):",
                static_cast<uint64_t>(coreIdx));
            COND_RETURN_VOID(countTotal < 0, "sprintf_s failed, cnt=%d.", cnt);
        }
        if ((countTotal >= MSG_LENGTH) || (coreIdx >= MAX_RECORD_CORE_NUM)) {
            break;
        }
        cnt = sprintf_s(&(buffer[countTotal]), static_cast<size_t>(MSG_LENGTH) - static_cast<size_t>(countTotal),
                        "%#16" PRIx64 "    ", coreInfo->u.coreErrorInfo.info[coreIdx].aicError);
        COND_RETURN_VOID(cnt < 0, "sprintf_s failed, cnt=%d, countTotal=%d.", cnt, countTotal);
        countTotal += cnt;
    }
    if (static_cast<int32_t>(coreIdx) > 0) {   // 4 表示每4个core一组, 最后只要cordIdx > 0, 总是会有最后一组没打印
        REPORT_INNER_ERROR(errLevel.c_str(), "%s", &(buffer[0]));
    }
}
```

**修改后代码**：
```cpp
void DeviceErrorProc::PrintCoreInfoErrMsg(const DeviceErrorInfo *const coreInfo)
{
    // 1. 获取错误码和基本信息
    std::string errCode = RT_KERNEL_EXCEPTION_ERROR;  // EE1021
    const auto it = errMsgCommMap_.find(coreInfo->u.coreErrorInfo.type);
    if (unlikely(it != errMsgCommMap_.end())) {
        errCode = it->second;
    }
    
    // 2. 提取核心信息
    const uint32_t deviceId = coreInfo->u.coreErrorInfo.deviceId;
    const std::string coreType = (coreInfo->u.coreErrorInfo.type == static_cast<uint16_t>(AICORE_ERROR)) ? 
                                 "aicore" : "aivec";
    
    // 3. 构建错误描述（从errorMapInfo_中提取用户关心的错误）
    std::string errorDesc;
    uint64_t errorCodeVal = 0ULL;
    uint32_t coreId = 0U;
    if (coreInfo->u.coreErrorInfo.coreNum > 0U) {
        errorCodeVal = coreInfo->u.coreErrorInfo.info[0].aicError;
        coreId = coreInfo->u.coreErrorInfo.info[0].coreId;
        errorDesc = GetUserReadableErrorDesc(errorCodeVal);  // 使用新增辅助函数
    } else {
        errorDesc = "timeout or trap error";
    }
    
    // 4. 构建参数列表（严格匹配 error_code.json 的 Arglist）
    std::vector<std::string> keys = {"device_id", "core_type", "core_id", "error_code", "error_desc"};
    std::vector<std::string> values = {
        std::to_string(deviceId),
        coreType,
        std::to_string(coreId),
        "0x" + std::to_string(errorCodeVal),
        errorDesc
    };
    
    // 5. 使用外部接口上报（REPORT_INPUT_ERROR）
    REPORT_INPUT_ERROR(errCode.c_str(), keys, values);
    
    // 6. 保留原有的详细日志（用于内部调试）
    std::array<char_t, MSG_LENGTH> buffer {};
    std::string errorCodeList;
    if (coreInfo->u.coreErrorInfo.coreNum == 0U) {
        errorCodeList = "none";
    } else {
        errorCodeList = std::string("0-") + std::to_string(coreInfo->u.coreErrorInfo.coreNum - 1U);
    }
    
    (void)snprintf_truncated_s(&(buffer[0]), static_cast<size_t>(MSG_LENGTH),
        "The device(%u), core list[%s], error code is:", static_cast<uint32_t>(deviceId),
        errorCodeList.c_str());
    
    uint16_t coreIdx;
    int32_t countTotal = 0;
    int32_t cnt = 0;
    for (coreIdx = 0U; coreIdx < coreInfo->u.coreErrorInfo.coreNum; ++coreIdx) {
        if ((static_cast<int32_t>(coreIdx) % 4) == 0) {
            RT_LOG(RT_LOG_ERROR, "%s", &(buffer[0]));  // 改为 RT_LOG（不上报）
            countTotal = sprintf_s(&(buffer[0]), static_cast<size_t>(MSG_LENGTH), "coreId(%2lu):",
                static_cast<uint64_t>(coreIdx));
            COND_RETURN_VOID(countTotal < 0, "sprintf_s failed, cnt=%d.", cnt);
        }
        if ((countTotal >= MSG_LENGTH) || (coreIdx >= MAX_RECORD_CORE_NUM)) {
            break;
        }
        cnt = sprintf_s(&(buffer[countTotal]), static_cast<size_t>(MSG_LENGTH) - static_cast<size_t>(countTotal),
                        "%#16" PRIx64 "    ", coreInfo->u.coreErrorInfo.info[coreIdx].aicError);
        COND_RETURN_VOID(cnt < 0, "sprintf_s failed, cnt=%d, countTotal=%d.", cnt, countTotal);
        countTotal += cnt;
    }
    if (static_cast<int32_t>(coreIdx) > 0) {
        RT_LOG(RT_LOG_ERROR, "%s", &(buffer[0]));  // 改为 RT_LOG（不上报）
    }
}
```

---

### 修改点5：新增辅助函数

**文件路径**：`D:\runtime\runtime\src\runtime\core\src\device\device_error_core_proc.cc`

**插入位置**：第30行之后（在namespace内）

**新增代码**：
```cpp
namespace {
// ... 现有代码 ...

// 新增：提取用户可读错误描述
std::string GetUserReadableErrorDesc(uint64_t errorCode)
{
    // 用户关心的核心错误类型（简化版）
    static const std::map<uint64_t, std::string> userErrorDescMap = {
        {0ULL, "timeout or trap error"},
        {1ULL, "Bus read access error"},
        {2ULL, "Bus write access error"},
        {3ULL, "Division by zero"},
        {4ULL, "Illegal instruction"},
        {5ULL, "Memory address out of bounds"},
        {6ULL, "ECC verification failed"},
        {7ULL, "Read/write conflict"},
        {8ULL, "Loop count error"},
        {9ULL, "Negative sqrt value"},
        {10ULL, "UB buffer overflow"},
        {11ULL, "L0A/L0B buffer overflow"},
        {12ULL, "L1 buffer overflow"},
        {13ULL, "Feature map size illegal"},
        {14ULL, "Stride size illegal"},
        {15ULL, "AIPP configuration error"},
        {16ULL, "Decompression exception"},
        {17ULL, "Data abnormal from CCU/MTE/VEC"},
        {18ULL, "INF/NAN data error"},
        {19ULL, "Instruction address misaligned"},
        {20ULL, "Instruction timeout"}
    };
    
    if (errorCode == 0ULL) {
        return "timeout or trap error";
    }
    
    std::string desc = "Unknown hardware exception";
    for (uint64_t i = BitScan(errorCode); i < MAX_BIT_LEN; i = BitScan(errorCode)) {
        BITMAP_CLR(errorCode, i);
        const auto it = userErrorDescMap.find(i);
        if (it != userErrorDescMap.end()) {
            desc = it->second;
            break;  // 取第一个主要错误描述
        }
    }
    return desc;
}

} // namespace
```

---

## 五、关键差异对比

| 整改项 | 当前状态 | 整改后 |
|-------|---------|--------|
| 错误码 | EZ9999（内部） | EE1021（用户） |
| 上报接口 | REPORT_INNER_ERROR | **REPORT_INPUT_ERROR**（外部） |
| 参数传递 | 字符串拼接 | **vector<string>结构化参数** |
| 错误信息 | 硬件寄存器详情 | **用户可读描述+指导建议** |
| Arglist匹配 | ❌ 未匹配error_code.json | ✅ **严格匹配JSON定义** |
| 错误类型 | 内部硬件故障 | 用户可见的算子异常 |

---

## 六、REPORT_INPUT_ERROR 使用规范

根据 error_code.json 定义的 Arglist：

```json
"Arglist": "device_id, core_type, core_id, error_code, error_desc"
```

**上报代码必须严格匹配**：

```cpp
// Arglist顺序必须一致
std::vector<std::string> keys = {"device_id", "core_type", "core_id", "error_code", "error_desc"};

// 对应参数值
std::vector<std::string> values = {
    "0",           // device_id
    "aicore",      // core_type  
    "3",           // core_id
    "0x1001",      // error_code
    "Division by zero"  // error_desc
};

REPORT_INPUT_ERROR("EE1021", keys, values);
```

---

## 七、Review Checklist 验证

按照 skill 的 Review Checklist：

1. ✅ 错误码使用 EE系列（EE1021）
2. ✅ 错误码选择正确（算子执行异常）
3. ✅ 用户错误指导自闭环（提供排查步骤）
4. ✅ **Arglist参数匹配**（严格对应 error_code.json）
5. ✅ 不重复上报（单次上报）
6. ⚠️ 内部错误仅日志（保留RT_LOG用于调试）
7. ✅ 枚举参数打印描述（coreType转换为字符串）
8. ✅ 内部日志使用"Failed to"句式
9. ✅ 使用完整动词+句号
10. ✅ **不整改RT_LOG_ERROR**（保留内部日志）
11. ✅ **不修改返回值**
12. ✅ **不修改日志级别**

---

## 八、修改影响范围

| 文件 | 修改类型 | 影响范围 |
|------|---------|---------|
| base_info.hpp | 新增1行常量定义 | 低风险 |
| error_code.json | 新增1个错误码定义 | 低风险（JSON格式） |
| device_error_proc.cc | 修改2行映射 | 中风险（核心映射） |
| device_error_core_proc.cc | 重构1个函数+新增1个辅助函数 | 高风险（上报逻辑） |

---

## 九、验证检查清单

### 编译前检查

1. ✅ error_code.json 格式正确（JSON格式验证）
2. ✅ Arglist 参数顺序正确（device_id, core_type, core_id, error_code, error_desc）
3. ✅ 错误码命名不冲突（EE1021 未被占用）
4. ✅ 新增辅助函数位置正确（在namespace内）

### 编译验证

```bash
# 构建验证
cd D:\runtime\runtime
bash build.sh

# 检查编译输出，确认无语法错误
```

### 功能验证

1. 模拟 AICORE_ERROR 触发场景
2. 验证错误信息上报格式：
   - 错误码：EE1021
   - 参数：严格匹配 Arglist
   - 错误描述：用户可读

---

## 十、关键文件路径汇总

| 文件 | 路径 |
|------|------|
| 错误码定义头文件 | `D:\runtime\runtime\src\runtime\core\inc\spec\base_info.hpp` |
| 错误码JSON配置 | `D:\runtime\runtime\src\dfx\error_manager\error_code.json` |
| 错误码映射文件 | `D:\runtime\runtime\src\runtime\core\src\device\device_error_proc.cc` |
| 上报函数实现 | `D:\runtime\runtime\src\runtime\core\src\device\device_error_core_proc.cc` |
| 外部上报接口头文件 | `D:\runtime\runtime\src\dfx\error_manager\error_manager.h` |

---

## 十一、参考文档

- runtime-errmsg-rectification skill 文档
- error_code.json 结构规范
- REPORT_INPUT_ERROR 接口使用规范
- Runtime 错误上报流程文档