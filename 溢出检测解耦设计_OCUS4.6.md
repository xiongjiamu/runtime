# Runtime 溢出检测解耦设计文档 (OPUS 4.6 分析)

## 文档信息

- **创建时间**: 2026-05-09
- **分析模型**: Claude Opus 4.6
- **目标**: 解耦溢出检测状态和溢出检测开关
- **核心需求**: INFNAN 模式下能获取溢出检测状态，不受 overflowSwitch 控制

---

## 一、现有逻辑分析

### 1.1 核心数据流

```
rtSetDeviceSatMode(mode) → Device/Runtime 记录 satMode
                                    ↓
Stream 创建时 → SetSatMode(device->GetSatMode()) → stream.satMode_
                                    ↓
rtSetStreamOverflowSwitch(stm, flag) → 检查 satMode==SATURATION → stm->SetOverflowSwitch(true)
                                    ↓
Kernel Task 提交 → sqe->overflowEn = stm->IsOverflowEnable()
                                    ↓
                    IsOverflowEnable() = isDebugRegister_ || isOverflowSwitchOn_
                                    ↓
硬件执行 → 若 overflowEn=1 → 将溢出状态写入 overflowAddr
                                    ↓
rtNpuGetFloatStatus → 从 overflowAddr 读取溢出状态
```

### 1.2 关键限制点

| 位置 | 限制 | 文件:行号 |
|------|------|-----------|
| `SetStreamOverflowSwitch` | 仅饱和模式可设置开关 | `api_impl.cc:6646` |
| `IsOverflowEnable()` | 仅依赖 `isOverflowSwitchOn_` 和 `isDebugRegister_` | `stream.hpp:691-693` |
| SQE 构造 | `overflowEn` 完全由 `IsOverflowEnable()` 决定 | `davinci_kernel_task_v200_base.cc:41` |

### 1.3 当前限制链路（INFNAN 模式）

```
用户调用 rtSetStreamOverflowSwitch (INFNAN 模式)
    ↓
ApiImpl::SetStreamOverflowSwitch 返回 RT_ERROR_FEATURE_NOT_SUPPORT
    ↓
isOverflowSwitchOn_ 保持 false
    ↓
IsOverflowEnable() 返回 false（若无 debug 注册）
    ↓
overflowEn = 0 传递给硬件
    ↓
硬件不上报溢出状态到 overflowAddr_
    ↓
rtNpuGetFloatStatus 读不到有效数据
```

**结论：** inf/nan 模式下，`rtSetStreamOverflowSwitch` 被拒绝 → `isOverflowSwitchOn_` 永远为 false → 若无 debug 注册，`IsOverflowEnable()` 返回 false → SQE 中 `overflowEn=0` → 硬件不上报溢出状态 → `rtNpuGetFloatStatus` 读不到有效数据。

---

## 二、关键代码位置

### 2.1 SetStreamOverflowSwitch 的模式限制

**文件**: `src/runtime/core/src/api_impl/api_impl.cc:6639-6654`

```cpp
rtError_t ApiImpl::SetStreamOverflowSwitch(Stream * const stm, const uint32_t flags)
{
    Context * const curCtx = CurrentContext();
    CHECK_CONTEXT_VALID_WITH_RETURN(curCtx, RT_ERROR_CONTEXT_NULL);

    rtFloatOverflowMode_t overflowModel = RT_OVERFLOW_MODE_UNDEF;
    (void)GetDeviceSatMode(&overflowModel);
    // 关键限制：仅饱和模式支持
    COND_RETURN_AND_MSG_OUTER((overflowModel != RT_OVERFLOW_MODE_SATURATION), RT_ERROR_FEATURE_NOT_SUPPORT, 
        ErrorCode::EE1006, __func__, "only saturation mode " + std::to_string(RT_OVERFLOW_MODE_SATURATION) 
        + " is supported, current mode " + std::to_string(overflowModel));

    Stream * const targetStm = (stm == nullptr) ? curCtx->DefaultStream_() : stm;
    return curCtx->SetStreamOverflowSwitch(targetStm, flags);
}
```

### 2.2 IsOverflowEnable（修改前）

**文件**: `src/runtime/core/src/stream/stream.hpp:691-694`

```cpp
bool IsOverflowEnable(void) const
{
    return (isDebugRegister_ || isOverflowSwitchOn_);
}
```

### 2.3 SQE 中 overflowEn 的设置

**文件**: `src/runtime/core/src/task/task_info/davinci/davinci_kernel_task_v200_base.cc:41`

```cpp
sqe->overflowEn = stm->IsOverflowEnable();
```

### 2.4 Stream 的 satMode_ 来源

Stream 创建时从 Device 同步 satMode：

**文件**: `src/runtime/core/src/stream/stream.cc:727, 847, 1002`

```cpp
SetSatMode(device_->GetSatMode());
```

Stream 已有 `satMode_` 成员变量（`stream.hpp:1627`），无需新增。

---

## 三、解耦设计方案

### 3.1 核心思路

在 inf/nan 模式下，让 `IsOverflowEnable()` 无条件返回 true，使硬件始终上报溢出状态，从而解耦溢出检测状态获取与溢出检测开关。

### 3.2 修改点：IsOverflowEnable 方法

**文件**: `src/runtime/core/src/stream/stream.hpp:691-694`

**修改前：**
```cpp
bool IsOverflowEnable(void) const
{
    return (isDebugRegister_ || isOverflowSwitchOn_);
}
```

**修改后：**
```cpp
bool IsOverflowEnable(void) const
{
    if (satMode_ == RT_OVERFLOW_MODE_INFNAN) {
        return true;
    }
    return (isDebugRegister_ || isOverflowSwitchOn_);
}
```

### 3.3 不修改的部分

- **`SetStreamOverflowSwitch` 的模式限制保持不变**：inf/nan 模式不需要也不应该操作这个开关，溢出检测是无条件的
- **warn/debug 模式行为不变**：通过 `isDebugRegister_` 控制，走 `rtDebugRegister` 路径，不受本次修改影响
- **`rtNpuGetFloatStatus` 获取路径无需修改**：它本身不检查 overflow switch，只是从 `overflowAddr` 读数据

---

## 四、行为对比

| 场景 | 原行为 | 新行为 |
|------|-------|-------|
| **INFNAN + overflowSwitch 未设置** | overflowEn=0，不上报 | overflowEn=1，强制上报 |
| **INFNAN + rtNpuGetFloatStatus** | 无法获取（无上报） | 可以获取溢出状态 |
| **SATURATION(warn) + overflowSwitch=off** | overflowEn=0，不上报 | 保持不变 |
| **SATURATION(warn) + overflowSwitch=on** | overflowEn=1，上报 | 保持不变 |
| **SATURATION(debug) + debugRegister** | overflowEn=1，上报 | 保持不变 |

---

## 五、影响范围

- **仅修改 `IsOverflowEnable()` 一处逻辑**
- Stream 已有 `satMode_` 字段，创建时从 Device 同步，无需新增成员
- 所有调用 `IsOverflowEnable()` 的位置自动生效：
  - `stream_sqcq_manage.cc:76, 126, 167` — Stream SQ/CQ 分配
  - `davinci_kernel_task_v200_base.cc:41` — Kernel Task SQE 构造
  - `davinci_kernel_task.cc:749` — STARS SQE 中断方向设置

---

## 六、风险评估

| 影响类型 | 评估 |
|---------|------|
| **功能影响** | 仅影响 INFNAN 模式下的溢出检测行为 |
| **性能影响** | INFNAN 模式强制开启上报，可能轻微影响性能（需实测） |
| **兼容性影响** | 无破坏性变更，SATURATION 模式保持不变 |
| **硬件前提** | 硬件无条件检测溢出，overflowEn=1 时上报到 overflowAddr |
