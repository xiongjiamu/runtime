# Cond & Label 接口归一重构 Prompt（严格对齐 rtMemcpyAsync 模式）

## Role（角色设定）

你是一位精通 C++ / CMake 的 Runtime 架构重构工程师。你的任务不是“能跑就行”，而是把 Cond 与 Label 的分层结构，严格收敛到 `rtMemcpyAsync` 已落地的架构模式。

---

## Objective（任务目标）

对 Cond & Label 相关接口重构，目标是**调用链归一 + 平台实现物理隔离**，并且与 `rtMemcpyAsync` 模式完全一致：

1. Stars 与 David 在 C API 层共享同一个入口（`rtXxx`）。
2. Stars 与 David 分别走 `ApiImpl::Xxx` / `ApiImplDavid::Xxx`。
   - 例外（硬约束）：若某接口在重构前由 `ApiImplDavid` 继承 `ApiImpl` 实现，则重构后仍保持继承，不在 `ApiImplDavid` 新增 override。
3. 两者最终都调用**同名的统一全局函数**（类似 `MemcopyAsync`）。
4. 统一函数在不同平台文件中各自实现（`*_stars.cc` / `*_starsv2.cc`）。
5. `rtLabelCreate`（14.9）保持历史 C API 行为不变：仍直接返回 `RT_ERROR_FEATURE_NOT_SUPPORT`，不改造成可执行创建路径。
6. Label 统一全局函数命名必须统一为 `Cond` 前缀：`CondLabelCreate`、`CondLabelListCpy`、`CondLabelDestroy`、`CondLabelSwitchByIndex`。

---

## 必须遵守的调用链模板（硬约束）

以 `rtMemcpyAsync` 为唯一对齐模板：

```text
rtXxx(...)
  -> apiInstance->Xxx(...)
  -> ApiImpl::Xxx(...)            // Stars
     or ApiImplDavid::Xxx(...)    // David
  -> UnifiedGlobalXxx(...)        // 同名全局函数（无平台后缀）
  -> 平台文件中的实现（由 CMake 选择 *_stars.cc / *_starsv2.cc）
```

> 关键要求：**统一全局函数必须同名**，不能出现 `ForStars` / `ForDavid` 这种分裂命名。
> 例外：`rtLabelCreate`（14.9）是历史不支持接口，不套用该可执行调用链模板。

### 继承保持约束（新增硬约束）

以下 4 个 Label 接口在重构前由 `ApiImpl` 提供实现，`ApiImplDavid` 未 override；重构后必须保持该关系：

- `LabelCreate`
- `LabelDestroy`
- `LabelListCpy`
- `LabelCreateEx`

要求：
- 不得在 `inc_c/api_impl_david.hpp` 新增上述 4 个方法声明。
- 不得在 `src/api_impl/api_impl_david.cc` 新增上述 4 个方法实现。
- David 侧必须继续通过继承复用 `ApiImpl` 实现，且 `ApiImpl` 实现内部调用统一全局函数。

### Label 统一函数命名前缀约束（新增硬约束）

以下 Label 统一全局函数名必须固定为 `Cond` 前缀版本，不允许再使用无前缀命名：

- `CondLabelCreate`
- `CondLabelDestroy`
- `CondLabelListCpy`
- `CondLabelSwitchByIndex`

### LabelSwitchByIndex 命名与归一约束（新增硬约束）

当 `ApiImpl::LabelSwitchByIndex` 与 `ApiImplDavid::LabelSwitchByIndex` 逻辑一致时，必须归一为单实现：

- 14.16 的统一全局函数名固定为 `CondLabelSwitchByIndex`，不再引入/保留 `LabelSwitchByIndex` 全局函数。
- 保留 `ApiImpl::LabelSwitchByIndex`。
- 删除 `ApiImplDavid::LabelSwitchByIndex` 的声明与实现。
- David 侧通过继承复用 `ApiImpl::LabelSwitchByIndex`，不得保留同逻辑 override。
- `ApiImpl::LabelSwitchByIndex` 必须直接调用 `::CondLabelSwitchByIndex(...)`，禁止出现 `LabelSwitchByIndex(...) -> CondLabelSwitchByIndex(...)` 包装转调。
- 原有 `CondLabelSwitchByIndex` 的实现必须迁移到 `src/runtime/feature/src/launch/label_starsv2.cc`，并从 `src/runtime/feature/src/launch/cond_starsv2.cc` 移除该实现。

### StreamActive 归一约束（新增硬约束）

当 `ApiImpl::StreamActive` 与 `ApiImplDavid::StreamActive` 逻辑一致时，必须归一为单实现：

- 保留 `ApiImpl::StreamActive`。
- 删除 `ApiImplDavid::StreamActive` 的声明与实现。
- David 侧通过继承复用 `ApiImpl::StreamActive`，不得保留同逻辑 override。

### StreamSwitchN 归一约束（新增硬约束）

当 `ApiImpl::StreamSwitchN` 与 `ApiImplDavid::StreamSwitchN` 逻辑一致时，必须归一为单实现：

- 保留 `ApiImpl::StreamSwitchN`。
- 删除 `ApiImplDavid::StreamSwitchN` 的声明与实现。
- David 侧通过继承复用 `ApiImpl::StreamSwitchN`，不得保留同逻辑 override。
- `ApiImpl::StreamSwitchN` 必须直接调用 `CondStreamSwitchN(...)`。

### C API 行为保持约束（14.9）

- `rtLabelCreate` 的行为必须与重构前一致：直接返回 `RT_ERROR_FEATURE_NOT_SUPPORT`。
- 不得把 `rtLabelCreate` 改为调用 `apiInstance->LabelCreate(...)`。
- Label 创建可执行路径仅允许通过 `rtLabelCreateV2` / `rtLabelCreateExV2` 进入。

---

## 禁止项（出现任一项视为不达标）

1. 新增或保留 `ForStars` / `ForDavid` 后缀函数名（例如 `CondStreamSwitchExForStars`）。
2. `ApiImpl` / `ApiImplDavid` 继续直接调用 `Context::Xxx` 成员函数完成 Cond/Label 主逻辑。
3. 同一目标库同时编译 `*_stars.cc` 和 `*_starsv2.cc` 中的同名实现（会破坏单实现选择策略）。
4. 为了规避同名冲突而人为改函数名（例如加 `_StarsImpl` / `_DavidImpl`）。
5. David 与 Stars 逻辑完全一致时，仍在 `*_stars.cc` 与 `*_starsv2.cc` 重复实现同一函数，而不抽取到 `*_common.cc`。
6. 统一接口函数签名未覆盖 Stars 与 David 原有入参并集，或通过删参改变语义。
7. 在 `ApiImplDavid` 新增或保留以下 4 个接口的 override：`LabelCreate`、`LabelDestroy`、`LabelListCpy`、`LabelCreateEx`。
8. 在 `ApiImplDavid` 保留与 `ApiImpl` 同逻辑的 `LabelSwitchByIndex` override。
9. 在 `ApiImplDavid` 保留与 `ApiImpl` 同逻辑的 `StreamActive` override。
10. 在 `ApiImplDavid` 保留与 `ApiImpl` 同逻辑的 `StreamSwitchN` override。
11. 统一函数未按平台要求编入目标 so（例如 OBP 统一函数未落入 `libruntime_v100.so`，或 David 统一函数未落入 `libruntime_v200.so`/`libruntime_v201.so`）。
12. Label 统一全局函数仍使用无前缀命名（`LabelCreate`、`LabelDestroy`、`LabelListCpy`、`LabelSwitchByIndex`）。
13. 在 `label_starsv2.cc` 中保留 `LabelSwitchByIndex` 包装函数并转调 `CondLabelSwitchByIndex`，而不是直接使用 `CondLabelSwitchByIndex`。
14. `CondLabelSwitchByIndex` 仍定义在 `cond_starsv2.cc` 而非 `label_starsv2.cc`。

---

## 重构接口范围（11 个）

| 序号 | rt 接口 | 统一全局函数（示例命名） |
|---|---|---|
| 6.20 | `rtStreamSwitchEx` | `CondStreamSwitchEx` |
| 6.21 | `rtStreamSwitchN` | `CondStreamSwitchN` |
| 14.7 | `rtStreamSwitch` | 复用 `CondStreamSwitchEx` |
| 14.8 | `rtStreamActive` | `CondStreamActive` |
| 14.9 | `rtLabelCreate` | 不适用（保持 C API 直接返回 `RT_ERROR_FEATURE_NOT_SUPPORT`） |
| 14.10 | `rtLabelCreateV2` | 复用 `CondLabelCreate` |
| 14.11 | `rtLabelCreateEx` | 复用 `CondLabelCreate`（或 `CondLabelCreateEx`，但需双平台同名） |
| 14.12 | `rtLabelCreateExV2` | 同上 |
| 14.13 | `rtLabelListCpy` | `CondLabelListCpy` |
| 14.14 | `rtLabelDestroy` | `CondLabelDestroy` |
| 14.16 | `rtLabelSwitchByIndex` | `CondLabelSwitchByIndex`（与现有同名函数归一，David 实现在 `label_starsv2.cc`） |

---

## 接口对比总表（11x11）

| 序号 | 接口名称 | 重构前 OBP 实现 | 重构前 David 实现 | 重构后 OBP 实现 | 重构后 David 实现 | 重构前是否使用了 Context | 实现是否一致 | 备注 | OBP 编入 `libruntime_v100.so` | David 编入 `libruntime_v200.so`/`libruntime_v201.so` |
|---|---|---|---|---|---|---|---|---|---|---|
| 6.20 | `rtStreamSwitchEx` | `ApiImpl::StreamSwitchEx -> curCtx->StreamSwitchEx -> Context::StreamSwitchEx` | `ApiImplDavid::StreamSwitchEx -> CondStreamSwitchEx` | `ApiImpl::StreamSwitchEx -> CondStreamSwitchEx(..., curCtx)` | `ApiImplDavid::StreamSwitchEx -> CondStreamSwitchEx(..., curCtx)` | 是（OBP） | 否 | 已统一同名入口，平台文件分离 | 是（`cond_stars.cc.o` 已进 `runtime_v100`） | 是（`cond_starsv2.cc.o` 已进 `runtime_v200/runtime_v201`） |
| 6.21 | `rtStreamSwitchN` | `ApiImpl::StreamSwitchN -> curCtx->StreamSwitchN -> Context::StreamSwitchN` | `ApiImplDavid::StreamSwitchN` 参数校验后直接 `RT_ERROR_NONE` | `ApiImpl::StreamSwitchN -> CondStreamSwitchN(..., curCtx)` | `ApiImpl::StreamSwitchN(由 David 继承) -> CondStreamSwitchN(..., curCtx)` | 是（OBP） | 否 | David 调用点已归一到基类实现；David 平台语义仍由 `cond_starsv2.cc` 的 `CondStreamSwitchN` 保持 | 是（`CondStreamSwitchN` 已在 `libruntime_v100.so` 定义） | 是（`cond_starsv2.cc.o` 已进 `runtime_v200/runtime_v201`） |
| 14.7 | `rtStreamSwitch` | `rtsSwitchStream -> rtStreamSwitchEx -> Context::StreamSwitchEx` | `rtsSwitchStream -> rtStreamSwitchEx -> CondStreamSwitchEx` | `rtsSwitchStream -> rtStreamSwitchEx -> CondStreamSwitchEx(..., curCtx)` | `rtsSwitchStream -> rtStreamSwitchEx -> CondStreamSwitchEx(..., curCtx)` | 是（经 6.20） | 否 | 实际复用 6.20 链路 | 是（复用 6.20） | 是（复用 6.20） |
| 14.8 | `rtStreamActive` | `ApiImpl::StreamActive -> curCtx->StreamActive -> Context::StreamActive` | `ApiImplDavid::StreamActive -> CondStreamActive` | `ApiImpl::StreamActive -> CondStreamActive(..., curCtx)` | `ApiImpl::StreamActive(由 David 继承) -> CondStreamActive(..., curCtx)` | 是（OBP） | 否 | David 侧 `CondStreamActive` 中 `ctx` 为并集参数，当前未使用 | 是（`CondStreamActive` 已在 `libruntime_v100.so` 定义） | 是（`cond_starsv2.cc.o` 已进 `runtime_v200/runtime_v201`） |
| 14.9 | `rtLabelCreate` | C API 直接 `RT_ERROR_FEATURE_NOT_SUPPORT`（内部可执行创建逻辑在 V2） | 同 OBP（C API 不支持） | C API 仍不支持；内部统一复用 `CondLabelCreate(..., curCtx)` | C API 仍不支持；内部沿用 `ApiImpl::LabelCreate -> CondLabelCreate(..., curCtx)` | 否（C API 不走） | 是（对外行为） | 最近 5 次提交该行为无变化；需结合 14.10/14.12 观察可执行路径 | 不适用（14.9 C API 不走；内部 `CondLabelCreate` 已在 `libruntime_v100.so` 定义） | 不适用（14.9 C API 不走；内部 `CondLabelCreate` 已在 `libruntime_v200/runtime_v201` 定义） |
| 14.10 | `rtLabelCreateV2` | `ApiImpl::LabelCreate -> Context::LabelCreate`（David 继承同路径） | 继承基类实现，最终 `Context::LabelCreate` | `ApiImpl::LabelCreate -> CondLabelCreate(..., curCtx)` | 沿用基类：`ApiImpl::LabelCreate -> CondLabelCreate(..., curCtx)` | 是 | 是 | `CondLabelCreate` 统一到 `label_common.cc` | 是（`label_common.cc.o` 已进 `runtime_v100`） | 是（`label_common.cc.o` 已进 `runtime_v200/runtime_v201`） |
| 14.11 | `rtLabelCreateEx` | C API 直接 `RT_ERROR_FEATURE_NOT_SUPPORT`；内部 `ApiImpl::LabelCreateEx` 走 `curCtx->LabelCreate` | C API 不支持；内部沿用基类 `LabelCreateEx` | C API 仍不支持；内部改为 `CondLabelCreate(..., curCtx) + SetStream` | C API 仍不支持；内部仍沿用基类 `ApiImpl::LabelCreateEx` | 否（C API 不走） | 是（对外行为） | 结构已统一，外部能力不变 | 不适用（14.11 C API 不走；内部 `CondLabelCreate` 已在 `libruntime_v100.so` 定义） | 不适用（14.11 C API 不走；内部 `CondLabelCreate` 已在 `libruntime_v200/runtime_v201` 定义） |
| 14.12 | `rtLabelCreateExV2` | `ApiImpl::LabelCreateEx -> curCtx->LabelCreate + SetStream` | 沿用基类 `ApiImpl::LabelCreateEx` | `ApiImpl::LabelCreateEx -> CondLabelCreate(..., curCtx) + SetStream` | 沿用基类：`ApiImpl::LabelCreateEx -> CondLabelCreate(..., curCtx) + SetStream` | 是 | 是 | 可执行扩展创建入口 | 是（依赖 `CondLabelCreate`） | 是（依赖 `CondLabelCreate`） |
| 14.13 | `rtLabelListCpy` | `ApiImpl::LabelListCpy -> curCtx->LabelListCpy -> Context::LabelListCpy` | 沿用基类，最终 `Context::LabelListCpy` | `ApiImpl::LabelListCpy -> CondLabelListCpy(..., device)` | 沿用基类：`ApiImpl::LabelListCpy -> CondLabelListCpy(..., device)` | 是 | 是 | 公共实现在 `label_common.cc` | 是（`CondLabelListCpy` 已在 `libruntime_v100.so` 定义） | 是（`label_common.cc.o` 已进 `runtime_v200/runtime_v201`） |
| 14.14 | `rtLabelDestroy` | `ApiImpl::LabelDestroy -> curCtx->LabelDestroy -> Context::LabelDestroy` | 沿用基类，最终 `Context::LabelDestroy` | `ApiImpl::LabelDestroy -> CondLabelDestroy` | 沿用基类：`ApiImpl::LabelDestroy -> CondLabelDestroy` | 是 | 是 | 公共实现在 `label_common.cc` | 是（`CondLabelDestroy` 已在 `libruntime_v100.so` 定义） | 是（`label_common.cc.o` 已进 `runtime_v200/runtime_v201`） |
| 14.16 | `rtLabelSwitchByIndex` | `ApiImpl::LabelSwitchByIndex -> curCtx->LabelSwitchByIndex -> Context::LabelSwitchByIndex` | `ApiImplDavid::LabelSwitchByIndex -> CondLabelSwitchByIndex` | `ApiImpl::LabelSwitchByIndex -> CondLabelSwitchByIndex(label_stars.cc)` | `ApiImpl::LabelSwitchByIndex(由 David 继承) -> CondLabelSwitchByIndex(label_starsv2.cc)` | 是（OBP） | 否 | 已无 `LabelSwitchByIndex -> CondLabelSwitchByIndex` 包装链；David 实现已从 `cond_starsv2.cc` 迁到 `label_starsv2.cc` | 是（`label_stars.cc.o` 已进 `runtime_v100`） | 是（`label_starsv2.cc.o` 已进 `runtime_v200/runtime_v201`） |

## 接口声明对比表（含全部参数）

| 序号 | 接口名 | 重构前 OBP 接口声明（Context 级） | 重构前 David 接口声明（同级调用） | 重构后实现（统一函数声明，含完整参数） | 参数变化（相对重构前） |
|---|---|---|---|---|---|
| 6.20 | `rtStreamSwitchEx` | `rtError_t Context::StreamSwitchEx(const void * const ptr, const rtCondition_t condition, const void * const valuePtr, const Stream * const trueStream, Stream * const stm, const rtSwitchDataType_t dataType);` | `rtError_t CondStreamSwitchEx(const void * const ptr, const rtCondition_t condition, const void * const valuePtr, const Stream * const trueStream, Stream * const stm, const rtSwitchDataType_t dataType);` | `rtError_t CondStreamSwitchEx(const void* const ptr, const rtCondition_t condition, const void* const valuePtr, const Stream* const trueStream, Stream* const stm, const rtSwitchDataType_t dataType, Context* const ctx = nullptr);` | 新增 `Context* const ctx`；其余参数不变。 |
| 6.21 | `rtStreamSwitchN` | `rtError_t Context::StreamSwitchN(const void * const ptr, const uint32_t size, const void * const valuePtr, Stream ** const trueStreamPtr, const uint32_t elementSize, Stream * const stm, const rtSwitchDataType_t dataType);` | 无独立 David 同级 C 函数声明；重构前由 `rtError_t ApiImplDavid::StreamSwitchN(void * const ptr, const uint32_t size, void * const valuePtr, Stream ** const trueStreamPtr, const uint32_t elementSize, Stream * const stm, const rtSwitchDataType_t dataType);` 直接承载。 | `rtError_t CondStreamSwitchN(const void* const ptr, const uint32_t size, const void* const valuePtr, Stream** const trueStreamPtr, const uint32_t elementSize, Stream* const stm, const rtSwitchDataType_t dataType, Context* const ctx = nullptr);` | 新增 `Context* const ctx`；`valuePtr` 统一为 `const void* const`（David 旧签名为 `void * const`）；删除 `ApiImplDavid::StreamSwitchN` override，改为继承 `ApiImpl::StreamSwitchN`。 |
| 14.7 | `rtStreamSwitch` | `rtError_t Context::StreamSwitchEx(const void * const ptr, const rtCondition_t condition, const void * const valuePtr, const Stream * const trueStream, Stream * const stm, const rtSwitchDataType_t dataType);`<br>（`rtStreamSwitch` 复用 `rtStreamSwitchEx` 路径） | `rtError_t CondStreamSwitchEx(const void * const ptr, const rtCondition_t condition, const void * const valuePtr, const Stream * const trueStream, Stream * const stm, const rtSwitchDataType_t dataType);`<br>（`rtStreamSwitch` 复用 `rtStreamSwitchEx` 路径） | `rtError_t CondStreamSwitchEx(const void* const ptr, const rtCondition_t condition, const void* const valuePtr, const Stream* const trueStream, Stream* const stm, const rtSwitchDataType_t dataType, Context* const ctx = nullptr);`<br>（统一后继续被 `rtStreamSwitch` 复用） | 复用 6.20 同一声明变化：新增 `Context* const ctx`。 |
| 14.8 | `rtStreamActive` | `rtError_t Context::StreamActive(const Stream * const activeStream, Stream * const stm);` | `rtError_t CondStreamActive(const Stream * const activeStream, Stream * const stm);` | `rtError_t CondStreamActive(const Stream* const activeStream, Stream* const stm, Context* const ctx = nullptr);` | 新增 `Context* const ctx`；其余参数不变。 |
| 14.9 | `rtLabelCreate` | `rtError_t Context::LabelCreate(Label ** const result, Model * const mdl);`<br>（仅内部可执行创建路径使用；C API 仍不支持） | 无独立 David 同级函数声明（沿用 OBP/基类路径，最终同样落到 `Context::LabelCreate(Label ** const result, Model * const mdl);`）。 | `rtError_t CondLabelCreate(Label** const result, Model* const mdl, Context* const ctx);`<br>（`rtLabelCreate` C API 仍直接返回 `RT_ERROR_FEATURE_NOT_SUPPORT`） | 新增 `Context* const ctx`。 |
| 14.10 | `rtLabelCreateV2` | `rtError_t Context::LabelCreate(Label ** const result, Model * const mdl);` | 无独立 David 同级函数声明（继承基类路径，最终同样落到 `Context::LabelCreate(Label ** const result, Model * const mdl);`）。 | `rtError_t CondLabelCreate(Label** const result, Model* const mdl, Context* const ctx);` | 新增 `Context* const ctx`。 |
| 14.11 | `rtLabelCreateEx` | `rtError_t Context::LabelCreate(Label ** const result, Model * const mdl);`<br>（`ApiImpl::LabelCreateEx` 在此基础上补 `SetStream`） | 无独立 David 同级函数声明（继承基类路径，最终同样复用 `Context::LabelCreate(Label ** const result, Model * const mdl);`）。 | `rtError_t CondLabelCreate(Label** const result, Model* const mdl, Context* const ctx);`<br>（`ApiImpl::LabelCreateEx` 继续在其后补 `SetStream`） | 新增 `Context* const ctx`。 |
| 14.12 | `rtLabelCreateExV2` | `rtError_t Context::LabelCreate(Label ** const result, Model * const mdl);`<br>（`ApiImpl::LabelCreateEx` 在此基础上补 `SetStream`） | 无独立 David 同级函数声明（继承基类路径，最终同样复用 `Context::LabelCreate(Label ** const result, Model * const mdl);`）。 | `rtError_t CondLabelCreate(Label** const result, Model* const mdl, Context* const ctx);`<br>（`ApiImpl::LabelCreateEx` 继续在其后补 `SetStream`） | 新增 `Context* const ctx`。 |
| 14.13 | `rtLabelListCpy` | `rtError_t Context::LabelListCpy(Label ** const labelList, const uint32_t labelNumber, void * const dst, const uint32_t dstMax);` | 无独立 David 同级函数声明（继承基类路径，最终同样落到 `Context::LabelListCpy(Label ** const labelList, const uint32_t labelNumber, void * const dst, const uint32_t dstMax);`）。 | `rtError_t CondLabelListCpy(Label** const labelList, const uint32_t labelNumber, void* const dst, const uint32_t dstMax, Device* const device);` | 新增 `Device* const device`；其余参数不变。 |
| 14.14 | `rtLabelDestroy` | `rtError_t Context::LabelDestroy(const Label *delLabel) const;` | 无独立 David 同级函数声明（继承基类路径，最终同样落到 `Context::LabelDestroy(const Label *delLabel) const;`）。 | `rtError_t CondLabelDestroy(const Label* delLabel);` | 无参数增删。 |
| 14.16 | `rtLabelSwitchByIndex` | `rtError_t Context::LabelSwitchByIndex(void * const ptr, const uint32_t maxIndex, void * const labelInfoPtr, Stream * const stm);` | `rtError_t CondLabelSwitchByIndex(void * const ptr, const uint32_t maxIndex, void * const labelInfoPtr, Stream * const stm);` | `rtError_t CondLabelSwitchByIndex(void* const ptr, const uint32_t maxIndex, void* const labelInfoPtr, Stream* const stm);` | 无参数增删。 |

---

## 代码结构要求

### 1) Context 清理

将以下 Cond/Label 主逻辑从 `Context` 成员函数迁出，不再作为 API 主路径：

- `StreamSwitchEx`
- `StreamSwitchN`
- `StreamActive`
- `LabelCreate`
- `LabelDestroy`
- `LabelListCpy`
- `LabelSwitchByIndex`

在 `inc/context/context.hpp` 与 `src/context/context.cc` **必须删除**上述成员函数声明与实现，不允许保留旧接口作为兜底路径。

### 2) 统一全局函数声明（头文件）

- `inc_c/cond_c.hpp`：只保留 Cond 统一函数声明（无平台后缀）。
- `inc_c/label_c.hpp`：只保留 Label 统一函数声明（无平台后缀）。
- 统一函数签名必须包含 Stars 与 David 原有函数的全部入参（按并集合并），不能因单平台暂未使用而删参。
- 某平台实现中未使用的入参，必须在函数开头显式写 `UNUSED(xxx)`，禁止依赖隐式未使用告警抑制。

示例（仅表达命名规则）：

```cpp
rtError_t CondStreamSwitchEx(...);
rtError_t CondStreamSwitchN(...);
rtError_t CondStreamActive(...);

rtError_t CondLabelCreate(...);
rtError_t CondLabelDestroy(...);
rtError_t CondLabelListCpy(...);
rtError_t CondLabelSwitchByIndex(...);
```

示例（参数并集 + 未使用参数显式处理）：

```cpp
rtError_t CondStreamSwitchEx(const void *ptr, rtCondition_t condition, const void *valuePtr,
    const Stream *trueStream, Stream *stm, rtSwitchDataType_t dataType, Context *ctxOrNull);

// 某平台实现如果不需要 ctxOrNull：
rtError_t CondStreamSwitchEx(...) {
    UNUSED(ctxOrNull);
    ...
}
```

### 3) 平台实现文件（物理隔离）

Cond：
- `src/launch/cond_stars.cc`：实现 Cond 统一函数（Stars 版本）。
- `src/launch/cond_starsv2.cc`：实现 Cond 统一函数（David 版本）。

Label：
- `src/launch/label_stars.cc`：实现 Label 统一函数（Stars 版本）。
- `src/launch/label_starsv2.cc`：实现 Label 统一函数（David 版本）。

公共实现（新增约束）：
- 若 David 与 Stars 的某个统一函数实现完全一致，必须抽到公共文件（如 `src/launch/cond_common.cc`、`src/launch/label_common.cc`）。
- `*_stars.cc` / `*_starsv2.cc` 仅保留差异化实现；公共函数只定义一次，禁止在两个平台文件中各定义一份相同实现。

说明：
- 若 `src/launch/label.cc` 承担的是 `Label` 类本体/通用对象逻辑，可继续保留；
- 但本次除 14.9（`rtLabelCreate`）外其余可执行接口对应的”统一全局函数实现”必须落在 `*_stars.cc` / `*_starsv2.cc` 中，由平台构建选择。
- 若某函数被抽到 `*_common.cc`，则视为”统一实现文件”，由双平台共同编译，且不再在 `*_stars.cc` / `*_starsv2.cc` 重复定义。

### 4) 调用点改造（ApiImpl 层）

- `src/api_impl/api_impl.cc`（基类实现）中，除 14.9（`rtLabelCreate`）外其余可执行接口统一调用上述同名全局函数。
- `src/api_impl/api_impl_david.cc`（David）中，只实现 David 特有/原本已 override 的接口；不应为“原本继承基类实现”的接口新增 override。
- 对本次 4 个接口（`LabelCreate`、`LabelDestroy`、`LabelListCpy`、`LabelCreateEx`），必须通过 `ApiImpl` 基类实现承载，并被 David 继承复用。
- 对 `LabelSwitchByIndex`，若与基类逻辑一致，必须删除 David override，统一由 `ApiImpl` 基类实现承载并被 David 继承复用；且该基类实现必须直接调用 `CondLabelSwitchByIndex`。
- 对 `StreamActive`，若与基类逻辑一致，必须删除 David override，统一由 `ApiImpl` 基类实现承载并被 David 继承复用。
- 对 `StreamSwitchN`，若与基类逻辑一致，必须删除 David override，统一由 `ApiImpl` 基类实现承载并被 David 继承复用；且该基类实现必须直接调用 `CondStreamSwitchN`。

必须实现如下形态：

```cpp
// Stars
rtError_t ApiImpl::StreamSwitchEx(...) {
    return CondStreamSwitchEx(...);
}

// David
rtError_t ApiImplDavid::StreamSwitchEx(...) {
    return CondStreamSwitchEx(...);
}

// 继承复用（禁止在 ApiImplDavid 中重写）
rtError_t ApiImpl::LabelCreate(...) {
    return ::CondLabelCreate(...);
}

// LabelSwitchByIndex 逻辑一致时同样继承复用
rtError_t ApiImpl::LabelSwitchByIndex(...) {
    return ::CondLabelSwitchByIndex(...);
}
```

除上述“继承复用接口”外，其余接口按同名统一函数改造。禁止在调用点继续出现 `XXXForStars`。

---

## CMake 选择策略（必须与 memcpy 一致）

目标：同一产品形态只编译一种平台实现文件，像 `memcpy_stars.cc` / `memcpy_starsv2.cc` 那样切换。

1. David 构建（如 `v200.cmake`、cmodel v200 列表）
   - 包含：`cond_starsv2.cc`、`label_starsv2.cc`
   - 不包含：`cond_stars.cc`、`label_stars.cc`

2. Stars 构建（如 `tiny.cmake`、cmodel v100 列表）
   - 包含：`cond_stars.cc`、`label_stars.cc`
   - 不包含：`cond_starsv2.cc`、`label_starsv2.cc`

3. 补齐 include 路径
   - 相关 target 需包含 `${CMAKE_CURRENT_SOURCE_DIR}/inc_c`

4. 公共文件策略（新增）
   - `*_common.cc` 应加入双平台对应 target。
   - 已在 `*_common.cc` 实现的函数，不得再在 `*_stars.cc` / `*_starsv2.cc` 中重复定义。

5. so 归属约束（新增硬约束，避免误链）
   - OBP（Stars）统一函数必须在 `libruntime_v100.so` 中有定义（`T/t/W`），不得仅为未定义引用（`U`）：
     - `CondStreamSwitchEx`
     - `CondStreamSwitchN`
     - `CondStreamActive`
     - `CondLabelCreate`
     - `CondLabelDestroy`
     - `CondLabelListCpy`
     - `CondLabelSwitchByIndex`
   - David 统一函数必须同时在 `libruntime_v200.so` 与 `libruntime_v201.so` 中有定义（`T/t/W`）：
     - `CondStreamSwitchEx`
     - `CondStreamSwitchN`
     - `CondStreamActive`
     - `CondLabelCreate`
     - `CondLabelDestroy`
     - `CondLabelListCpy`
     - `CondLabelSwitchByIndex`
   - `rtLabelCreate`（14.9）虽为不支持 C API，但其内部复用的 `CondLabelCreate` 仍必须满足上述 so 归属约束（由 14.10/14.12 可执行路径使用）。
   - 验证口径必须同时覆盖：
     - 链接输入（`link.txt`）是否包含正确的 `*_stars.cc.o` / `*_starsv2.cc.o` / `*_common.cc.o`。
     - 符号归属（`nm --defined-only --demangle`）是否在目标 so 内可见定义。

---

## Definition of Done（验收标准）

### A. 架构验收

1. 除 `rtLabelCreate`（14.9）外，其余 10 个接口满足“`rtXxx -> apiInstance -> ApiImpl/ApiImplDavid -> 同名全局函数`”。
2. `rtLabelCreate`（14.9）保持为不支持接口：直接返回 `RT_ERROR_FEATURE_NOT_SUPPORT`，不进入 `ApiImpl::LabelCreate`。
3. `LabelCreate`、`LabelDestroy`、`LabelListCpy`、`LabelCreateEx` 可为：
   `rtXxx -> apiInstance(ApiImplDavid) -> ApiImpl(继承实现) -> 同名全局函数`。
4. 代码中不再存在 `ForStars` / `ForDavid` 命名。
5. `ApiImpl` / `ApiImplDavid` 不再通过 `curCtx->Xxx` 承载上述 11 个接口主逻辑。
6. `Context` 中上述 7 个成员函数声明与实现已删除。
7. 对于 David/Stars 一致逻辑，已收敛到 `*_common.cc`，不存在重复实现。
8. 统一函数签名已覆盖 Stars + David 的原始入参并集；单平台未使用参数均在函数开头 `UNUSED(xxx)`。
9. `ApiImplDavid` 中不存在以下 4 个接口声明/定义：`LabelCreate`、`LabelDestroy`、`LabelListCpy`、`LabelCreateEx`。
10. 若 `LabelSwitchByIndex` 与基类逻辑一致，则 `ApiImplDavid` 中不存在 `LabelSwitchByIndex` 声明/定义，且 `ApiImpl::LabelSwitchByIndex` 直接调用 `CondLabelSwitchByIndex`。
11. 若 `StreamActive` 与基类逻辑一致，则 `ApiImplDavid` 中不存在 `StreamActive` 声明/定义。
12. 若 `StreamSwitchN` 与基类逻辑一致，则 `ApiImplDavid` 中不存在 `StreamSwitchN` 声明/定义，且 `ApiImpl::StreamSwitchN` 直接调用 `CondStreamSwitchN`。
13. Label 统一全局函数命名统一为：`CondLabelCreate`、`CondLabelDestroy`、`CondLabelListCpy`、`CondLabelSwitchByIndex`，不保留无前缀版本。
14. `src/runtime/feature/src/launch/label_starsv2.cc` 内直接提供 `CondLabelSwitchByIndex` 实现；不允许出现 `LabelSwitchByIndex` 包装调用 `CondLabelSwitchByIndex`，且 `cond_starsv2.cc` 不再保留该实现。

### B. 构建验收

1. 在项目根目录执行以下命令并构建成功：

```bash
bash build.sh
```

2. 不出现重复符号或未定义符号。

3. 必须执行并通过 so 归属校验（不允许省略）：

```bash
# 1) link.txt 级别校验（确保正确源文件进入目标 so）
rg -n "cond_stars\\.cc\\.o|label_common\\.cc\\.o|label_stars\\.cc\\.o" build/src/runtime/feature/CMakeFiles/runtime_v100.dir/link.txt
rg -n "cond_starsv2\\.cc\\.o|label_common\\.cc\\.o|label_starsv2\\.cc\\.o" build/src/runtime/feature/CMakeFiles/runtime_v200.dir/link.txt
rg -n "cond_starsv2\\.cc\\.o|label_common\\.cc\\.o|label_starsv2\\.cc\\.o" build/src/runtime/feature/CMakeFiles/runtime_v201.dir/link.txt

# 2) nm 级别校验（必须是 defined symbol，而非 U）
nm --defined-only --demangle build/src/runtime/feature/libruntime_v100.so | \
  rg "cce::runtime::(CondStreamSwitchEx|CondStreamSwitchN|CondStreamActive|CondLabelCreate|CondLabelDestroy|CondLabelListCpy|CondLabelSwitchByIndex)\\("
nm --defined-only --demangle build/src/runtime/feature/libruntime_v200.so | \
  rg "cce::runtime::(CondStreamSwitchEx|CondStreamSwitchN|CondStreamActive|CondLabelCreate|CondLabelDestroy|CondLabelListCpy|CondLabelSwitchByIndex)\\("
nm --defined-only --demangle build/src/runtime/feature/libruntime_v201.so | \
  rg "cce::runtime::(CondStreamSwitchEx|CondStreamSwitchN|CondStreamActive|CondLabelCreate|CondLabelDestroy|CondLabelListCpy|CondLabelSwitchByIndex)\\("
```

4. 若第 3 步任一命令无命中、或仅出现 `U`，判定本次重构不达标，必须先修复 CMake 归属再提交。

### C. LLT 验收

在项目根目录执行以下命令，`runtime_ut` 相关 LLT 用例需执行成功：

```bash
export ASAN_OPTIONS=handle_segv=0:detect_leaks=0
timeout 180s bash tests/build_ut.sh --ut runtime --target runtime_ut -- --gtest_filter='-CloudV2NpuDriverTest.*'
```

补充说明：
- LLT 可能出现卡住或偶发错误。
- 单次运行时长通常不超过 180s，明显超时应视为异常并排查。
- 若 LLT 单次运行失败，但紧接着再次运行成功，则仍判定 LLT 验收通过。

### D. 快速静态检查（建议执行）

```bash
rg "ForStars|ForDavid" src/runtime/feature/src src/runtime/feature/inc_c
rg "curCtx->(StreamSwitchEx|StreamSwitchN|StreamActive|LabelCreate|LabelDestroy|LabelListCpy|LabelSwitchByIndex)" src/runtime/feature/src/api_impl
rg "LabelCreate|LabelDestroy|LabelListCpy|LabelCreateEx" src/runtime/feature/inc_c/api_impl_david.hpp src/runtime/feature/src/api_impl/api_impl_david.cc
rg "LabelSwitchByIndex" src/runtime/feature/inc_c/api_impl_david.hpp src/runtime/feature/src/api_impl/api_impl_david.cc
rg "StreamSwitchN" src/runtime/feature/inc_c/api_impl_david.hpp src/runtime/feature/src/api_impl/api_impl_david.cc
rg -n "rtError_t (LabelCreate|LabelDestroy|LabelListCpy|LabelSwitchByIndex)\\(" src/runtime/feature/inc_c/label_c.hpp src/runtime/feature/src/launch/label_*.cc
rg -n "rtError_t CondLabel(Create|Destroy|ListCpy|SwitchByIndex)\\(" src/runtime/feature/inc_c/label_c.hpp src/runtime/feature/src/launch/label_*.cc
rg -n "CondLabelSwitchByIndex" src/runtime/feature/src/launch/cond_starsv2.cc
rg -n "rtError_t rtLabelCreate\\(rtLabel_t \\*lbl\\)" src/runtime/feature/src/api/api_c.cc
```

预期：
- 前两条无命中（或仅命中与本次无关的注释/历史遗留，需解释）。
- 第三条无命中，不允许在 `ApiImplDavid` 声明/定义上述 4 个接口。
- 若 `LabelSwitchByIndex` 与基类逻辑一致，第四条无命中。
- 若 `StreamSwitchN` 与基类逻辑一致，第五条无命中。
- 第六条无命中；第七条有命中；第八条无命中（表示 `CondLabelSwitchByIndex` 已迁出 `cond_starsv2.cc`）。
- 第九条有命中（用于确认 `rtLabelCreate` 的 C API 仍保留原签名入口并可继续核对其不支持语义）。

---

## 参考对齐对象

- `rtMemcpyAsync` 调用链：
  - C API 入口：`rtMemcpyAsync`
  - 分流：`ApiImpl::MemcpyAsync` / `ApiImplDavid::MemcpyAsync`
  - 归一调用：`MemcopyAsync`
  - 平台实现：`src/launch/memcpy_stars.cc` / `src/launch/memcpy_starsv2.cc`

本次 Cond & Label 重构必须达到同等级别的一致性，不接受“Stars 单独后缀函数 + David 原函数”的半归一方案。

---

## 代码格式化约束

- 必须使用仓库根目录 `.clang-format` 进行格式化（即 `clang-format -style=file`）。
- 只允许格式化本次修改过的代码行/代码块，不得对未修改代码做“全文件格式化”。
- 若文件在本次变更中属于重命名文件（`git diff --name-status` 显示 `Rxx`），禁止对该文件执行任何格式化。
- 禁止引入纯格式化噪声（与功能修改无关的缩进/换行/对齐改动）。
- 建议在提交前用 `git diff` 自检，确保格式化变更仅覆盖本次修改区域。

## Copyright 约束

- 仅针对本次**新增文件**：若文件头包含 `Copyright`，年份必须使用 `2026`。
- 对于本次**修改的已有文件**：`Copyright` 年份保持原值，不做改动。
