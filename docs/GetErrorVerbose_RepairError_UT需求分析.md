# GetErrorVerbose 和 RepairError 接口 UT 需求分析

## 1. 接口概述

本文档分析 `ApiImpl::GetErrorVerbose` 和 `ApiImpl::RepairError` 两个接口，用于指导 UT 测试用例设计。

### 1.1 芯片形态
- **910B**

### 1.2 测试文件位置
- 源文件：`src/runtime/core/src/api_impl/api_impl.cc`
- 测试文件：`tests/ut/runtime/runtime/test/rt_utest_api_impl.cc`

---

## 2. ApiImpl::GetErrorVerbose 接口分析

### 2.1 函数签名
```cpp
rtError_t ApiImpl::GetErrorVerbose(const uint32_t deviceId, rtErrorInfo * const errorInfo)
```

### 2.2 功能说明
获取设备错误详细信息，根据设备故障类型返回对应的错误详情。

### 2.3 代码位置
`api_impl.cc:8499`

### 2.4 分支分析

| 分支编号 | 条件 | 预期行为 | 覆盖方式 |
|---------|------|----------|----------|
| B1 | `curCtx = nullptr` | 返回 `RT_ERROR_CONTEXT_NULL` | Mock `CurrentContext()` 返回 nullptr |
| B2 | `dev = nullptr` | 返回 `RT_ERROR_DEVICE_NULL` | Mock `Device_()` 返回 nullptr |
| B3 | `faultType = HBM_UCE_ERROR` | 调用 `GetMemUceInfoProc`，`errorType = RT_ERROR_MEMORY` | Mock `GetDeviceFaultType()` 返回 `HBM_UCE_ERROR` |
| B4 | `faultType = LINK_ERROR` | `errorType = RT_ERROR_LINK`，`tryRepair = 1` | Mock `GetDeviceFaultType()` 返回 `LINK_ERROR` |
| B5 | `faultType = 其他` 且 `GetFailureError() == RT_NO_ERROR` | `errorType = RT_NO_ERROR` | Mock `GetDeviceFaultType()` 返回非HBM_UCE/LINK类型（如AICORE_UNKNOWN_ERROR），Mock `GetFailureError()` 返回 `RT_ERROR_NONE` |
| B6 | `faultType = 其他` 且 `GetFailureError() != RT_NO_ERROR` | `errorType = RT_ERROR_OTHERS` | Mock `GetDeviceFaultType()` 返回非HBM_UCE/LINK类型，Mock `GetFailureError()` 返回非零错误码 |

---

## 3. ApiImpl::RepairError 接口分析

### 3.1 函数签名
```cpp
rtError_t ApiImpl::RepairError(const uint32_t deviceId, const rtErrorInfo * const errorInfo)
```

### 3.2 功能说明
根据错误详情修复设备故障。

### 3.3 代码位置
`api_impl.cc:8527`

### 3.4 分支分析

| 分支编号 | 条件 | 预期行为 | 覆盖方式 |
|---------|------|----------|----------|
| B1 | `curCtx = nullptr` | 返回 `RT_ERROR_CONTEXT_NULL` | Mock `CurrentContext()` 返回 nullptr |
| B2 | `dev = nullptr` | 返回 `RT_ERROR_DEVICE_NULL` | Mock `Device_()` 返回 nullptr |
| B3 | `errorInfo->errorType = RT_ERROR_MEMORY` | 调用 `MemUceErrorResume` | 构造 `errorInfo.errorType = RT_ERROR_MEMORY` |
| B4 | `errorInfo->errorType = RT_ERROR_LINK` | 设置 `DeviceFaultType = NO_ERROR` | 构造 `errorInfo.errorType = RT_ERROR_LINK`，Mock `SetDeviceFaultType()` |
| B5 | `errorInfo->errorType = 其他` | 返回 `RT_ERROR_INVALID_VALUE` | 构造 `errorInfo.errorType` 为非RT_ERROR_MEMORY/LINK值（如RT_ERROR_AICORE） |

---

## 4. 关键依赖结构

### 4.1 rtErrorInfo 结构体
```cpp
typedef struct {
    uint8_t tryRepair;
    uint8_t hasDetail;  // 1 means detail effective
    uint8_t rsv[2];
    rtErrType errorType;
    rtErrorInfoDetail detail;
} rtErrorInfo;
```

### 4.2 rtErrType 枚举
```cpp
typedef enum {
    RT_NO_ERROR = 0,
    RT_ERROR_MEMORY,
    RT_ERROR_L2,
    RT_ERROR_AICORE,
    RT_ERROR_LINK,
    RT_ERROR_OTHERS = 0xFFFF,
} rtErrType;
```

### 4.3 DeviceFaultType 枚举
```cpp
enum class DeviceFaultType : uint8_t {
    L2_BUFFER_ERROR,
    HBM_UCE_ERROR,
    AICORE_SW_ERROR,
    AICORE_HW_L_ERROR,
    AICORE_UNKNOWN_ERROR,
    LINK_ERROR,
    NO_ERROR
};
```

---

## 5. UT 函数设计

### 5.1 GetErrorVerbose_UT
测试 `ApiImpl::GetErrorVerbose` 接口，覆盖所有分支。

```cpp
TEST_F(ApiImplTest, GetErrorVerbose_UT)
{
    // B1: Context 为空
    // B2: Device 为空
    // B3: HBM_UCE_ERROR
    // B4: LINK_ERROR
    // B5: 其他故障类型 + RT_NO_ERROR
    // B6: 其他故障类型 + 非RT_NO_ERROR
}
```

### 5.2 RepairError_UT
测试 `ApiImpl::RepairError` 接口，覆盖所有分支。

```cpp
TEST_F(ApiImplTest, RepairError_UT)
{
    // B1: Context 为空
    // B2: Device 为空
    // B3: RT_ERROR_MEMORY
    // B4: RT_ERROR_LINK
    // B5: 其他 errorType
}
```

---

## 6. 依赖 Mock 说明

### 6.1 需要 Mock 的接口
| 接口 | 用途 |
|------|------|
| `CurrentContext()` | 模拟 Context 获取 |
| `Context::Device_()` | 模拟 Device 获取 |
| `Device::GetDeviceFaultType()` | 模拟故障类型 |
| `Context::GetFailureError()` | 模拟失败错误码 |
| `GetMemUceInfoProc()` | 模拟获取内存错误信息 |
| `MemUceErrorResume()` | 模拟恢复内存错误 |
| `Device::SetDeviceFaultType()` | 模拟设置故障类型 |

### 6.2 910B 芯片特定
- 910B 芯片支持的故障类型：HBM_UCE_ERROR, LINK_ERROR, L2_BUFFER_ERROR, AICORE_SW_ERROR, AICORE_HW_L_ERROR, AICORE_UNKNOWN_ERROR, NO_ERROR

---

## 7. UT 测试代码示例

### 7.1 完整测试代码

```cpp
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include "driver/ascend_hal.h"
#define private public
#include "runtime/rt.h"
#include "securec.h"
#include "context.hpp"
#include "raw_device.hpp"
#include "event.hpp"
#include "runtime.hpp"
#include "runtime_keeper.h"
#include "module.hpp"
#include "program.hpp"
#include "api_impl.hpp"
#include "api_error.hpp"
#include "stream.hpp"
#include "task_res.hpp"
#include "task_submit.hpp"
#include "api.hpp"
#include "driver.hpp"
#include "npu_driver.hpp"
#include "logger.hpp"
#include "stub_task.hpp"
#include "device_error_proc.hpp"
#include "api_impl_david.hpp"
#include "thread_local_container.hpp"
#include "stream_c.hpp"
#include "fast_recover.hpp"
#include "rts.h"
#include "rts_snapshot.h"
#include "ipc_event.hpp"
#include "internal_error_define.hpp"
#undef private

using namespace testing;
using namespace cce::runtime;

class ApiImplErrorVerboseTest : public testing::Test
{
protected:
    static void SetUpTestCase()
    {
        RawDevice *rawDevice = new RawDevice(0);
        MOCKER_CPP_VIRTUAL(rawDevice, &RawDevice::SetTschVersionForCmodel).stubs().will(ignoreReturnValue());
        delete rawDevice;
    }

    static void TearDownTestCase()
    {
    }

    virtual void SetUp()
    {
        ((Runtime *)Runtime::Instance())->SetIsUserSetSocVersion(false);
        (void)rtSetDevice(0);
        RawDevice *rawDevice = new RawDevice(0);
        MOCKER_CPP_VIRTUAL(rawDevice, &RawDevice::SetTschVersionForCmodel).stubs().will(ignoreReturnValue());
        delete rawDevice;
    }

    virtual void TearDown()
    {
        GlobalMockObject::verify();
        rtDeviceReset(0);
    }
};

class ApiImplRepairErrorTest : public testing::Test
{
protected:
    static void SetUpTestCase()
    {
        RawDevice *rawDevice = new RawDevice(0);
        MOCKER_CPP_VIRTUAL(rawDevice, &RawDevice::SetTschVersionForCmodel).stubs().will(ignoreReturnValue());
        delete rawDevice;
    }

    static void TearDownTestCase()
    {
    }

    virtual void SetUp()
    {
        ((Runtime *)Runtime::Instance())->SetIsUserSetSocVersion(false);
        (void)rtSetDevice(0);
        RawDevice *rawDevice = new RawDevice(0);
        MOCKER_CPP_VIRTUAL(rawDevice, &RawDevice::SetTschVersionForCmodel).stubs().will(ignoreReturnValue());
        delete rawDevice;
    }

    virtual void TearDown()
    {
        GlobalMockObject::verify();
        rtDeviceReset(0);
    }
};

TEST_F(ApiImplErrorVerboseTest, GetErrorVerbose_UT)
{
    ApiImpl apiImpl;
    rtError_t error = RT_ERROR_NONE;
    rtErrorInfo errorInfo = {0};
    uint32_t deviceId = 0;

    // B1: Context 为空 - 返回 RT_ERROR_CONTEXT_NULL
    {
        MOCKER_CPP(&ApiImpl::CurrentContext).stubs().will(returnValue(nullptr));
        error = apiImpl.GetErrorVerbose(deviceId, &errorInfo);
        EXPECT_EQ(error, RT_ERROR_CONTEXT_NULL);
        GlobalMockObject::verify();
    }

    // B2: Device 为空 - 返回 RT_ERROR_DEVICE_NULL
    {
        Context *mockCtx = reinterpret_cast<Context *>(0x1);
        MOCKER_CPP(&ApiImpl::CurrentContext).stubs().will(returnValue(mockCtx));
        MOCKER_CPP_VIRTUAL(mockCtx, &Context::Device_).stubs().will(returnValue(nullptr));
        
        error = apiImpl.GetErrorVerbose(deviceId, &errorInfo);
        EXPECT_EQ(error, RT_ERROR_DEVICE_NULL);
        GlobalMockObject::verify();
    }

    // B3: faultType = HBM_UCE_ERROR - 调用 GetMemUceInfoProc
    {
        Context *mockCtx = reinterpret_cast<Context *>(0x1);
        Device *mockDev = reinterpret_cast<Device *>(0x2);
        
        MOCKER_CPP(&ApiImpl::CurrentContext).stubs().will(returnValue(mockCtx));
        MOCKER_CPP_VIRTUAL(mockCtx, &Context::Device_).stubs().will(returnValue(mockDev));
        MOCKER_CPP_VIRTUAL(mockDev, &Device::GetDeviceFaultType).stubs().will(returnValue(DeviceFaultType::HBM_UCE_ERROR));
        MOCKER_CPP(&GetMemUceInfoProc).stubs().will(returnValue(RT_ERROR_NONE));
        
        errorInfo.errorType = RT_NO_ERROR;
        error = apiImpl.GetErrorVerbose(deviceId, &errorInfo);
        EXPECT_EQ(error, RT_ERROR_NONE);
        EXPECT_EQ(errorInfo.errorType, RT_ERROR_MEMORY);
        GlobalMockObject::verify();
    }

    // B4: faultType = LINK_ERROR - errorType = RT_ERROR_LINK, tryRepair = 1
    {
        Context *mockCtx = reinterpret_cast<Context *>(0x1);
        Device *mockDev = reinterpret_cast<Device *>(0x2);
        
        MOCKER_CPP(&ApiImpl::CurrentContext).stubs().will(returnValue(mockCtx));
        MOCKER_CPP_VIRTUAL(mockCtx, &Context::Device_).stubs().will(returnValue(mockDev));
        MOCKER_CPP_VIRTUAL(mockDev, &Device::GetDeviceFaultType).stubs().will(returnValue(DeviceFaultType::LINK_ERROR));
        
        errorInfo.tryRepair = 0;
        error = apiImpl.GetErrorVerbose(deviceId, &errorInfo);
        EXPECT_EQ(error, RT_ERROR_NONE);
        EXPECT_EQ(errorInfo.errorType, RT_ERROR_LINK);
        EXPECT_EQ(errorInfo.tryRepair, 1U);
        GlobalMockObject::verify();
    }

    // B5: faultType = 其他(AICORE_UNKNOWN_ERROR) 且 GetFailureError() == RT_NO_ERROR
    {
        Context *mockCtx = reinterpret_cast<Context *>(0x1);
        Device *mockDev = reinterpret_cast<Device *>(0x2);
        
        MOCKER_CPP(&ApiImpl::CurrentContext).stubs().will(returnValue(mockCtx));
        MOCKER_CPP_VIRTUAL(mockCtx, &Context::Device_).stubs().will(returnValue(mockDev));
        MOCKER_CPP_VIRTUAL(mockDev, &Device::GetDeviceFaultType).stubs().will(returnValue(DeviceFaultType::AICORE_UNKNOWN_ERROR));
        MOCKER_CPP_VIRTUAL(mockCtx, &Context::GetFailureError).stubs().will(returnValue(RT_ERROR_NONE));
        
        error = apiImpl.GetErrorVerbose(deviceId, &errorInfo);
        EXPECT_EQ(error, RT_ERROR_NONE);
        EXPECT_EQ(errorInfo.errorType, RT_NO_ERROR);
        GlobalMockObject::verify();
    }

    // B6: faultType = 其他(AICORE_UNKNOWN_ERROR) 且 GetFailureError() != RT_NO_ERROR
    {
        Context *mockCtx = reinterpret_cast<Context *>(0x1);
        Device *mockDev = reinterpret_cast<Device *>(0x2);
        
        MOCKER_CPP(&ApiImpl::CurrentContext).stubs().will(returnValue(mockCtx));
        MOCKER_CPP_VIRTUAL(mockCtx, &Context::Device_).stubs().will(returnValue(mockDev));
        MOCKER_CPP_VIRTUAL(mockDev, &Device::GetDeviceFaultType).stubs().will(returnValue(DeviceFaultType::AICORE_UNKNOWN_ERROR));
        MOCKER_CPP_VIRTUAL(mockCtx, &Context::GetFailureError).stubs().will(returnValue(RT_ERROR_AICORE));
        
        error = apiImpl.GetErrorVerbose(deviceId, &errorInfo);
        EXPECT_EQ(error, RT_ERROR_NONE);
        EXPECT_EQ(errorInfo.errorType, RT_ERROR_OTHERS);
        GlobalMockObject::verify();
    }
}

TEST_F(ApiImplRepairErrorTest, RepairError_UT)
{
    ApiImpl apiImpl;
    rtError_t error = RT_ERROR_NONE;
    rtErrorInfo errorInfo = {0};
    uint32_t deviceId = 0;

    // B1: Context 为空 - 返回 RT_ERROR_CONTEXT_NULL
    {
        MOCKER_CPP(&ApiImpl::CurrentContext).stubs().will(returnValue(nullptr));
        error = apiImpl.RepairError(deviceId, &errorInfo);
        EXPECT_EQ(error, RT_ERROR_CONTEXT_NULL);
        GlobalMockObject::verify();
    }

    // B2: Device 为空 - 返回 RT_ERROR_DEVICE_NULL
    {
        Context *mockCtx = reinterpret_cast<Context *>(0x1);
        MOCKER_CPP(&ApiImpl::CurrentContext).stubs().will(returnValue(mockCtx));
        MOCKER_CPP_VIRTUAL(mockCtx, &Context::Device_).stubs().will(returnValue(nullptr));
        
        error = apiImpl.RepairError(deviceId, &errorInfo);
        EXPECT_EQ(error, RT_ERROR_DEVICE_NULL);
        GlobalMockObject::verify();
    }

    // B3: errorType = RT_ERROR_MEMORY - 调用 MemUceErrorResume
    {
        Context *mockCtx = reinterpret_cast<Context *>(0x1);
        Device *mockDev = reinterpret_cast<Device *>(0x2);
        
        MOCKER_CPP(&ApiImpl::CurrentContext).stubs().will(returnValue(mockCtx));
        MOCKER_CPP_VIRTUAL(mockCtx, &Context::Device_).stubs().will(returnValue(mockDev));
        
        errorInfo.errorType = RT_ERROR_MEMORY;
        MOCKER_CPP(&MemUceErrorResume).stubs().will(returnValue(RT_ERROR_NONE));
        
        error = apiImpl.RepairError(deviceId, &errorInfo);
        EXPECT_EQ(error, RT_ERROR_NONE);
        GlobalMockObject::verify();
    }

    // B4: errorType = RT_ERROR_LINK - 设置 DeviceFaultType = NO_ERROR
    {
        Context *mockCtx = reinterpret_cast<Context *>(0x1);
        Device *mockDev = reinterpret_cast<Device *>(0x2);
        
        MOCKER_CPP(&ApiImpl::CurrentContext).stubs().will(returnValue(mockCtx));
        MOCKER_CPP_VIRTUAL(mockCtx, &Context::Device_).stubs().will(returnValue(mockDev));
        MOCKER_CPP_VIRTUAL(mockDev, &Device::SetDeviceFaultType).stubs().will(ignoreReturnValue());
        
        errorInfo.errorType = RT_ERROR_LINK;
        error = apiImpl.RepairError(deviceId, &errorInfo);
        EXPECT_EQ(error, RT_ERROR_NONE);
        GlobalMockObject::verify();
    }

    // B5: errorType = 其他 - 返回 RT_ERROR_INVALID_VALUE
    {
        Context *mockCtx = reinterpret_cast<Context *>(0x1);
        Device *mockDev = reinterpret_cast<Device *>(0x2);
        
        MOCKER_CPP(&ApiImpl::CurrentContext).stubs().will(returnValue(mockCtx));
        MOCKER_CPP_VIRTUAL(mockCtx, &Context::Device_).stubs().will(returnValue(mockDev));
        
        errorInfo.errorType = RT_ERROR_AICORE;
        error = apiImpl.RepairError(deviceId, &errorInfo);
        EXPECT_EQ(error, RT_ERROR_INVALID_VALUE);
        GlobalMockObject::verify();
    }
}
```

### 7.2 代码说明

| 测试函数 | 覆盖分支 | 测试场景 |
|---------|---------|---------|
| `GetErrorVerbose_UT` | B1-B6 | 完整覆盖 GetErrorVerbose 所有分支 |
| `RepairError_UT` | B1-B5 | 完整覆盖 RepairError 所有分支 |

### 7.3 注意事项

1. **Mock 框架**：使用 `mockcpp` 进行 Mock，需包含 `#include "mockcpp/mockcpp.hpp"`
2. **私有成员访问**：通过 `#define private public` 访问私有成员
3. **设备初始化**：每个测试用例前需调用 `rtSetDevice(0)` 初始化设备
4. **清理工作**：每个测试用例后需调用 `rtDeviceReset(0)` 和 `GlobalMockObject::verify()`