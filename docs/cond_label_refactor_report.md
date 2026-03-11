# Cond & Label 接口归一重构报告（基线：`b51b182c93cb7823e7d8296ce89012325dbcf235`）

## 1. 报告范围与口径

- 重构前基线固定为提交：`b51b182c93cb7823e7d8296ce89012325dbcf235`。
- 重构后对比对象为当前未提交工作区代码。
- 补充校验口径：最近 5 次提交（`0587da4` 至 `b316c11`）未改动 `rtLabelCreate` 的对外行为。
- 本报告中的 `OBP` 指 Stars 路径（`ApiImpl`）。
- 本报告中的 `David` 指 David 路径（`ApiImplDavid`）。
- 严格按 11 个接口序号展开；另外补充本次新增的非 11 接口调整（`CondLabelSet` 迁移、UT 适配）。

## 2. 总体架构变化

- 重构前，OBP 的 Cond/Label 主逻辑主要在 `Context` 成员函数中（如 `Context::StreamSwitchEx`、`Context::LabelCreate`）。
- 重构后，11 个接口对应逻辑迁移为统一全局函数入口：
- Cond 统一入口：`CondStreamSwitchEx`、`CondStreamSwitchN`、`CondStreamActive`
- Label 统一入口：`CondLabelCreate`、`CondLabelDestroy`、`CondLabelListCpy`、`CondLabelSwitchByIndex`
- 重构后，OBP 与 David 最终都调用上述同名全局函数；David 侧 `LabelCreate`、`LabelDestroy`、`LabelListCpy`、`LabelCreateEx`、`LabelSwitchByIndex`、`StreamActive`、`StreamSwitchN` 沿用 `ApiImpl` 基类实现，本次 11 接口中仅 `StreamSwitchEx` 在 `ApiImplDavid` 中保留 override。
- Label 公共实现收敛到 `src/runtime/feature/src/launch/label_common.cc`（`CondLabelCreate/CondLabelDestroy/CondLabelListCpy`）。
- `CondLabelSwitchByIndex` 分平台实现：
- Stars：`src/runtime/feature/src/launch/label_stars.cc`
- David：`src/runtime/feature/src/launch/label_starsv2.cc`
- `Context` 中目标成员函数已移除（`context.hpp`/`context.cc` 无 `StreamSwitchEx/StreamSwitchN/StreamActive/LabelCreate/LabelDestroy/LabelListCpy/LabelSwitchByIndex` 声明与实现）。

## 2.1 接口对比总表（11x11）

| 序号 | 接口名称 | 重构前 OBP 实现 | 重构前 David 实现 | 重构后 OBP 实现 | 重构后 David 实现 | 重构前是否使用了 Context | 实现是否一致 | 备注 | OBP 编入 `libruntime_v100.so` | David 编入 `libruntime_v200.so`/`libruntime_v201.so` |
|---|---|---|---|---|---|---|---|---|---|---|
| 6.20 | `rtStreamSwitchEx` | `ApiImpl::StreamSwitchEx -> curCtx->StreamSwitchEx -> Context::StreamSwitchEx` | `ApiImplDavid::StreamSwitchEx -> CondStreamSwitchEx` | `ApiImpl::StreamSwitchEx -> CondStreamSwitchEx(..., curCtx)` | `ApiImplDavid::StreamSwitchEx -> CondStreamSwitchEx(..., curCtx)` | 是（OBP） | 否 | 已统一同名入口，平台文件分离 | 是（`cond_stars.cc.o` 已进 `runtime_v100`） | 是（`cond_starsv2.cc.o` 已进 `runtime_v200/runtime_v201`） |
| 6.21 | `rtStreamSwitchN` | `ApiImpl::StreamSwitchN -> curCtx->StreamSwitchN -> Context::StreamSwitchN` | `ApiImplDavid::StreamSwitchN` 参数校验后直接 `RT_ERROR_NONE` | `ApiImpl::StreamSwitchN -> CondStreamSwitchN(..., curCtx)` | `ApiImpl::StreamSwitchN(由 David 继承) -> CondStreamSwitchN(..., curCtx)` | 是（OBP） | 否 | David 调用点已归一到基类实现；David 平台语义仍由 `cond_starsv2.cc` 的 `CondStreamSwitchN` 保持 | 是（`CondStreamSwitchN` 已在 `libruntime_v100.so` 定义） | 是（`cond_starsv2.cc.o` 已进 `runtime_v200/runtime_v201`） |
| 14.7 | `rtStreamSwitch` | `rtsSwitchStream -> rtStreamSwitchEx -> Context::StreamSwitchEx` | `rtsSwitchStream -> rtStreamSwitchEx -> CondStreamSwitchEx` | `rtsSwitchStream -> rtStreamSwitchEx -> CondStreamSwitchEx(..., curCtx)` | `rtsSwitchStream -> rtStreamSwitchEx -> CondStreamSwitchEx(..., curCtx)` | 是（经 6.20） | 否 | 实际复用 6.20 链路 | 是（复用 6.20） | 是（复用 6.20） |
| 14.8 | `rtStreamActive` | `ApiImpl::StreamActive -> curCtx->StreamActive -> Context::StreamActive` | `ApiImplDavid::StreamActive -> CondStreamActive` | `ApiImpl::StreamActive -> CondStreamActive(..., curCtx)` | `ApiImpl::StreamActive(由 David 继承) -> CondStreamActive(..., curCtx)` | 是（OBP） | 否 | David 侧 `CondStreamActive` 中 `ctx` 为并集参数，当前未使用 | 是（`CondStreamActive` 已在 `libruntime_v100.so` 定义） | 是（`cond_starsv2.cc.o` 已进 `runtime_v200/runtime_v201`） |
| 14.9 | `rtLabelCreate` | C API 直接 `RT_ERROR_FEATURE_NOT_SUPPORT`（内部可执行创建逻辑在 V2） | 同 OBP（C API 不支持） | C API 仍不支持；内部统一复用 `CondLabelCreate(..., curCtx)` | C API 仍不支持；内部沿用 `ApiImpl::LabelCreate -> CondLabelCreate(..., curCtx)` | 否（C API 不走） | 是（对外行为） | 最近 5 次提交该行为无变化；需结合 14.10/14.12 观察可执行路径 | 不适用（14.9 C API 不走；内部 `CondLabelCreate` 已在 `libruntime_v100.so` 定义） | 不适用（14.9 C API 不走；内部 `CondLabelCreate` 已在 `libruntime_v200/runtime_v201` 定义） |
| 14.10 | `rtLabelCreateV2` | `ApiImpl::LabelCreate -> Context::LabelCreate` | 继承基类实现，最终 `Context::LabelCreate` | `ApiImpl::LabelCreate -> CondLabelCreate(..., curCtx)` | 沿用基类：`ApiImpl::LabelCreate -> CondLabelCreate(..., curCtx)` | 是 | 是 | `CondLabelCreate` 统一到 `label_common.cc` | 是（`label_common.cc.o` 已进 `runtime_v100`） | 是（`label_common.cc.o` 已进 `runtime_v200/runtime_v201`） |
| 14.11 | `rtLabelCreateEx` | C API 直接 `RT_ERROR_FEATURE_NOT_SUPPORT`；内部 `ApiImpl::LabelCreateEx` 走 `curCtx->LabelCreate` | C API 不支持；内部沿用基类 `LabelCreateEx` | C API 仍不支持；内部改为 `CondLabelCreate(..., curCtx) + SetStream` | C API 仍不支持；内部仍沿用基类 `ApiImpl::LabelCreateEx` | 否（C API 不走） | 是（对外行为） | 结构已统一，外部能力不变 | 不适用（14.11 C API 不走；内部 `CondLabelCreate` 已在 `libruntime_v100.so` 定义） | 不适用（14.11 C API 不走；内部 `CondLabelCreate` 已在 `libruntime_v200/runtime_v201` 定义） |
| 14.12 | `rtLabelCreateExV2` | `ApiImpl::LabelCreateEx -> curCtx->LabelCreate + SetStream` | 沿用基类 `ApiImpl::LabelCreateEx` | `ApiImpl::LabelCreateEx -> CondLabelCreate(..., curCtx) + SetStream` | 沿用基类：`ApiImpl::LabelCreateEx -> CondLabelCreate(..., curCtx) + SetStream` | 是 | 是 | 可执行扩展创建入口 | 是（依赖 `CondLabelCreate`） | 是（依赖 `CondLabelCreate`） |
| 14.13 | `rtLabelListCpy` | `ApiImpl::LabelListCpy -> curCtx->LabelListCpy -> Context::LabelListCpy` | 沿用基类，最终 `Context::LabelListCpy` | `ApiImpl::LabelListCpy -> CondLabelListCpy(..., device)` | 沿用基类：`ApiImpl::LabelListCpy -> CondLabelListCpy(..., device)` | 是 | 是 | 公共实现在 `label_common.cc` | 是（`CondLabelListCpy` 已在 `libruntime_v100.so` 定义） | 是（`label_common.cc.o` 已进 `runtime_v200/runtime_v201`） |
| 14.14 | `rtLabelDestroy` | `ApiImpl::LabelDestroy -> curCtx->LabelDestroy -> Context::LabelDestroy` | 沿用基类，最终 `Context::LabelDestroy` | `ApiImpl::LabelDestroy -> CondLabelDestroy` | 沿用基类：`ApiImpl::LabelDestroy -> CondLabelDestroy` | 是 | 是 | 公共实现在 `label_common.cc` | 是（`CondLabelDestroy` 已在 `libruntime_v100.so` 定义） | 是（`label_common.cc.o` 已进 `runtime_v200/runtime_v201`） |
| 14.16 | `rtLabelSwitchByIndex` | `ApiImpl::LabelSwitchByIndex -> curCtx->LabelSwitchByIndex -> Context::LabelSwitchByIndex` | `ApiImplDavid::LabelSwitchByIndex -> CondLabelSwitchByIndex` | `ApiImpl::LabelSwitchByIndex -> CondLabelSwitchByIndex(label_stars.cc)` | `ApiImpl::LabelSwitchByIndex(由 David 继承) -> CondLabelSwitchByIndex(label_starsv2.cc)` | 是（OBP） | 否 | 已无 `LabelSwitchByIndex -> CondLabelSwitchByIndex` 包装链；David 实现已从 `cond_starsv2.cc` 迁到 `label_starsv2.cc` | 是（`label_stars.cc.o` 已进 `runtime_v100`） | 是（`label_starsv2.cc.o` 已进 `runtime_v200/runtime_v201`） |

## 2.2 接口声明对比表（含全部参数）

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

## 3. 接口逐项对比

### 6.20 `rtStreamSwitchEx`

重构前 OBP 实现：
- `rtStreamSwitchEx -> ApiImpl::StreamSwitchEx -> curCtx->StreamSwitchEx -> Context::StreamSwitchEx`。

重构前 David 实现：
- `rtStreamSwitchEx -> ApiImplDavid::StreamSwitchEx -> CondStreamSwitchEx`。

重构后 OBP 实现：
- `rtStreamSwitchEx -> ApiImpl::StreamSwitchEx -> CondStreamSwitchEx(..., curCtx)`。
- OBP 实现在 `src/runtime/feature/src/launch/cond_stars.cc`。

重构后 David 实现：
- `rtStreamSwitchEx -> ApiImplDavid::StreamSwitchEx -> CondStreamSwitchEx(..., curCtx)`。
- David 实现在 `src/runtime/feature/src/launch/cond_starsv2.cc`，`ctx` 当前 `UNUSED(ctx)`。

### 6.21 `rtStreamSwitchN`

重构前 OBP 实现：
- `rtStreamSwitchN -> ApiImpl::StreamSwitchN -> curCtx->StreamSwitchN -> Context::StreamSwitchN`。

重构前 David 实现：
- `ApiImplDavid::StreamSwitchN` 仅做检查后 `return RT_ERROR_NONE`。

重构后 OBP 实现：
- `rtStreamSwitchN -> ApiImpl::StreamSwitchN -> CondStreamSwitchN(..., curCtx)`，实现位于 `cond_stars.cc`。

重构后 David 实现：
- 删除 `ApiImplDavid::StreamSwitchN` override，改为继承 `ApiImpl::StreamSwitchN`。
- `rtStreamSwitchN -> ApiImpl::StreamSwitchN(由 David 继承) -> CondStreamSwitchN(..., curCtx)`。
- David 平台上的历史 no-op 语义仍由 `cond_starsv2.cc` 中的 `CondStreamSwitchN` 保持。

### 14.7 `rtStreamSwitch`

- 该接口始终复用 `rtStreamSwitchEx` 链路。
- 重构后随 6.20 一并统一为 `CondStreamSwitchEx(..., curCtx)`。

### 14.8 `rtStreamActive`

重构前 OBP 实现：
- `ApiImpl::StreamActive -> curCtx->StreamActive -> Context::StreamActive`。

重构前 David 实现：
- `ApiImplDavid::StreamActive -> CondStreamActive`。

重构后 OBP 实现：
- `ApiImpl::StreamActive -> CondStreamActive(..., curCtx)`（`cond_stars.cc`）。

重构后 David 实现：
- 删除 `ApiImplDavid::StreamActive` override，改为继承 `ApiImpl::StreamActive`。
- 最终仍调用 `cond_starsv2.cc` 中的 `CondStreamActive`。

### 14.9 `rtLabelCreate`

- 重构前后一致：C API `rtLabelCreate` 仍直接返回 `RT_ERROR_FEATURE_NOT_SUPPORT`。
- 可执行创建链路仍以 `rtLabelCreateV2 / rtLabelCreateExV2` 为主。
- 这些可执行链路在重构后统一复用 `CondLabelCreate(..., curCtx)`。

### 14.10 `rtLabelCreateV2`

重构前：
- `ApiImpl::LabelCreate -> Context::LabelCreate`（David 继承同路径）。

重构后：
- `ApiImpl::LabelCreate -> CondLabelCreate(..., curCtx)`（David 继承同路径）。
- `CondLabelCreate` 实现在 `src/runtime/feature/src/launch/label_common.cc`。

### 14.11 `rtLabelCreateEx`

- C API 仍不支持。
- 内部 `ApiImpl::LabelCreateEx` 从 `curCtx->LabelCreate + SetStream` 改为 `CondLabelCreate(..., curCtx) + SetStream`。
- David 无新增 override，继续复用基类。

### 14.12 `rtLabelCreateExV2`

重构前：
- `ApiImpl::LabelCreateEx -> curCtx->LabelCreate + SetStream`（David 继承）。

重构后：
- `ApiImpl::LabelCreateEx -> CondLabelCreate(..., curCtx) + SetStream`（David 继承）。

### 14.13 `rtLabelListCpy`

重构前：
- `ApiImpl::LabelListCpy -> curCtx->LabelListCpy -> Context::LabelListCpy`。

重构后：
- `ApiImpl::LabelListCpy -> CondLabelListCpy(..., device)`。
- `CondLabelListCpy` 公共实现在 `label_common.cc`。

### 14.14 `rtLabelDestroy`

重构前：
- `ApiImpl::LabelDestroy -> curCtx->LabelDestroy -> Context::LabelDestroy`。

重构后：
- `ApiImpl::LabelDestroy -> CondLabelDestroy`。
- `CondLabelDestroy` 公共实现在 `label_common.cc`。

### 14.16 `rtLabelSwitchByIndex`

重构前 OBP：
- `ApiImpl::LabelSwitchByIndex -> curCtx->LabelSwitchByIndex -> Context::LabelSwitchByIndex`。

重构前 David：
- `ApiImplDavid::LabelSwitchByIndex -> CondLabelSwitchByIndex`。

重构后 OBP：
- `ApiImpl::LabelSwitchByIndex -> CondLabelSwitchByIndex`。
- Stars 实现在 `src/runtime/feature/src/launch/label_stars.cc`。

重构后 David：
- 删除 `ApiImplDavid::LabelSwitchByIndex` override，改为继承 `ApiImpl::LabelSwitchByIndex`。
- `ApiImpl::LabelSwitchByIndex` 直接调用 `CondLabelSwitchByIndex`。
- David 的 `CondLabelSwitchByIndex` 实现在 `src/runtime/feature/src/launch/label_starsv2.cc`。
- `src/runtime/feature/src/launch/cond_starsv2.cc` 不再保留 `CondLabelSwitchByIndex` 实现。

## 4. 补充变更（非 11 接口）

### 4.1 `CondLabelSet` 归属调整

- 声明迁移：
- 从 `src/runtime/feature/inc_c/cond_c.hpp` 移除 `CondLabelSet`。
- 在 `src/runtime/feature/inc_c/label_c.hpp` 声明 `CondLabelSet`。
- 实现迁移：
- 从 `src/runtime/feature/src/launch/cond_starsv2.cc` 移除实现。
- 在 `src/runtime/feature/src/launch/label_starsv2.cc` 增加 `CondLabelSet` 实现。
- 调用保持不变：`ApiImplDavid::LabelSet` 仍调用 `CondLabelSet`。

### 4.2 `api_impl.cc` 命名空间调用清理

- 删除 `using cce::runtime::Label*` 导入。
- 去掉前置 `::` 调用，改为在 `cce::runtime` 命名空间内直接调用：
- `CondLabelCreate`
- `CondLabelDestroy`
- `CondLabelListCpy`
- `CondLabelSwitchByIndex`

### 4.3 UT 适配

- `tests/ut/runtime/runtime/stub/cond_launch_stub.cc`：
- UT 桩函数名同步为 `CondLabelCreate/CondLabelDestroy/CondLabelListCpy`。
- `CondLabel*` UT 桩继续使用 `UT_WEAK`。
- `tests/ut/runtime/runtime/test/rt_utest_context.cc`、`tests/ut/runtime/runtime/test/platform/910B/rt_utest_context.cc`：
- 用例调用从 `LabelCreate/LabelDestroy` 改为 `CondLabelCreate/CondLabelDestroy`。

## 5. 关键文件变更归档

本次未提交代码涉及：
- `docs/cond_label_refactor_prompt.md`
- `src/runtime/feature/inc_c/cond_c.hpp`
- `src/runtime/feature/inc_c/api_impl_david.hpp`
- `src/runtime/feature/inc_c/label_c.hpp`
- `src/runtime/feature/src/api_impl/api_impl.cc`
- `src/runtime/feature/src/api_impl/api_impl_david.cc`
- `src/runtime/feature/src/launch/cond_starsv2.cc`
- `src/runtime/feature/src/launch/label_common.cc`
- `src/runtime/feature/src/launch/label_starsv2.cc`
- `src/runtime/feature/src/launch/label_stars.cc`
- `tests/ut/runtime/runtime/stub/cond_launch_stub.cc`
- `tests/ut/runtime/runtime/test/platform/910B/rt_utest_context.cc`
- `tests/ut/runtime/runtime/test/rt_utest_context.cc`

## 6. 结论

- 11 个接口的统一函数入口已与最新约束对齐，Label 统一函数命名已收敛为 `CondLabel*` 前缀。
- 6.21 已完成调用点归一：删除 `ApiImplDavid::StreamSwitchN` override，David 侧通过继承复用 `ApiImpl::StreamSwitchN`。
- 14.16 已完成“同名归一 + 去包装层”：`ApiImpl::LabelSwitchByIndex` 直接调用 `CondLabelSwitchByIndex`，David 实现在 `label_starsv2.cc`。
- `CondLabelSet` 已完成从 `cond_*` 到 `label_*` 的头文件与实现归属迁移。
- `rtLabelCreate`（14.9）对外行为保持不变，仍固定返回 `RT_ERROR_FEATURE_NOT_SUPPORT`。
- UT 桩和上下文相关 UT 用例已完成与新命名的一致性适配。
