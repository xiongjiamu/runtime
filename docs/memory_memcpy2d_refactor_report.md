# Memory 模块 rtMemcpy2dAsync 接口重构报告

## 章节 1：总体架构变化

本次重构将 `rtMemcpy2dAsync` (即 `MemCopy2DAsync`) 接口从 Context 成员函数模式迁移到统一全局函数模式，严格对齐 `rtMemcpyAsync` 已落地的架构。

### 重构前

```
rtMemcpy2dAsync (C API)
  -> apiInstance->MemCopy2DAsync()
  -> ApiImpl::MemCopy2DAsync()          // Stars: 经过 Context
       -> curCtx->MemCopy2DAsync()
       -> Context::MemCopy2DAsync()     // 主逻辑在 Context 中
  -> ApiImplDavid::MemCopy2DAsync()     // David: 有 override
       -> Memcpy2DAsync()              // 直接调用全局函数 (memcpy_starsv2.cc)
```

### 重构后

```
rtMemcpy2dAsync (C API)
  -> apiInstance->MemCopy2DAsync()
  -> ApiImpl::MemCopy2DAsync()          // Stars & David 共用（David 继承基类）
       -> Memcpy2DAsync()              // 统一全局函数
       -> memcpy_stars.cc              // Stars 平台实现（编入 libruntime_v100.so）
       -> memcpy_starsv2.cc            // David 平台实现（编入 libruntime_v200.so / v201.so）
```

### 关键变化

1. **Context 解耦**：`Context::MemCopy2DAsync` 声明与实现已彻底删除
2. **统一入口**：Stars 新增 `Memcpy2DAsync` 全局函数（从 Context 迁移逻辑）
3. **继承收敛**：`ApiImplDavid::MemCopy2DAsync` override 已删除，David 继承 `ApiImpl` 基类实现
4. **平台隔离**：Stars / David 差异化实现分别在 `memcpy_stars.cc` / `memcpy_starsv2.cc`，由 CMake 选择编译

---

## 章节 2：接口对比总表

| 序号 | 接口名称 | 重构前 OBP 实现 | 重构前 David 实现 | 重构后 OBP 实现 | 重构后 David 实现 | 重构前使用Context | 实现是否一致 | 备注 | OBP 编入 v100 | David 编入 v200/v201 |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | MemCopy2DAsync | `ApiImpl::MemCopy2DAsync -> curCtx->MemCopy2DAsync -> Context::MemCopy2DAsync` | `ApiImplDavid::MemCopy2DAsync(override) -> Memcpy2DAsync(全局, memcpy_starsv2.cc)` | `ApiImpl::MemCopy2DAsync -> Memcpy2DAsync(全局, memcpy_stars.cc)` | 继承 ApiImpl 基类 -> `Memcpy2DAsync(全局, memcpy_starsv2.cc)` | 是(OBP) | ApiImpl 层循环逻辑一致，底层平台实现不同 | David override 已删除，改为继承 | ✅ | ✅ |

---

## 章节 3：接口声明对比表

| 序号 | 接口名 | 重构前 OBP 接口声明（Context 级） | 重构前 David 接口声明（全局函数） | 重构后实现（统一函数声明） | 参数变化 |
|---|---|---|---|---|---|
| 1 | Memcpy2DAsync | `rtError_t Context::MemCopy2DAsync(void* dst, uint64_t dstPitch, const void* src, uint64_t srcPitch, uint64_t width, uint64_t height, rtMemcpyKind_t kind, uint64_t* realSize, Stream* stm, uint64_t fixedSize)` | `rtError_t Memcpy2DAsync(void* dst, uint64_t dstPitch, const void* src, uint64_t srcPitch, uint64_t width, uint64_t height, rtMemcpyKind_t kind, uint64_t* realSize, Stream* stm, uint64_t fixedSize)` | `rtError_t Memcpy2DAsync(void* dst, uint64_t dstPitch, const void* src, uint64_t srcPitch, uint64_t width, uint64_t height, rtMemcpyKind_t kind, uint64_t* realSize, Stream* stm, uint64_t fixedSize)` | 无变化，参数签名已一致 |

---

## 章节 4：逐接口详细变更

### MemCopy2DAsync

#### 重构前 OBP 调用链
```
rtMemcpy2dAsync (api_c.cc:1277)
  -> apiInstance->MemCopy2DAsync()
  -> ApiImpl::MemCopy2DAsync (api_impl.cc:6616)
    -> while 循环处理大数据块
      -> curCtx->MemCopy2DAsync() （每块）
    -> Context::MemCopy2DAsync (context.cc:2097)
      -> stm->AllocTask() + MemcpyAsyncTaskInitV2() + device_->SubmitTask()
```

#### 重构前 David 调用链
```
rtMemcpy2dAsync (api_c.cc:1277)
  -> apiInstance->MemCopy2DAsync()
  -> ApiImplDavid::MemCopy2DAsync (api_impl_david.cc:798) [override]
    -> while 循环处理大数据块
      -> Memcpy2DAsync() （每块，全局函数）
    -> Memcpy2DAsync (memcpy_starsv2.cc:71)
      -> CheckTaskCanSend() + AllocTaskInfoForCapture() + MemcpyAsyncTaskInitV2() + DavidSendTask()
```

#### 重构后 OBP/David 统一调用链
```
rtMemcpy2dAsync (api_c.cc:1277)
  -> apiInstance->MemCopy2DAsync()
  -> ApiImpl::MemCopy2DAsync (api_impl.cc:6616)  [David 继承基类]
    -> while 循环处理大数据块
      -> Memcpy2DAsync() （每块，全局函数）
    -> Stars: Memcpy2DAsync (memcpy_stars.cc:58)
      -> stm->AllocTask() + MemcpyAsyncTaskInitV2() + stm->Device_()->SubmitTask()
    -> David: Memcpy2DAsync (memcpy_starsv2.cc:71)
      -> CheckTaskCanSend() + AllocTaskInfoForCapture() + MemcpyAsyncTaskInitV2() + DavidSendTask()
```

#### 实现文件位置
- 头文件声明：`src/runtime/feature/inc_c/memcpy_c.hpp:21`
- Stars 实现：`src/runtime/feature/src/launch/memcpy_stars.cc:58`
- David 实现：`src/runtime/feature/src/launch/memcpy_starsv2.cc:71`

---

## 章节 5：补充变更

### UT 适配变更

以下测试文件中的 `ctx->MemCopy2DAsync(...)` 调用改为 `Memcpy2DAsync(...)` 全局函数调用：

1. `tests/ut/runtime/runtime/test/rt_utest_context.cc`
   - `ContextTest::memcpy2d_invalid_stream`：调用改为全局函数
   - `ContextTest::MemCopy2DAsync_invalid_stream`：调用改为全局函数，设置 `stream->context_ = ctx`
   - `ContextTest::MemCopy2DAsync_test`：调用改为全局函数，设置 `stream->context_ = ctx`，mock 对象从 `ctx->device_` 改为 `static_cast<Device*>(device)`

2. `tests/ut/runtime/runtime/test/platform/others/rt_utest_api.cc`
   - `ApiTest::memcpy2d_async_success_d2d`：mock 从 `MOCKER_CPP(&Context::MemCopy2DAsync)` 改为 `MOCKER(Memcpy2DAsync)`

3. `tests/ut/runtime/runtime/test/platform/910B/rt_utest_context.cc`
   - `CloudV2ContextTest::memcpy2d_invalid_stream`：调用改为全局函数
   - `CloudV2ContextTest::MemCopy2DAsync_invalid_stream`：调用改为全局函数，设置 `stream->context_ = ctx`
   - `CloudV2ContextTest::MemCopy2DAsync_test`：调用改为全局函数，设置 `stream->context_ = ctx`，mock 对象从 `ctx->device_` 改为 `static_cast<Device*>(device)`

### UT 新增 include

- `rt_utest_context.cc`：新增 `#include "memcpy_c.hpp"`
- `platform/others/rt_utest_api.cc`：新增 `#include "memcpy_c.hpp"`
- `platform/910B/rt_utest_context.cc`：新增 `#include "memcpy_c.hpp"`

---

## 章节 6：关键文件变更归档

| 序号 | 文件路径 | 变更类型 | 变更说明 |
|---|---|---|---|
| 1 | `src/runtime/feature/src/launch/memcpy_stars.cc` | 修改 | 新增 `Memcpy2DAsync` 全局函数实现（从 Context 迁移），新增 `#include "task_info.hpp"` |
| 2 | `src/runtime/feature/src/api_impl/api_impl.cc` | 修改 | `ApiImpl::MemCopy2DAsync` 中 `curCtx->MemCopy2DAsync(...)` 改为 `Memcpy2DAsync(...)` |
| 3 | `src/runtime/feature/src/api_impl/api_impl_david.cc` | 修改 | 删除 `ApiImplDavid::MemCopy2DAsync` override 实现 |
| 4 | `src/runtime/feature/inc_c/api_impl_david.hpp` | 修改 | 删除 `MemCopy2DAsync` override 声明 |
| 5 | `src/runtime/feature/inc/context/context.hpp` | 修改 | 删除 `MemCopy2DAsync` 成员函数声明 |
| 6 | `src/runtime/feature/src/context/context.cc` | 修改 | 删除 `Context::MemCopy2DAsync` 成员函数实现 |
| 7 | `tests/ut/runtime/runtime/test/rt_utest_context.cc` | 修改 | UT 适配：调用从 Context 改为全局函数 |
| 8 | `tests/ut/runtime/runtime/test/platform/others/rt_utest_api.cc` | 修改 | UT 适配：mock 从 Context 改为全局函数 |
| 9 | `tests/ut/runtime/runtime/test/platform/910B/rt_utest_context.cc` | 修改 | UT 适配：调用从 Context 改为全局函数 |
