# Cond & Label 接口对比分析

## 梳理说明

- **序号**：对应提供的接口清单序号。
- **David 实现**：`ApiImplDavid` 中的调用栈（至少 2 层）。若未重写，标记为 **Base**。
- **OBP 实现**：`ApiImpl` 中的调用栈（至少 2 层）。
- **一致性**：判断 David 是否复用 OBP 逻辑。若不一致，说明 David 进行了 **Override**（通常涉及 `Cond` 模块调用）。
- **OBP 是否使用 Context**：指 OBP 实现是否调用了 `Context::Method`。
- **是否需要重构**：基于一致性判断是否需要统一实现。
- **是否完成**：重构任务的完成状态。

---

## Cond & Label 接口对比表

| 序号 | 接口名称 | David 实现 (`ApiImplDavid`) | OBP 实现 (`ApiImpl`) | 是否一致 (原因) | OBP 使用 Context? | 是否需要重构 | 是否完成 |
|------|----------|------------------------------|----------------------|------------------|-------------------|--------------|----------|
| **6.20** | `rtStreamSwitchEx` | `ApiImplDavid::StreamSwitchEx` -> `CondStreamSwitchEx` | `ApiImpl::StreamSwitchEx` -> `Context::StreamSwitchEx` | **不一致** (David 重写，调 Cond 模块) | **是** | **是** | ☐ |
| **6.21** | `rtStreamSwitchN` | `ApiImplDavid::StreamSwitchN` -> **(无操作/直接返回)** | `ApiImpl::StreamSwitchN` -> `Context::StreamSwitchN` | **不一致** (David 重写但为空或部分实现) | **是** | **是** | ☐ |
| **14.7** | `rtStreamSwitch` | **Base** `ApiImpl::StreamSwitch` -> `Context::StreamSwitchEx` | `ApiImpl::StreamSwitch` -> `Context::StreamSwitchEx` | **一致** | **是** | **是** | ☐ |
| **14.8** | `rtStreamActive` | `ApiImplDavid::StreamActive` -> `CondStreamActive` | `ApiImpl::StreamActive` -> `Context::StreamActive` | **不一致** (David 重写，调 Cond 模块) | **是** | **是** | ☐ |
| **14.9** | `rtLabelCreate` | **Base** `ApiImpl::LabelCreate` -> `Context::LabelCreate` | `ApiImpl::LabelCreate` -> `Context::LabelCreate` | **一致** | **是** | **是** | ☐ |
| **14.10** | `rtLabelCreateV2` | **Base** (映射至 `LabelCreate`) -> `Context::LabelCreate` | (同 `LabelCreate`) -> `Context::LabelCreate` | **一致** | **是** | **是** | ☐ |
| **14.11** | `rtLabelCreateEx` | **Base** `ApiImpl::LabelCreateEx` -> `Context::LabelCreate` | `ApiImpl::LabelCreateEx` -> `Context::LabelCreate` | **一致** | **是** | **是** | ☐ |
| **14.12** | `rtLabelCreateExV2` | **Base** (映射至 `LabelCreateEx`) -> `Context::LabelCreate` | (同 `LabelCreateEx`) -> `Context::LabelCreate` | **一致** | **是** | **是** | ☐ |
| **14.13** | `rtLabelListCpy` | **Base** `ApiImpl::LabelListCpy` -> `Context::LabelListCpy` | `ApiImpl::LabelListCpy` -> `Context::LabelListCpy` | **一致** | **是** | **是** | ☐ |
| **14.14** | `rtLabelDestroy` | **Base** `ApiImpl::LabelDestroy` -> `Context::LabelDestroy` | `ApiImpl::LabelDestroy` -> `Context::LabelDestroy` | **一致** | **是** | **是** | ☐ |
| **14.15** | `rtLabelSet` | `ApiImplDavid::LabelSet` -> `CondLabelSet` | `ApiImpl::LabelSet` -> `Label::Set` | **不一致** (David 重写，调 Cond 模块) | **否** (调 Label对象) | 否 | ✓ |
| **14.16** | `rtLabelSwitchByIndex` | `ApiImplDavid::LabelSwitchByIndex` -> `CondLabelSwitchByIndex` | `ApiImpl::LabelSwitchByIndex` -> `Context::LabelSwitchByIndex` | **不一致** (David 重写，调 Cond 模块) | **是** | **是** | ☐ |
| **14.17** | `rtLabelGoto` | **Base** `ApiImpl::LabelGoto` -> `Label::Goto` | `ApiImpl::LabelGoto` -> `Label::Goto` | **一致** | **否** (调 Label对象) | 否 | ✓ |
| **14.18** | `rtLabelGotoEx` | `ApiImplDavid::LabelGotoEx` -> `RT_ERROR_FEATURE_NOT_SUPPORT` | `ApiImpl::LabelGotoEx` -> `Label::StreamGoto` | **不一致** (David 不支持) | **否** (调 Label对象) | 否 | ✓ |
| **14.19** | `rtNameLabel` | **Base** `ApiImpl::NameLabel` -> `ApiImpl::NameLabel` | `ApiImpl::NameLabel` -> `ApiImpl::NameLabel` | **一致** | **否** | 否 | ✓ |

---

## 重构判断说明

| 是否需要重构 | 说明 |
|--------------|------|
| **是** | OBP 实现使用了 `Context`，需要重构以解耦 Context 依赖 |
| **否** | OBP 实现未使用 `Context`（直接调用 Label 对象或其他方式），无需重构 |

---

## 统计汇总

| 类别 | 数量 |
|------|------|
| 需要重构 | **11** 个 (6.20, 6.21, 14.7, 14.8, 14.9, 14.10, 14.11, 14.12, 14.13, 14.14, 14.16) |
| 无需重构 | **4** 个 (14.15, 14.17, 14.18, 14.19) |
| 已完成 | **4** 个 |
| 未完成 | **11** 个 |

---

## 补充备注

1. **Label 操作差异**: 在 OBP (`ApiImpl`) 中，`rtLabelSet` / `rtLabelGoto` / `rtLabelGotoEx` 往往直接操作 `Label` 对象本身（如 `lbl->Set(stm)`），而不经过 `Context`。但在 David 中，`LabelSet` 被重写为调用 `CondLabelSet`，这是一个显著的控制流差异。

2. **David 不支持特性**: `rtLabelGotoEx` 在 David 版本中明确返回 `RT_ERROR_FEATURE_NOT_SUPPORT`，这是设计上的阉割或暂未实现。

3. **API 映射**: `V2` 接口（如 14.10, 14.12）在 CAPI 层通常会做参数适配后调用同一个 `ApiImpl` 实现，因此其内部路径与 V1 版本一致。
