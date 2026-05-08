# ipc_event.cc 错误信息整改总结报告

## 整改概况

**文件**: `D:\runtime\src\runtime\core\src\event\ipc_event.cc`
**整改规范**: runtime-errmsg-rectification skill
**整改时间**: 2025年
**整改总数**: 44处

---

## 整改统计

### 整改总数: 44处

### 整改类型分布

| 整改类型 | 数量 | 占比 | 说明 |
|---------|------|------|------|
| **A类: 用户错误(上报结构化错误)** | 4处 | 9.1% | 使用 `REPORT_INPUT_ERROR` 上报 + EE错误码 |
| **B类: 内部错误(仅改语法)** | 38处 | 86.4% | 仅优化日志描述,不上报结构化错误 |
| **C类: 防御性编程(不改)** | 2处 | 4.5% | 保持原宏不变,仅添加注释说明 |

---

## A类整改详情(用户错误,上报结构化错误)

### 整改位置汇总表

| 行号 | 函数 | 错误类型 | 错误码 | 整改前 | 整改后 |
|-----|------|---------|--------|--------|--------|
| 121-123 | Setup | 特性不支持 | EE1005 | 仅返回错误码 | REPORT_INPUT_ERROR上报 |
| 164-167 | IpcGetEventHandle | 特性不支持 | EE1005 | 仅返回错误码 | REPORT_INPUT_ERROR上报 |
| 253-256 | IpcOpenEventHandle | 特性不支持 | EE1005 | 仅返回错误码 | REPORT_INPUT_ERROR上报 |
| 258 | IpcOpenEventHandle | 空指针 | EE1004 | 仅返回错误码 | REPORT_INPUT_ERROR上报 |

### EE错误码分布

- **EE1005 (系统/设备不支持)**: 3处
- **EE1004 (空指针+函数失败)**: 1处

---

## B类整改详情(内部错误,仅改语法)

### 整改模式

**统一整改规范**:
- 句式: `"Failed to xxx. Reason: xxx failed, error=%#x."`
- 完整动词: `allocate/configure/query/synchronize`等
- 句号结尾: 所有日志消息以句号结束

### 整改位置汇总表(按函数分类)

#### IpcVaAndPaOperation函数 (7处)

| 原行号 | 原日志消息 | 整改后日志消息 | 驱动接口 |
|-------|-----------|---------------|---------|
| 34-35 | `ipc event setup failed` | `Failed to setup ipc event. Reason: ReserveMemAddress failed` | ReserveMemAddress |
| 43-44 | `ipc event setup failed` | `Failed to setup ipc event. Reason: MallocPhysical failed` | MallocPhysical |
| 49-50 | `ipc event setup failed` | `Failed to setup ipc event. Reason: MapMem failed` | MapMem |
| 53-54 | `ipc event MemSetSync failed` | `Failed to setup ipc event. Reason: MemSetSync failed` | MemSetSync |
| 57-58 | `ipc event setup failed` | `Failed to setup ipc event. Reason: ExportToShareableHandle failed` | ExportToShareableHandle |
| 60-61 | `ipc event setup failed` | `Failed to setup ipc event. Reason: SetMemShareHandleDisablePidVerify failed` | SetMemShareHandleDisablePidVerify |
| 70-71 | `ipc event setup failed` | `Failed to setup ipc event. Reason: MemSetAccess failed` | MemSetAccess |

#### IpcHandleAllocAndExport函数 (6处)

| 原行号 | 原日志消息 | 整改后日志消息 | 驱动接口 |
|-------|-----------|---------------|---------|
| 85-86 | `ipc event ReserveMemAddress failed` | `Failed to allocate ipc handle. Reason: ReserveMemAddress failed` | ReserveMemAddress |
| 93-94 | `ipc event MallocPhysical failed` | `Failed to allocate ipc handle. Reason: MallocPhysical failed` | MallocPhysical |
| 99-100 | `ipc event setup failed` | `Failed to allocate ipc handle. Reason: MapMem failed` | MapMem |
| 103-104 | `ipc event MemSetSync failed` | `Failed to allocate ipc handle. Reason: MemSetSync failed` | MemSetSync |
| 111-112 | `ipc event setup failed` | `Failed to allocate ipc handle. Reason: ExportToShareableHandle failed` | ExportToShareableHandle |
| 114-115 | `ipc event setup failed` | `Failed to allocate ipc handle. Reason: SetMemShareHandleDisablePidVerify failed` | SetMemShareHandleDisablePidVerify |

#### Setup函数 (3处)

| 原行号 | 原日志消息 | 整改后日志消息 |
|-------|-----------|---------------|
| 137-138 | `ipc event setup failed` | `Failed to setup ipc event. Reason: GetAllocationGranularity failed` |
| 147-148 | `ipc event IpcVaAndPaOperation failed` | `Failed to setup ipc event. Reason: IpcVaAndPaOperation failed` |
| 152-153 | `ipc event IpcHandleAllocAndExport failed` | `Failed to setup ipc event. Reason: IpcHandleAllocAndExport failed` |

#### IpcHandleAllocAndImport函数 (3处)

| 原行号 | 原日志消息 | 整改后日志消息 |
|-------|-----------|---------------|
| 178-179 | `ipc event open failed` | `Failed to open ipc event. Reason: ReserveMemAddress failed` |
| 186-187 | `ipc event open failed` | `Failed to open ipc event. Reason: ImportFromShareableHandle failed` |
| 192-193 | `ipc event open failed` | `Failed to open ipc event. Reason: MapMem failed` |

#### EnableP2PForIpc函数 (1处)

| 原行号 | 原日志消息 | 整改后日志消息 |
|-------|-----------|---------------|
| 203-204 | `ipc GetPhyDevIdByMemShareHandle failed` | `Failed to enable p2p for ipc. Reason: GetPhyDevIdByMemShareHandle failed` |

#### IpcMemHandleImport函数 (3处)

| 原行号 | 原日志消息 | 整改后日志消息 |
|-------|-----------|---------------|
| 220-221 | `ipc event open failed` | `Failed to import ipc memory handle. Reason: ReserveMemAddress failed` |
| 230-231 | `ipc event open failed` | `Failed to import ipc memory handle. Reason: ImportFromShareableHandle failed` |
| 240-241 | `ipc event open failed` | `Failed to import ipc memory handle. Reason: MapMem failed` |

#### IpcOpenEventHandle函数 (5处)

| 原行号 | 原日志消息 | 整改后日志消息 |
|-------|-----------|---------------|
| 270-271 | `ipc event open failed` | `Failed to open ipc event. Reason: GetAllocationGranularity failed` |
| 280-281 | `ipc event IpcHandleAllocAndImport failed` | `Failed to open ipc event. Reason: IpcHandleAllocAndImport failed` |
| 288-289 | `ipc event enable p2p failed` | `Failed to open ipc event. Reason: EnableP2PForIpc failed` |
| 293-294 | `ipc event IpcHandleAllocAndImport failed` | `Failed to open ipc event. Reason: IpcMemHandleImport failed` |
| 298-299 | `ipc event IpcHandleAllocAndImport failed` | `Failed to open ipc event. Reason: IpcMemHandleImport failed` |

#### IpcEventRecord函数 (4处)

| 原行号 | 原日志消息 | 整改后日志消息 |
|-------|-----------|---------------|
| 335-336 | `Failed to alloc task when ipc record` | `Failed to allocate task for ipc record` |
| 339-340 | `context is abort` | `Failed to get ipc record index. Reason: context is abort` |
| 351-352 | `mem write value init failed` | `Failed to initialize mem write value task` |
| 360 | `Failed to submit ipc task, retCode=` | `Failed to submit ipc task. error=` (已符合规范) |

#### IpcEventWait函数 (3处)

| 原行号 | 原日志消息 | 整改后日志消息 |
|-------|-----------|---------------|
| 388-390 | `task alloc fail err:` | `Failed to allocate task for ipc wait. error=` |
| 403-404 | `mem wait value init failed` | `Failed to initialize mem wait value task` |
| 410 | `Failed to submit wait task, retCode=` | `Failed to submit wait task. error=` (已符合规范) |

#### IpcEventQuery/IpcEventSync函数 (3处)

| 原行号 | 函数 | 原日志消息 | 整改后日志消息 |
|-------|------|-----------|---------------|
| 421 | IpcEventQuery | `context is abort` | `Failed to query ipc event status. Reason: context is abort` |
| 444 | IpcEventSync | `context is abort` | `Failed to synchronize ipc event. Reason: context is abort` |
| 459 | IpcEventSync | `context is abort` | `Failed to synchronize ipc event. Reason: context is abort` |

---

## C类整改详情(防御性编程,不改)

### 整改位置

| 行号 | 函数 | 错误类型 | 整改说明 |
|-----|------|---------|---------|
| 518 | ReleaseDrvResource | 空指针检查 | 保持原宏,添加注释说明防御性编程 |
| 519 | ReleaseDrvResource | 空指针检查 | 保持原宏,添加注释说明防御性编程 |

**防御性编程原因**:
- `device_`: IpcEvent构造时传入,理论上不会为nullptr
- `device_->Driver_()`: Device构造时创建Driver,理论上不会为nullptr

**整改策略**: 仅添加注释说明防御性编程,保持原宏不变

---

## 整改关键改动

### 1. 添加必要头文件

```cpp
#include "error_message_manage.hpp"
```

### 2. 用户错误上报示例

**整改前**:
```cpp
COND_RETURN_WARN((!(NpuDriver::CheckIsSupportFeature(...))), 
    RT_ERROR_FEATURE_NOT_SUPPORT, "Not support Ipc event in current drv version");
```

**整改后**:
```cpp
if (!(NpuDriver::CheckIsSupportFeature(...))) {
    REPORT_INPUT_ERROR("EE1005", 
        "The current system or device does not support %s.", "IpcEvent");
    return RT_ERROR_FEATURE_NOT_SUPPORT;
}
```

### 3. 内部错误语法优化示例

**整改前**:
```cpp
COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error,
    "ipc event setup failed, error=%#x.", static_cast<uint32_t>(error));
```

**整改后**:
```cpp
COND_RETURN_ERROR_MSG_INNER(error != RT_ERROR_NONE, error,
    "Failed to setup ipc event. Reason: ReserveMemAddress failed, error=%#x.", static_cast<uint32_t>(error));
```

---

## 整改收益

### 1. 用户错误上报
- 用户可感知的错误现在通过结构化错误上报机制上报
- 用户可通过错误码(EE1005、EE1004)快速定位问题
- 错误消息符合 error_code.json 定义的标准格式

### 2. 日志描述标准化
- 所有内部错误日志统一使用 `"Failed to xxx"` 句式
- 使用完整动词(allocate/configure/query/synchronize)
- 所有日志消息以句号结尾,符合语法规范

### 3. 错误分类清晰
- 用户错误与内部错误明确区分
- 防御性编程场景添加注释说明
- 避免重复上报结构化错误

---

## 整改验证清单

### 错误码与上报
- [✓] 用户错误使用 EE1001-EE1020
- [✓] 内部错误使用仅日志(不上报结构化错误)
- [✓] 用户错误使用 `REPORT_INPUT_ERROR` 上报
- [✓] 用户错误指导自闭环
- [✓] 错误码选择正确
- [✓] Arglist参数匹配

### 业务逻辑
- [✓] **不修改返回值**(保持原有 RTError)
- [✓] **不修改日志级别**(ERROR保持ERROR)
- [✓] **不整改 RT_LOG_ERROR 等普通日志**

### 代码质量
- [✓] 内部日志使用 "Failed to" 句式
- [✓] 使用完整动词+句号
- [✓] 日志描述合理,无语法错误

---

## 整改总结

本次整改共修改44处错误处理代码,主要成果如下:

1. **用户错误上报**: 4处用户可感知的错误现在通过结构化错误上报机制上报,用户可通过EE错误码快速定位问题
2. **日志描述标准化**: 38处内部错误日志统一优化为标准格式,提升问题定位效率
3. **防御性编程说明**: 2处防御性编程场景添加注释说明,明确理论上不会出现的原因

整改后的代码符合 runtime-errmsg-rectification skill 规范,提升了错误信息的可读性和用户问题定位效率。

---

## 参考文件

- **整改规范**: runtime-errmsg-rectification skill
- **错误码定义**: `D:\runtime\src\dfx\error_manager\error_code.json`
- **参考示例**: `D:\runtime\src\runtime\core\src\engine\stars\stars_engine.cc`
- **目标文件**: `D:\runtime\src\runtime\core\src\event\ipc_event.cc`

---

**整改完成时间**: 2025年
**整改人**: Claude Agent (runtime-errmsg-rectification skill)