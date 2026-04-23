# GetMemUceInfoProcWithCheck 函数设计文档

## 1. 需求概述

在 `fast_recover.cc` 中实现 `GetMemUceInfoProcWithCheck` 函数，该函数需要：
- 功能上与 `ApiImpl::GetMemUceInfo` 保持一致
- 实现风格上与 `GetMemUceInfoProc` 类似（使用 `rtErrorInfo` 结构体、错误日志等）

## 2. 相关接口分析

### 2.1 ApiImpl::GetMemUceInfo (api_impl.cc:5519)

完整功能包括：
1. 调用 `NpuDriver::GetAllFaultEvent` 获取所有故障事件
2. 检查是否包含多bit ECC错误（通过 `g_mulBitEccEventId`）
3. 调用 `NpuDriver::GetSmmuFaultValid` 检查SMMU故障
4. 如果存在faultInfo或isSmmuFault，返回 `RT_ERROR_DRV_ERR`
5. 从GlobalContainer获取或调用NpuDriver::GetMemUceInfo获取内存修复信息

### 2.2 GetMemUceInfoProc (fast_recover.cc:274)

简化版本：
1. 直接从GlobalContainer获取或调用NpuDriver::GetMemUceInfo
2. 无故障事件检查逻辑
3. 将结果填充到rtErrorInfo结构体

### 2.3 GetMemUceInfoProcWithCheck (fast_recover.cc:310)

当前状态：空函数桩

调用位置：api_impl.cc:8488，在 `GetErrorVerbose` 中当 `faultType == DeviceFaultType::HBM_UCE_ERROR` 时调用

## 3. 设计方案

### 3.1 函数原型

```cpp
rtError_t GetMemUceInfoProcWithCheck(const uint32_t deviceId, rtErrorInfo * const errorInfo)
```

### 3.2 实现逻辑

需要整合 `GetMemUceInfo` 的故障检查逻辑和 `GetMemUceInfoProc` 的结果填充方式：

| 步骤 | 操作 | 说明 |
|------|------|------|
| 1 | 获取故障事件 | 调用 `NpuDriver::GetAllFaultEvent` |
| 2 | 检查多bit ECC | 遍历事件，检查eventId是否在g_mulBitEccEventId集合中 |
| 3 | 检查SMMU故障 | 调用 `NpuDriver::GetSmmuFaultValid` |
| 4 | 故障处理 | 若存在faultInfo或isSmmuFault，记录错误日志并返回 |
| 5 | 获取内存UCE信息 | 从GlobalContainer或NpuDriver::GetMemUceInfo获取 |
| 6 | 填充errorInfo | 将结果填充到errorInfo->detail.uceInfo |

### 3.3 错误信息结构

参考 `GetMemUceInfoProc` 的实现：
- `errorInfo->tryRepair = 1U`
- `errorInfo->hasDetail = 1U`
- `errorInfo->detail.uceInfo.arraySize = memUceInfo.count`
- `errorInfo->detail.uceInfo.repairAddrArray` 复制修复地址数组

### 3.4 需要包含的头文件

参考 api_impl.cc 中 `GetMemUceInfo` 使用的头文件，确保 fast_recover.cc 中已包含：
- `internal_error_define.hpp` - 错误码定义
- `global_state_manager.hpp` - GlobalContainer
- `npu_driver.hpp` - NpuDriver
- `fast_recover.hpp` - 现有头文件

### 3.5 错误码处理

| 场景 | 返回码 |
|------|--------|
| 不支持特性 | RT_ERROR_FEATURE_NOT_SUPPORT |
| 驱动错误 | RT_ERROR_DRV_ERR |
| 其他错误 | 对应驱动错误码 |

## 4. 实现要点

1. **性能优化**：参考 `GetMemUceInfo` 添加时间统计日志
2. **错误日志**：参考 `GetMemUceInfoProc` 格式，记录deviceId、error等
3. **线程安全**：使用 `GlobalContainer::UceMutexLock/Unlock` 保护共享数据
4. **返回值**：成功返回 `RT_ERROR_NONE`，失败返回具体错误码

---

## 5. 设计评估

### 5.1 合理之处

1. **需求明确**：整合 `GetMemUceInfo` 故障检查逻辑 + `GetMemUceInfoProc` 结果填充方式
2. **步骤清晰**：6个步骤涵盖了故障检查、信息获取、结果填充
3. **错误码覆盖**：覆盖了不支持特性、驱动错误等场景
4. **线程安全**：使用了 `GlobalContainer::UceMutexLock/Unlock`

### 5.2 需要补充/修正的问题

1. **头文件依赖未验证**：需要 `g_mulBitEccEventId`（来自 `device_error_info.hpp`），需确认 fast_recover.cc 中是否已包含
2. **函数声明缺失**：需要在 `fast_recover.hpp` 中添加 `GetMemUceInfoProcWithCheck` 声明
3. **返回值类型**：空函数桩缺少 `return RT_ERROR_NONE;`（若函数有返回值）

---

## 6. 模拟代码

```cpp
rtError_t GetMemUceInfoProcWithCheck(const uint32_t deviceId, rtErrorInfo * const errorInfo)
{
    rtError_t error = RT_ERROR_NONE;
    
    // Step 1: Get fault event and check multi-bit ECC
    constexpr uint32_t maxFaultNum = 128U;
    rtDmsFaultEvent faultEventInfo[maxFaultNum] = {};
    uint32_t eventCount = 0UL;
    string faultInfo;
    
    error = NpuDriver::GetAllFaultEvent(deviceId, faultEventInfo, maxFaultNum, &eventCount);
    COND_RETURN_WARN(error == RT_ERROR_FEATURE_NOT_SUPPORT, RT_ERROR_FEATURE_NOT_SUPPORT,
                     "Not support get fault event");
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "can not get fault event of device_id=%u, error=%d", deviceId, error);
        return error;
    }
    
    for (uint32_t faultIndex = 0; faultIndex < eventCount; faultIndex++) {
        RT_LOG(RT_LOG_INFO, "eventId=0x%x", faultEventInfo[faultIndex].eventId);
        if (g_mulBitEccEventId.find(faultEventInfo[faultIndex].eventId) != g_mulBitEccEventId.end()) {
            std::ostringstream oss;
            oss << std::hex << faultEventInfo[faultIndex].eventId;
            faultInfo = faultInfo + "[0x" + oss.str() + "]"
                + faultEventInfo[faultIndex].eventName + ";";
            break;
        }
    }

    // Step 2: Check SMMU fault
    bool isSmmuFault = false;
    error = NpuDriver::GetSmmuFaultValid(deviceId, isSmmuFault);
    COND_RETURN_WARN(error == RT_ERROR_FEATURE_NOT_SUPPORT, RT_ERROR_FEATURE_NOT_SUPPORT,
                     "Not support get fault smmu valid");
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "can not get smmu of device_id=%u, error=%d", deviceId, error);
        return error;
    }

    // Step 3: Handle fault
    if ((!faultInfo.empty()) || isSmmuFault) {
        RT_LOG(RT_LOG_ERROR, "Error message is: [%s],isSmmuFault=%d.", faultInfo.c_str(), isSmmuFault);
        return RT_ERROR_DRV_ERR;
    }

    // Step 4: Get memory UCE info
    rtMemUceInfo memUceInfo = {};
    GlobalContainer::UceMutexLock();
    if (GlobalContainer::FindMemUceInfo(deviceId)) {
        errno_t ret = memcpy_s(&memUceInfo, sizeof(rtMemUceInfo), GlobalContainer::GetMemUceInfo(deviceId),
            sizeof(rtMemUceInfo));
        COND_PROC(ret != 0, error = RT_ERROR_SEC_HANDLE; RT_LOG(RT_LOG_ERROR, "memcpy_s failed, err=%d.", ret));
    } else {
        error = NpuDriver::GetMemUceInfo(deviceId, &memUceInfo);
        if (error == RT_ERROR_NONE && memUceInfo.count != 0) {
            GlobalContainer::InsertMemUceInfo(deviceId, &memUceInfo);
        }
    }
    GlobalContainer::UceMutexUnlock();
    COND_RETURN_WARN(error == RT_ERROR_FEATURE_NOT_SUPPORT, RT_ERROR_FEATURE_NOT_SUPPORT,
        "Not support get mem uce info.");
    if (error != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "GetMemUceInfo failed, drv devId=%u, error=%d.", deviceId, error);
        return error;
    }
    RT_LOG(RT_LOG_INFO, "drv devId=%u, count=%u.", memUceInfo.devid, memUceInfo.count);

    // Step 5: Fill errorInfo
    rtMemUceArray *memUceArray = &(errorInfo->detail.uceInfo);
    memUceArray->arraySize = memUceInfo.count;
    const errno_t ret = memcpy_s(memUceArray->repairAddrArray, sizeof(memUceArray->repairAddrArray),
                            memUceInfo.repairAddr, sizeof(memUceInfo.repairAddr));
    COND_RETURN_ERROR(ret != 0, RT_ERROR_INVALID_VALUE, "memcpy_s failed, err=%d.", ret);

    errorInfo->tryRepair = 1U;
    errorInfo->hasDetail = 1U;

    return RT_ERROR_NONE;
}
```

---

## 7. 补充建议

1. **添加头文件依赖说明**：明确需要包含 `<sstream>`、`device_error_info.hpp`
2. **添加函数声明**：在 `fast_recover.hpp` 第23行后添加：
   ```cpp
   rtError_t GetMemUceInfoProcWithCheck(const uint32_t deviceId, rtErrorInfo * const errorInfo);
   ```
3. **不需要 CheckCurCtxValid**：调用者 `GetErrorVerbose` 已完成 Context 检查，与 `GetMemUceInfoProc` 保持一致
