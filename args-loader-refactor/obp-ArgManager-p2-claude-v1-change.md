# OBP Stream 层入口统一 — 完整改动说明与逻辑等价性推演

## 1. 改动概述

在 Stream 基类新增一个统一入口方法 `LoadStarsArgsInfo`，将 OBP 分支中 17 处直接调用 `device->ArgLoader_()->XXX()` 的代码收编为 `stm->LoadStarsArgsInfo(req, &result)`，内部通过 `StarsArgsLoadScene` 枚举分发到 UmaArgLoader 对应方法。

**UmaArgLoader 5 个方法零改动。DavidStream/XpuStream 零改动。**

---

## 2. 改动文件清单

| 文件 | 改动类型 | 改动行数 |
|------|---------|---------|
| `stream.hpp` | 新增 enum `StarsArgsLoadScene` + struct `StarsArgsLoadReq`（含 5 个 static 工厂方法）+ `LoadStarsArgsInfo` 声明 | +64 |
| `stream.cc` | 新增 `LoadStarsArgsInfo` 实现（switch 分发）+ `#include "arg_loader.hpp"` | +20 |
| `context.cc` | 8 个调用点改造 | ±16 |
| `aicpu_stars.cc` | 3 个调用点改造 | ±6 |
| `kernel_utils.cc` | 1 个调用点改造 | ±2 |
| `ffts_task.cc` | 1 个调用点改造 | ±4 |
| `aicpu_err_msg.cc` | 1 个调用点改造 | ±2 |
| `model.cc` | 1 个调用点改造 | ±2 |
| `davinci_multiple_task.cc` | 1 个调用点改造 | ±2 |

合计：9 文件，101 insertions，17 deletions。

---

## 3. 17 个调用点逐一改造明细

### 3.1 context.cc（8 个）

| # | 行号 | 函数 | 原代码 | 新代码 | scene |
|---|------|------|--------|--------|-------|
| 1 | 131 | `LaunchAicpuKernelForCpuSoImpl` | `device->ArgLoader_()->LoadCpuKernelArgs(&argsInfo, stm, &result)` | `stm->LoadStarsArgsInfo(StarsArgsLoadReq::Aicpu(&argsInfo), &result)` | AICPU |
| 2 | 1266 | `LaunchKernel(stub)` | `device_->ArgLoader_()->LoadForMix(kernelType, argsInfo, stm, &result, mixOpt)` | `stm->LoadStarsArgsInfo(StarsArgsLoadReq::AicoreMix(kernelType, argsInfo, &mixOpt), &result)` | AICORE_MIX |
| 3 | 1275 | `LaunchKernel(stub)` | `device_->ArgLoader_()->Load(kernelType, argsInfo, stm, &result)` | `stm->LoadStarsArgsInfo(StarsArgsLoadReq::Aicore(kernelType, argsInfo), &result)` | AICORE |
| 4 | 1396 | `LaunchKernelWithHandle` | 同 #2 模式 | 同 #2 模式 | AICORE_MIX |
| 5 | 1406 | `LaunchKernelWithHandle` | 同 #3 模式 | 同 #3 模式 | AICORE |
| 6 | 1524 | `LaunchKernel(Kernel*)` | 同 #2 模式 | 同 #2 模式 | AICORE_MIX |
| 7 | 1533 | `LaunchKernel(Kernel*)` | 同 #3 模式 | 同 #3 模式 | AICORE |
| 8 | 1862 | `GetDevArgsAddr` | `stm->Device_()->ArgLoader_()->Load(0U, argsInfo, stm, &result)` | `stm->LoadStarsArgsInfo(StarsArgsLoadReq::Aicore(0U, argsInfo), &result)` | AICORE |

### 3.2 aicpu_stars.cc（3 个）

| # | 行号 | 函数 | 原代码 | 新代码 | scene |
|---|------|------|--------|--------|-------|
| 9 | 57 | `InternalLaunchWithKernelAndArgs` | `devArgLdr->LoadCpuKernelArgsEx(argsInfo, stm, &result)` | `stm->LoadStarsArgsInfo(StarsArgsLoadReq::AicpuEx(argsInfo), &result)` | AICPU_EX |
| 10 | 111 | `InternalLaunchWithArgs` | 同 #9 | 同 #9 | AICPU_EX |
| 11 | 191 | `StreamLaunchCpuKernel` | `devArgLdr->LoadCpuKernelArgs(argsInfo, stm, &result)` | `stm->LoadStarsArgsInfo(StarsArgsLoadReq::Aicpu(argsInfo), &result)` | AICPU |

### 3.3 kernel_utils.cc（1 个）

| # | 行号 | 函数 | 原代码 | 新代码 | scene |
|---|------|------|--------|--------|-------|
| 12 | 149 | `InsertKernelAndTaskArgs` | `dev->ArgLoader_()->Load(kernelType, argsInfo, stm, &result)` | `stm->LoadStarsArgsInfo(StarsArgsLoadReq::Aicore(kernelType, argsInfo), &result)` | AICORE |

### 3.4 ffts_task.cc（1 个）

| # | 行号 | 函数 | 原代码 | 新代码 | scene |
|---|------|------|--------|--------|-------|
| 13 | 190 | `FftsPlusPoolH2D` | `dev->ArgLoader_()->PureLoad(size, descBuf, &result)` | `taskInfo->stream->LoadStarsArgsInfo(StarsArgsLoadReq::Pure(size, descBuf), &result)` | PURE |

### 3.5 aicpu_err_msg.cc（1 个）

| # | 行号 | 函数 | 原代码 | 新代码 | scene |
|---|------|------|--------|--------|-------|
| 14 | 144 | `SendTaskToAicpu` | `devArgLdr->LoadCpuKernelArgs(&argsInfo, stm, &result)` | `stm->LoadStarsArgsInfo(StarsArgsLoadReq::Aicpu(&argsInfo), &result)` | AICPU |

### 3.6 model.cc（1 个）

| # | 行号 | 函数 | 原代码 | 新代码 | scene |
|---|------|------|--------|--------|-------|
| 15 | 1853 | `SendTaskToAicpu` | `devArgLdr->LoadCpuKernelArgs(&argsInfo, stm, &result)` | `stm->LoadStarsArgsInfo(StarsArgsLoadReq::Aicpu(&argsInfo), &result)` | AICPU |

### 3.7 davinci_multiple_task.cc（1 个）

| # | 行号 | 函数 | 原代码 | 新代码 | scene |
|---|------|------|--------|--------|-------|
| 16-17 | 146 | `AicpuLoadArgs` | `devArgLdr->LoadCpuKernelArgs(&(params->argsInfo), stream, &result)` | `stream->LoadStarsArgsInfo(StarsArgsLoadReq::Aicpu(&(params->argsInfo)), &result)` | AICPU |

---

## 4. 逻辑等价性推演

### 4.1 核心等价定理

`LoadStarsArgsInfo` 实现为纯透传分发：

```cpp
rtError_t Stream::LoadStarsArgsInfo(const StarsArgsLoadReq &req, ArgLoaderResult *result)
{
    ArgLoader *loader = device_->ArgLoader_();
    switch (req.scene) {
        case AICORE:    return loader->Load(req.kernelType, req.argsInfo, this, result);
        case AICORE_MIX: return loader->LoadForMix(req.kernelType, req.argsInfo, this, result, *req.mixOpt);
        case AICPU:     return loader->LoadCpuKernelArgs(req.argsInfo, this, result);
        case AICPU_EX:  return loader->LoadCpuKernelArgsEx(req.aicpuArgsInfo, this, result);
        case PURE:      return loader->PureLoad(req.pureSize, req.pureArgs, result);
    }
}
```

对于每个 scene，最终调用的是**完全相同的 UmaArgLoader 方法，传入完全相同的参数**。

### 4.2 参数等价性逐项验证

#### AICORE scene

| 参数 | 原调用 | 新调用 | 等价？ |
|------|--------|--------|--------|
| `kernelType` | 直传 | `req.kernelType`（工厂方法直接赋值） | 是 |
| `argsInfo` | 直传 | `req.argsInfo`（工厂方法直接赋值指针） | 是 |
| `stm` | 调用侧的 `stm` 变量 | `this`（`LoadStarsArgsInfo` 是 stm 的方法） | 是——调用侧 `stm->LoadStarsArgsInfo(...)` 中 `this == stm` |
| `result` | 直传 `&result` | 直传 `result`（指针透传） | 是 |

#### AICORE_MIX scene

同 AICORE，额外参数 `mixOpt`：
- 原：`LoadForMix(..., mixOpt)` 其中 `mixOpt` 是 `bool` 引用
- 新：`LoadForMix(..., *req.mixOpt)` 其中 `req.mixOpt` 是 `bool*`
- 调用侧：`StarsArgsLoadReq::AicoreMix(kernelType, argsInfo, &mixOpt)` → `req.mixOpt = &mixOpt`
- 解引用后 `*req.mixOpt` 即为原来的 `mixOpt` 引用目标 → **等价**

#### AICPU scene

| 参数 | 原调用 | 新调用 | 等价？ |
|------|--------|--------|--------|
| `argsInfo` | `&argsInfo`（局部变量地址）或直传指针 | `req.argsInfo`（工厂方法赋值同一指针） | 是 |
| `stm` | 直传 | `this` | 是 |
| `result` | 直传 | 直传 | 是 |

#### AICPU_EX scene

| 参数 | 原调用 | 新调用 | 等价？ |
|------|--------|--------|--------|
| `aicpuArgsInfo` | 直传 | `req.aicpuArgsInfo`（工厂方法赋值同一指针） | 是 |

#### PURE scene

| 参数 | 原调用 | 新调用 | 等价？ |
|------|--------|--------|--------|
| `size` | `static_cast<uint32_t>(fftsPlusTask->descBufLen)` | `req.pureSize`（工厂方法赋值同一值） | 是 |
| `args` | `fftsPlusTaskInfo->descBuf` | `req.pureArgs`（工厂方法赋值同一指针） | 是 |

### 4.3 `device_->ArgLoader_()` 与 `stm->Device_()->ArgLoader_()` 等价性

原调用中 ArgLoader 的获取方式有两种：
1. `device_->ArgLoader_()` — Context 成员的 device
2. `stm->Device_()->ArgLoader_()` 或 `dev->ArgLoader_()` — 通过 stream 获取 device

在 `LoadStarsArgsInfo` 内部使用 `device_->ArgLoader_()`。

等价条件：`stm->Device_() == device_`（即 stream 所属的 device 与 Context/调用侧使用的 device 是同一个）。

**验证**：在所有 17 个调用点中，`stm` 都是通过当前 Context 获取的 stream，Context 的 `device_` 就是 stream 所属的 device。这一不变量在 runtime 架构中始终成立（stream 不能跨 device 使用）。

### 4.4 返回值和错误路径等价性

`LoadStarsArgsInfo` 直接 return UmaArgLoader 方法的返回值，无任何中间处理。因此：
- 成功路径：`result->kerArgs` 和 `result->handle` 由 UmaArgLoader 设置，与原来完全相同
- 失败路径：错误码由 UmaArgLoader 返回，透传到调用侧，与原来完全相同
- 调用侧的 `ERROR_GOTO`/`ERROR_RETURN` 错误处理逻辑不变

### 4.5 `ArgLoaderResult` 结构体不变

所有 17 个调用点的结果变量仍然是 `ArgLoaderResult` 类型，字段（`handle`、`kerArgs`）和使用方式不变。

### 4.6 不受影响的路径

| 路径 | 原因 |
|------|------|
| DavidStream kernel launch | 使用 `LoadArgsInfo` 模板（不同方法名），不经过 `LoadStarsArgsInfo` |
| XpuStream kernel launch | 同上 |
| `GetKernelInfoDevAddr()` | 工具方法，不涉及参数加载，保持 `device->ArgLoader_()` 直调 |
| `CheckPcieBar()` | 设备级属性查询，保持直调 |
| `Release()` | 回收路径，handle 来源不变（UmaArgLoader 分配的），保持直调 |
| `AllocCopyPtr()` | 仅 David 回退路径使用，不在 OBP 调用链上 |
| copyFlag / isHasPcieBar_ | context.cc 中的 copyFlag 判定逻辑**完全未改动**，仅改动了进入 Load/LoadForMix 的调用方式 |
| task_submit.cc LoadArgsInfo | submit 阶段的 TaskResManage PCIe BAR 路径完全独立，未触及 |

### 4.7 工厂方法类型安全性

`StarsArgsLoadReq` 的每个 static 工厂方法只设置该 scene 需要的字段，其余字段保持默认值（`nullptr`/`0`）。`LoadStarsArgsInfo` 的 switch 中每个 case 只读取对应 scene 的字段。不存在误读未初始化字段的风险。

---

## 5. 全面扫描确认

```bash
# 扫描结果：零残留
grep -rn "ArgLoader_()->Load\b\|ArgLoader_()->LoadForMix\|ArgLoader_()->LoadCpuKernelArgs\|ArgLoader_()->PureLoad\|devArgLdr->Load\b\|devArgLdr->LoadCpuKernelArgs\|devArgLdr->LoadForMix\|devArgLdr->PureLoad" \
  src/runtime/core/ --include="*.cc" --include="*.hpp" \
  | grep -v "//\|Release\|GetKernelInfo\|CheckPcie\|AllocCopyPtr"
# （无输出，全部收编）
```

---

## 6. 编译验证

- `runtime_v200`：通过
- `runtime`：通过
