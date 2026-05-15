# Runtime 接口归一架构契约

## 术语

- `OBP` / `Stars`：Stars 路径，`ApiImpl`，编入 `libruntime_v100.so`。
- `David`：David 路径，`ApiImplDavid`，编入 `libruntime_v200.so` / `libruntime_v201.so`。
- 平台实现后缀：Stars = `*_stars.cc`，David = `*_starsv2.cc`，公共 = `*_common.cc`。
- 当前仓库 Runtime core 代码位于 `src/runtime/core/`；C API 位于 `src/runtime/api/`；Runtime core CMake 位于 `src/runtime/cmake/`。
- `src/runtime/feature/` 不是普通 Runtime core 接口的默认落点，只保留给当前仍在 feature 子树维护的专项能力。

## 调用链模板

以 `rtMemcpyAsync` 为唯一对齐模板：

```text
rtXxx(...)
  -> apiInstance->Xxx(...)
  -> ApiImpl::Xxx(...)            // Stars
     or ApiImplDavid::Xxx(...)    // David，仅已有差异时保留 override
  -> UnifiedGlobalXxx(...)        // 同名统一全局函数，无平台后缀
  -> 平台文件中的实现（由 CMake 选择 *_stars.cc / *_starsv2.cc / *_common.cc）
```

参考对象：

- `rtMemcpyAsync`：`ApiImpl/ApiImplDavid -> MemcopyAsync -> memcpy_stars.cc / memcpy_starsv2.cc`
- `rtStreamSwitchEx`：`ApiImpl/ApiImplDavid -> CondStreamSwitchEx -> cond_stars.cc / cond_starsv2.cc`
- `rtCmoTaskLaunch`：`ApiImpl/ApiImplDavid -> CmoTaskLaunch -> cmo_barrier_stars.cc / cmo_barrier_starsv2.cc`

## 统一函数设计

- 统一函数名禁止 `ForStars` / `ForDavid` 后缀。
- 签名取 OBP + David 原有入参并集，不得删参改变语义。
- 头文件位置：`src/runtime/core/inc_c/<module>_c.hpp`。
- 若某平台不使用并集参数，在函数开头显式 `UNUSED(xxx)`。
- 若 David 侧已有同名全局函数，OBP 应复用该函数名；签名不足时扩展为并集签名，并在 David 实现中补 `UNUSED`。

## 文件布局

- `src/runtime/api/api_c.cc`：`rtXxx` C API 入口。
- `src/runtime/api/api.hpp`：`Api` 抽象接口声明。
- `src/runtime/core/src/api_impl/api_impl.hpp`、`src/runtime/core/src/api_impl/api_impl.cc`：`ApiImpl` 声明与 Stars 默认实现。
- `src/runtime/core/src/api_impl/api_impl_david.cc`：`ApiImplDavid` 差异实现。
- `src/runtime/core/inc/context/context.hpp`、`src/runtime/core/src/context/context.cc`：待清理的旧 `Context` 成员位置。
- `src/runtime/core/inc_c/<module>_c.hpp`：统一函数声明。
- `src/runtime/core/src/launch/<module>_stars.cc`：Stars 差异化实现。
- `src/runtime/core/src/launch/<module>_starsv2.cc`：David 差异化实现。
- `src/runtime/core/src/launch/<module>_common.cc`：OBP/David 一致实现。

规则：

- OBP 与 David 完全一致的统一函数放 `*_common.cc`。
- 存在真实差异的统一函数分别放 `*_stars.cc` 和 `*_starsv2.cc`。
- 禁止在两个平台文件中重复定义同一函数并同时编入同一目标库。
- 不得为规避同名冲突新增 `_StarsImpl` / `_DavidImpl` 等人为函数名。

## ApiImpl / ApiImplDavid

- `ApiImpl::Xxx` 调用同名统一全局函数。
- `ApiImplDavid::Xxx` 仅在重构前已有 override 且逻辑确有差异时保留，并改为调用同名统一全局函数。
- 重构前 David 继承基类实现的，重构后必须继续继承，不新增 override。
- 重构前 David 有 override 但逻辑与基类一致的，删除 override，改为继承。
- 重构后 `ApiImplDavid` 不得保留与 `ApiImpl` 同逻辑的 override。

## Context 清理

- 将 `Context` 成员函数中的主逻辑迁入统一全局函数。
- 在 `src/runtime/core/inc/context/context.hpp` 和 `src/runtime/core/src/context/context.cc` 删除目标接口对应成员声明与实现。
- 不允许保留空壳、转调、注释残留或新的 `curCtx->Xxx` 主逻辑。

## CMake 策略

- `src/runtime/cmake/v200.cmake`：包含 `${RUNTIME_CORE_DIR}/src/launch/*_starsv2.cc` + `*_common.cc`，不包含同名 `*_stars.cc`。
- `src/runtime/cmake/tiny.cmake`：包含 `${RUNTIME_CORE_DIR}/src/launch/*_stars.cc` + `*_common.cc`，不包含同名 `*_starsv2.cc`。
- `src/runtime/cmake/cmodel.cmake`：v100 列表含 `*_stars.cc`，v200 列表含 `*_starsv2.cc`，双方均含 `*_common.cc`。
- `src/runtime/cmake/runtime.cmake`：同 tiny 策略。
- 相关 target 需包含 `${RUNTIME_CORE_DIR}/inc_c`。

## 冗余收敛

ApiImpl 层：

- 对比 `ApiImpl::Xxx` 与 `ApiImplDavid::Xxx` 实现体。
- 若调用同一统一函数、传参相同且无额外逻辑差异，删除 David override。
- 变量名、空行、注释差异不构成保留 override 的理由。

平台实现层：

- 对比 `*_stars.cc` 与 `*_starsv2.cc` 中同名统一函数。
- 逻辑一致时迁到 `*_common.cc` 并从平台文件删除。
- 仅 `UNUSED(xxx)` 差异也视为不一致，不合并。

## 禁止项

1. 新增或保留 `ForStars` / `ForDavid` 后缀函数名。
2. `ApiImpl` / `ApiImplDavid` 继续通过 `curCtx->Xxx` 承载目标接口主逻辑。
3. 同一目标库同时编译 `*_stars.cc` 和 `*_starsv2.cc` 中的同名实现。
4. 通过 `_StarsImpl` / `_DavidImpl` 等人为命名规避同名冲突。
5. OBP 与 David 逻辑完全一致时仍重复实现，不抽到 `*_common.cc`。
6. 统一函数签名未覆盖 Stars 与 David 原有入参并集。
7. 在 `ApiImplDavid` 新增或保留重构前不存在的 override。
8. 在 `ApiImplDavid` 保留与 `ApiImpl` 同逻辑的 override。
9. 统一函数未按平台要求编入目标 so。
10. `Context` 中目标接口的成员声明或实现仍存在。
11. 将重构前 C API 直接返回 `RT_ERROR_FEATURE_NOT_SUPPORT` 的接口改成可执行路径。
