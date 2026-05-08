# memory 接口归一重构报告：rtMemcpy2dAsync

## 1. 总体架构变化

本次重构对象为 `rtMemcpy2dAsync` 对应的内部 `MemCopy2DAsync` 路径。重构前，OBP 平台的 2D 异步拷贝提交逻辑位于 `Context::MemCopy2DAsync`；David 平台已经通过全局 `Memcpy2DAsync` 进入 `memcpy_starsv2.cc`。

重构后，OBP 与 David 在 `ApiImpl` 层统一调用全局 `Memcpy2DAsync`，再由平台编译挂载选择实现文件：

| 平台 | 重构后实现文件 | 编入目标 |
|------|----------------|----------|
| OBP/v100 | `src/runtime/core/src/launch/memcpy_stars.cc` | `runtime_v100` |
| David/v200 | `src/runtime/core/src/launch/memcpy_starsv2.cc` | `runtime_v200` |
| David/v201 | `src/runtime/core/src/launch/memcpy_starsv2.cc` | `runtime_v201` |

`Context` 不再承载 `MemCopy2DAsync` 的任务创建和提交实现，保留上下文与流管理职责。

## 2. 接口对比总表

| 对外接口 | API 入口 | 重构前 OBP 调用链 | 重构前 David 调用链 | 重构后 OBP 调用链 | 重构后 David 调用链 | Context 成员残留 | 平台实现是否一致 |
|----------|----------|-------------------|---------------------|-------------------|---------------------|------------------|------------------|
| `rtMemcpy2dAsync` | `ApiImpl::MemCopy2DAsync` / `ApiImplDavid::MemCopy2DAsync` | `rtMemcpy2dAsync -> ApiImpl::MemCopy2DAsync -> Context::MemCopy2DAsync -> TaskInfo/SubmitTask` | `rtMemcpy2dAsync -> ApiImplDavid::MemCopy2DAsync -> Memcpy2DAsync -> memcpy_starsv2.cc` | `rtMemcpy2dAsync -> ApiImpl::MemCopy2DAsync -> Memcpy2DAsync -> memcpy_stars.cc` | `rtMemcpy2dAsync -> ApiImplDavid::MemCopy2DAsync -> Memcpy2DAsync -> memcpy_starsv2.cc` | 否 | 否，OBP 与 David 仍分别实现 |

## 3. 接口声明对比表

| 声明位置 | 重构前 | 重构后 | 参数变化 | 说明 |
|----------|--------|--------|----------|------|
| `src/runtime/api/api_c.cc` | `rtMemcpy2dAsync(...)` 调用 `apiInstance->MemCopy2DAsync(...)` | 不变 | 无 | 对外 C API 行为入口不变 |
| `src/runtime/core/src/api_impl/api_impl.cc` | `ApiImpl::MemCopy2DAsync(...)` 内部调用 `curCtx->MemCopy2DAsync(...)` | 改为调用全局 `Memcpy2DAsync(...)` | 无 | 保留参数校验、默认流和分片循环逻辑 |
| `src/runtime/core/src/api_impl/api_impl_david.cc` | `ApiImplDavid::MemCopy2DAsync(...)` 调用全局 `Memcpy2DAsync(...)` | 不变 | 无 | David UB 同步路径保持原逻辑 |
| `src/runtime/core/inc/context/context.hpp` | 声明 `Context::MemCopy2DAsync(...)` | 删除该成员声明 | 无 | Context 不再暴露该 launch 实现 |
| `src/runtime/core/inc_c/memcpy_c.hpp` | 声明全局 `Memcpy2DAsync(...)` | 不变 | 无 | OBP/David 共用声明 |

## 4. 逐接口详细变更

### rtMemcpy2dAsync

`rtMemcpy2dAsync` 的 C API 入口未改动，仍通过 `apiInstance->MemCopy2DAsync(...)` 进入平台 API 实现对象。

### ApiImpl::MemCopy2DAsync

OBP 路径保留原有上下文获取、默认流处理、stream/context 匹配校验、D2D 分片循环和 `remainSize` 更新逻辑。循环内的提交调用从 `curCtx->MemCopy2DAsync(...)` 改为全局 `Memcpy2DAsync(...)`。

### Memcpy2DAsync（OBP）

在 `memcpy_stars.cc` 新增 OBP 平台全局实现，迁移原 `Context::MemCopy2DAsync` 的核心行为：

| 步骤 | 重构后处理 |
|------|------------|
| stream 校验 | `NULL_PTR_RETURN_MSG(stm, RT_ERROR_STREAM_NULL)` |
| device 获取 | 通过 `stm->Device_()` 获取提交设备 |
| task 分配 | `stm->AllocTask(..., TS_TASK_TYPE_MEMCPY, ...)` |
| task 初始化 | `MemcpyAsyncTaskInitV2(...)` |
| realSize 回写 | `taskAsync2d->u.memcpyAsyncTaskInfo.size` |
| task 提交 | `dev->SubmitTask(taskAsync2d, stm->Context_() ? stm->Context_()->TaskGenCallback_() : nullptr)` |
| 异常回收 | `dev->GetTaskFactory()->Recycle(taskAsync2d)` |

### Memcpy2DAsync（David）

David 平台仍使用 `memcpy_starsv2.cc` 中已有实现。该实现包含 David 平台的 UB/DMA 提交流程，与 OBP 的 TaskInfo 提交流程不同，因此未抽取为公共实现。

### Context::MemCopy2DAsync

删除 `context.hpp` 中的成员声明和 `context.cc` 中的成员定义。相关单元测试改为直接验证全局 `Memcpy2DAsync`。

## 5. 补充变更

| 文件 | 变更 |
|------|------|
| `tests/ut/runtime/runtime/test/rt_utest_context.cc` | 将 `Context::MemCopy2DAsync` 测试改为全局 `Memcpy2DAsync` |
| `tests/ut/runtime/runtime/test/platform/910B/rt_utest_context.cc` | 同步 910B 平台 context 测试调用点 |
| `tests/ut/runtime/runtime/test/rt_utest_api.hpp` | 增加 `memcpy_c.hpp`，支持 API 测试 mock 全局 `Memcpy2DAsync` |
| `tests/ut/runtime/runtime/test/platform/others/rt_utest_api.cc` | 在 `memcpy2d_async_success_d2d` 中 mock 全局 `Memcpy2DAsync`，验证 ApiImpl 已切到全局函数 |

验收结果：

| 类型 | 命令/检查 | 结果 |
|------|-----------|------|
| 全量构建 | `bash build.sh` | 通过，生成 runtime 包 |
| diff 空白检查 | `git diff --check` | 通过 |
| 静态残留检查 | 搜索 `curCtx->MemCopy2DAsync`、`ctx->MemCopy2DAsync`、`Context::MemCopy2DAsync`、`Memcpy2DAsyncForStars`、`Memcpy2DAsyncForDavid` | 无残留 |
| 链接挂载 | `runtime_v100` link.txt 包含 `memcpy_stars.cc.o`，`runtime_v200/runtime_v201` link.txt 包含 `memcpy_starsv2.cc.o` | 通过 |
| 符号检查 | 对平台目标文件执行 `nm --defined-only --demangle` | v100/v200/v201 均存在 `cce::runtime::Memcpy2DAsync(...)` |
| 定向 LLT | `ContextTest.*Memcpy2DAsync*`、`CloudV2ContextTest.*Memcpy2DAsync*`、`ApiTest.memcpy2d_async_success_d2d`、`ApiDavidTest.memcpy2d_async_success_d2d`、`ApiDavidTest.test_memcpy2d_async_david_ub_path` | 9 个用例通过 |

## 6. 关键文件变更归档

| 文件 | 关键变更 |
|------|----------|
| `src/runtime/core/src/launch/memcpy_stars.cc` | 新增 OBP 全局 `Memcpy2DAsync` 实现 |
| `src/runtime/core/src/api_impl/api_impl.cc` | `ApiImpl::MemCopy2DAsync` 改为调用全局 `Memcpy2DAsync` |
| `src/runtime/core/inc/context/context.hpp` | 删除 `Context::MemCopy2DAsync` 声明 |
| `src/runtime/core/src/context/context.cc` | 删除 `Context::MemCopy2DAsync` 定义 |
| `src/runtime/core/inc_c/memcpy_c.hpp` | 全局 `Memcpy2DAsync` 声明复用，无参数变化 |
| `src/runtime/core/src/launch/memcpy_starsv2.cc` | David 全局实现复用，无语义变更 |
| `tests/ut/runtime/runtime/test/rt_utest_context.cc` | 更新 OBP context 相关 UT |
| `tests/ut/runtime/runtime/test/platform/910B/rt_utest_context.cc` | 更新 910B context 相关 UT |
| `tests/ut/runtime/runtime/test/platform/others/rt_utest_api.cc` | 更新 API 层 mock，覆盖全局调用 |
| `tests/ut/runtime/runtime/test/rt_utest_api.hpp` | 增加全局 memcpy 声明头文件依赖 |
