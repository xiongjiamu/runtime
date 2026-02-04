# Cond & Label 接口重构报告

## 1. 背景
为了更好地支持不同平台（David 和 Stars）的差异化实现，同时保持代码结构的清晰和统一，我们需要对 Cond 和 Label 相关的 API 进行重构。主要目标是将特定的实现从通用的 `Context` 类中解耦出来，改为使用全局函数接口，并根据平台区分源文件。

## 2. 主要修改内容

### 2.1 文件重命名与创建
*   **重命名**: 将 `src/launch/cond_c.cc` 重命名为 `src/launch/cond_david.cc`，用于存放 David 平台的 Cond 接口实现。
*   **新建**:
    *   `src/launch/cond_stars.cc`: 用于存放 Stars 平台的 Cond 接口实现。
    *   `src/launch/label_stars.cc`: 用于存放 Stars 平台的 Label 接口实现。
    *   `inc_c/label_c.hpp`: 新增 Label 相关的全局接口声明。
*   **更新**:
    *   `inc_c/cond_c.hpp`: 更新了 Cond 相关的全局接口声明，包括 `CondStreamActive` 等。

### 2.2 API 重构 (Context -> 全局函数)
将原属于 `Context` 类的成员函数迁移为全局函数，并在不同平台的源文件中进行差异化实现。

*   **StreamActive 迁移**:
    *   原调用: `ctx->StreamActive(...)`
    *   新接口: `CondStreamActive(...)`
    *   说明: `stream.cc` 中的调用已更新为 `CondStreamActive`，并添加了 `cond_c.hpp` 头文件引用。
*   **Label 接口迁移**:
    *   `LabelCreate` / `LabelCreateV2` / `LabelCreateEx` / `LabelCreateExV2`
    *   `LabelDestroy`
    *   `LabelListCpy`
    *   `LabelSwitchByIndex`
*   **StreamSwitch 接口迁移**:
    *   `StreamSwitchEx`
    *   `StreamSwitchN`

### 2.3 Context 类清理
*   移除了 `inc/context/context.hpp` 中上述已迁移的成员函数声明。
*   移除了 `src/context/context.cc` 中对应的函数实现。

### 2.4 调用点更新
*   更新了 `src/api_impl/api_impl.cc`，将原来对 `Context` 成员函数的调用替换为新的全局函数调用。
*   修正了 `src/launch/label_stars.cc` 中因为 `goto` 语句导致的变量作用域 (`Context *ctx`) 问题。

### 2.5 构建系统更新
更新了 CMake 脚本以适配文件变更，并确保正确的头文件包含路径：
*   **src/runtime/feature/v200.cmake**: 包含 `cond_david.cc` 等文件。
*   **src/runtime/feature/tiny.cmake**: 包含 `cond_david.cc` 等文件。
*   **src/runtime/feature/cmodel.cmake**: 添加了 `cond_stars.cc` 和 `label_stars.cc`，并确保包含 `inc_c` 目录。
*   **src/runtime/feature/runtime.cmake**: 为 `runtime_v100` 添加了 `inc_c` 头文件包含路径。

### 2.6 API 变更对比 (OBP vs David)

下表详细列出了 Cond & Label 相关 API 在重构前后的实现路径变化。

| 序号 | rt接口名称 | 修改前 OBP 实现 | 修改前 David 实现 | 修改后 OBP 实现 | 修改后 David 实现 |
|---|---|---|---|---|---|
| **6.20** | `rtStreamSwitchEx` | `Context::StreamSwitchEx` | `CondStreamSwitchEx` | `CondStreamSwitchExForStars` | `CondStreamSwitchEx` |
| **6.21** | `rtStreamSwitchN` | `Context::StreamSwitchN` | `(无直接对应, 或未实现)` | `CondStreamSwitchNForStars` | `(维持原状)` |
| **14.7** | `rtStreamSwitch` | `Context::StreamSwitchEx` (映射) | `CondStreamSwitchEx` (映射) | `CondStreamSwitchExForStars` (映射) | `CondStreamSwitchEx` (映射) |
| **14.8** | `rtStreamActive` | `Context::StreamActive` | `CondStreamActive` | `CondStreamActiveForStars` | `CondStreamActive` |
| **14.9** | `rtLabelCreate` | `Context::LabelCreate` | `Context::LabelCreate` (继承) | `LabelCreateForStars` | `Context::LabelCreate` (继承) |
| **14.10** | `rtLabelCreateV2` | `Context::LabelCreate` | `Context::LabelCreate` (继承) | `LabelCreateForStars` | `Context::LabelCreate` (继承) |
| **14.11** | `rtLabelCreateEx` | `Context::LabelCreate` | `Context::LabelCreate` (继承) | `LabelCreateForStars` | `Context::LabelCreate` (继承) |
| **14.12** | `rtLabelCreateExV2` | `Context::LabelCreate` | `Context::LabelCreate` (继承) | `LabelCreateForStars` | `Context::LabelCreate` (继承) |
| **14.13** | `rtLabelListCpy` | `Context::LabelListCpy` | `Context::LabelListCpy` (继承) | `LabelListCpyForStars` | `Context::LabelListCpy` (继承) |
| **14.14** | `rtLabelDestroy` | `Context::LabelDestroy` | `Context::LabelDestroy` (继承) | `LabelDestroyForStars` | `Context::LabelDestroy` (继承) |
| **14.16** | `rtLabelSwitchByIndex` | `Context::LabelSwitchByIndex` | `CondLabelSwitchByIndex` | `LabelSwitchByIndexForStars` | `CondLabelSwitchByIndex` |

**说明：**
*   **OBP (Stars)**: 修改前主要依赖 `Context` 类的成员函数；修改后全面迁移至 `src/launch/cond_stars.cc` 和 `src/launch/label_stars.cc` 中的全局函数（`ForStars` 后缀）。
*   **David**: 修改前部分接口（如 `StreamActive`）已通过 `CondXXX` 全局函数实现（在 `cond_c.cc`）；修改后这些实现被移动到 `src/launch/cond_david.cc`，函数名保持不变，文件位置发生变更。未被 Override 的接口（如 `LabelCreate`）在 David 上通常沿用基类或通用实现。

## 3. 验证结果
通过 `build.sh`及 `make` 命令验证了重构后的代码编译通过：
*   **runtime_v100**: 编译成功 (对应 David/通用 路径)。
*   **runtime_model_v200**: 编译成功 (对应 Stars/Model 路径)。

## 4. 结论
Cond & Label 接口的重构工作已完成。代码结构实现了平台解耦，API 调用方式已统一更新，且构建验证通过。
