# Cond & Label 接口重构 Prompt

## Role (角色设定)

你是一位精通 C++ 和 CMake 构建系统的资深系统架构师，专注于 Runtime 底层架构的重构与优化。

---

## Objective (任务目标)

对 Runtime 模块中的 **Cond & Label** 相关接口进行重构，实现 **David** 与 **Stars** (OBP) 平台的代码物理隔离。目标是移除 `Context` 类中的以下成员函数，改为调用全局的 `cce::runtime::CondXxx` / `LabelXxx` 接口，并确保构建系统根据不同平台加载对应的源文件。

### 需要重构的接口清单 (11个)

| 序号 | 接口名称 | 当前 OBP 调用路径 |
|------|----------|-------------------|
| 6.20 | `rtStreamSwitchEx` | `ApiImpl::StreamSwitchEx` -> `Context::StreamSwitchEx` |
| 6.21 | `rtStreamSwitchN` | `ApiImpl::StreamSwitchN` -> `Context::StreamSwitchN` |
| 14.7 | `rtStreamSwitch` | `ApiImpl::StreamSwitch` -> `Context::StreamSwitchEx` |
| 14.8 | `rtStreamActive` | `ApiImpl::StreamActive` -> `Context::StreamActive` |
| 14.9 | `rtLabelCreate` | `ApiImpl::LabelCreate` -> `Context::LabelCreate` |
| 14.10 | `rtLabelCreateV2` | (同 `LabelCreate`) -> `Context::LabelCreate` |
| 14.11 | `rtLabelCreateEx` | `ApiImpl::LabelCreateEx` -> `Context::LabelCreate` |
| 14.12 | `rtLabelCreateExV2` | (同 `LabelCreateEx`) -> `Context::LabelCreate` |
| 14.13 | `rtLabelListCpy` | `ApiImpl::LabelListCpy` -> `Context::LabelListCpy` |
| 14.14 | `rtLabelDestroy` | `ApiImpl::LabelDestroy` -> `Context::LabelDestroy` |
| 14.16 | `rtLabelSwitchByIndex` | `ApiImpl::LabelSwitchByIndex` -> `Context::LabelSwitchByIndex` |

---

## Context (背景)

当前 Cond & Label 相关接口的实现逻辑混杂，David 和 Stars 平台存在依赖耦合：

1. **David 平台**：已在 `ApiImplDavid` 中重写部分接口（如 `StreamSwitchEx`、`StreamActive`、`LabelSwitchByIndex`），调用 `cond_c.cc` 中的 `CondXxx` 函数。
2. **Stars 平台 (OBP)**：在 `ApiImpl` 中通过 `curCtx->XxxMethod()` 调用 `Context` 类的成员函数。

### 重构策略

参考 `rtMemcpyAsync` 重构模式（commit `2129abe120b499fce79b6883d5f9fa0e4ba77756`），我们需要：
- 将 `Context` 中的相关成员函数逻辑提取为全局函数
- 通过文件物理隔离实现平台分离
- 更新 CMake 构建系统

> **重要原则**：如果 OBP 和 David 的实现方式一致（都调用了 Context 成员函数），应该抽取一个**公共的 C 函数**，放在公共文件中（如 `src/launch/cond_common.cc`），避免在 `cond_david.cc` 和 `cond_stars.cc` 中重复实现相同逻辑。只有当两个平台实现逻辑确实不同时，才分别在各自的平台文件中实现。

---

## Task Requirements (具体需求)

### 1. 文件重组 (File Reorganization)

#### 1.1 重命名现有文件
- **重命名**：将现有的 `src/launch/cond_c.cc` 重命名为 `src/launch/cond_david.cc`，作为 David 平台的实现。

#### 1.2 新建 Stars 平台实现文件
- **新建**：新建文件 `src/launch/cond_stars.cc`，用于存放 Stars 平台的 Cond 相关实现逻辑。
- **新建**：新建文件 `src/launch/label_stars.cc`，用于存放 Stars 平台的 Label 相关实现逻辑。

#### 1.3 新建/更新头文件
- **更新**：更新 `inc_c/cond_c.hpp`，添加 Stars 平台需要的全局函数声明。
- **新建**：新建 `inc_c/label_c.hpp`，声明 Label 相关的全局函数。

---

### 2. 代码重构 (Code Refactoring)

#### 2.1 修改 Context 类

**在 `inc/context/context.hpp` 中删除以下成员函数声明**：
- `rtError_t StreamSwitchEx(...)`
- `rtError_t StreamSwitchN(...)`
- `rtError_t StreamActive(...)`
- `rtError_t LabelCreate(...)`
- `rtError_t LabelDestroy(...)`
- `rtError_t LabelListCpy(...)`
- `rtError_t LabelSwitchByIndex(...)`

**在 `src/context/context.cc` 中删除上述函数的实现代码**（约 200+ 行）：
- `Context::StreamSwitchEx` (L3138-3163)
- `Context::StreamSwitchN` (L3166-3202)
- `Context::StreamActive` (L3204-3253)
- `Context::LabelCreate` (L3255-3273)
- `Context::LabelDestroy` (L3275-3279)
- `Context::LabelListCpy` (L3513-3572)
- `Context::LabelSwitchByIndex` (L3486-3511)

#### 2.2 新建 Stars 平台全局函数

**在 `src/launch/cond_stars.cc` 中实现以下函数**：

```cpp
namespace cce {
namespace runtime {

// 从 Context::StreamSwitchEx 迁移
rtError_t CondStreamSwitchExForStars(const void * const ptr, const rtCondition_t condition,
    const void * const valuePtr, const Stream * const trueStream, Stream * const stm,
    const rtSwitchDataType_t dataType);

// 从 Context::StreamSwitchN 迁移
rtError_t CondStreamSwitchNForStars(const void * const ptr, const uint32_t size,
    const void * const valuePtr, Stream ** const trueStreamPtr, const uint32_t elementSize,
    Stream * const stm, const rtSwitchDataType_t dataType);

// 从 Context::StreamActive 迁移
rtError_t CondStreamActiveForStars(const Stream * const activeStream, Stream * const stm);

}  // namespace runtime
}  // namespace cce
```

**在 `src/launch/label_stars.cc` 中实现以下函数**：

```cpp
namespace cce {
namespace runtime {

// 从 Context::LabelCreate 迁移
rtError_t LabelCreateForStars(Label ** const result, Model * const mdl, Context * const ctx);

// 从 Context::LabelDestroy 迁移
rtError_t LabelDestroyForStars(const Label *delLabel);

// 从 Context::LabelListCpy 迁移
rtError_t LabelListCpyForStars(Label ** const labelList, const uint32_t labelNumber,
    void * const dst, const uint32_t dstMax, Device * const device);

// 从 Context::LabelSwitchByIndex 迁移
rtError_t LabelSwitchByIndexForStars(void * const ptr, const uint32_t maxIndex,
    void * const labelInfoPtr, Stream * const stm);

}  // namespace runtime
}  // namespace cce
```

#### 2.3 更新调用点

**扫描并修改 `src/api_impl/api_impl.cc` 中的以下调用点**：

| 原调用 | 新调用 |
|--------|--------|
| `curCtx->StreamSwitchEx(...)` | `CondStreamSwitchExForStars(...)` |
| `curCtx->StreamSwitchN(...)` | `CondStreamSwitchNForStars(...)` |
| `curCtx->StreamActive(...)` | `CondStreamActiveForStars(...)` |
| `curCtx->LabelCreate(...)` | `LabelCreateForStars(..., curCtx)` |
| `curCtx->LabelDestroy(...)` | `LabelDestroyForStars(...)` |
| `curCtx->LabelListCpy(...)` | `LabelListCpyForStars(..., curCtx->Device_())` |
| `curCtx->LabelSwitchByIndex(...)` | `LabelSwitchByIndexForStars(...)` |

**注意**：
- 确保引入正确的头文件（如 `inc_c/cond_c.hpp`、`inc_c/label_c.hpp`）
- 如果遇到头文件路径找不到的问题，请使用相对路径（如 `../../inc_c/cond_c.hpp`）进行修复
- 需要传递必要的 `Context*` 或 `Device*` 参数给新的全局函数

---

### 3. 构建系统更新 (Build System Updates)

修改以下 CMake 文件以适配新的文件结构：

#### 3.1 v200.cmake (David 平台)
- 将源文件列表中的 `src/launch/cond_c.cc` 替换为 `src/launch/cond_david.cc`

#### 3.2 tiny.cmake (Stars 平台)
- 在源文件列表中新增：
  - `src/launch/cond_stars.cc`
  - `src/launch/label_stars.cc`

#### 3.3 cmodel.cmake
- **v100 列表**新增：
  - `src/launch/cond_stars.cc`
  - `src/launch/label_stars.cc`
- **v200 列表**将 `src/launch/cond_c.cc` 替换为 `src/launch/cond_david.cc`

#### 3.4 Include 路径修正
- 确保所有相关 CMake 文件中包含 `${CMAKE_CURRENT_SOURCE_DIR}/inc_c`，以解决头文件查找问题

---

## Definition of Done (验收标准)

### 1. 代码质量
- 所有代码修改符合 C++ 规范
- 无冗余的 `Context` 成员函数残留
- 新增的全局函数逻辑与原 `Context` 成员函数功能一致

### 2. 构建验证
在项目根目录执行 `bash build.sh`，构建必须成功（Build Success）。

### 3. 单元测试验证
执行以下命令，所有测试必须通过：

```bash
export ASAN_OPTIONS=handle_segv=0:detect_leaks=0

bash tests/build_ut.sh --ut runtime --target runtime_ut -- --gtest_filter='-CloudV2NpuDriverTest.*'
```

### 4. 功能验证
生成的动态库（如 `libruntime_v200.so`、`libruntime_v100.so` 等）必须包含正确的平台实现符号，无链接错误。

---

## 参考实现

### 参考文件
- **已有 David 实现**：`src/launch/cond_c.cc` (当前 David 平台的 Cond 实现)
- **memcpy 重构模式**：commit `2129abe120b499fce79b6883d5f9fa0e4ba77756`
  - `src/launch/memcpy_david.cc` (David 平台)
  - `src/launch/memcpy_stars.cc` (Stars 平台)

### 现有 David 实现参考

当前 `cond_c.cc` 中已实现的 David 函数：
- `CondStreamActive` (L45-89)
- `CondLabelSwitchByIndex` (L91-123)
- `CondStreamSwitchEx` (L125-154)
- `CondLabelSet` (L156-194)
- `CondMemWaitValue` (L196-232)

---

## 附录：接口详细对比

请参考 `/home/daijinling/code/work/runtime/docs/cond_label_api_comparison.md` 获取完整的接口对比分析。
