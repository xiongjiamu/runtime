# Memory 模块 rtMemcpy2dAsync 接口归一重构报告

## 章节 1：总体架构变化

本次重构将 `rtMemcpy2dAsync`（对应内部方法 `MemCopy2DAsync`）的 OBP (Stars) 路径从 Context 成员函数迁出到统一全局函数 `Memcpy2DAsync`，与 David 侧已有的全局函数对齐，实现了调用链的归一化。

**重构前：**
- OBP：`rtMemcpy2dAsync → ApiImpl::MemCopy2DAsync → curCtx->MemCopy2DAsync → Context::MemCopy2DAsync`
- David：`rtMemcpy2dAsync → ApiImplDavid::MemCopy2DAsync → Memcpy2DAsync（全局函数）`

**重构后：**
- OBP：`rtMemcpy2dAsync → ApiImpl::MemCopy2DAsync → Memcpy2DAsync（全局函数，memcpy_stars.cc）`
- David：`rtMemcpy2dAsync → ApiImpl::MemCopy2DAsync（继承） → Memcpy2DAsync（全局函数，memcpy_starsv2.cc）`

关键变化：
1. Context 中 `MemCopy2DAsync` 成员函数声明与实现已彻底删除
2. Stars 侧在 `memcpy_stars.cc` 中新增了 `Memcpy2DAsync` 全局函数实现
3. `ApiImplDavid::MemCopy2DAsync` 的 override 已删除，改为继承 `ApiImpl` 基类实现
4. David 侧 `memcpy_starsv2.cc` 中的 `Memcpy2DAsync` 实现保持不变

## 章节 2：接口对比总表

| 序号 | 接口名称 | 重构前 OBP 实现 | 重构前 David 实现 | 重构后 OBP 实现 | 重构后 David 实现 | 重构前是否使用了 Context | 实现是否一致 | 备注 | OBP 编入 libruntime_v100.so | David 编入 libruntime_v200.so/v201.so |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | MemCopy2DAsync | `ApiImpl::MemCopy2DAsync → curCtx->MemCopy2DAsync` (context.cc) | `ApiImplDavid::MemCopy2DAsync → Memcpy2DAsync` (memcpy_starsv2.cc) | `ApiImpl::MemCopy2DAsync → Memcpy2DAsync` (memcpy_stars.cc) | 继承 ApiImpl（通过 memcpy_starsv2.cc 中的 Memcpy2DAsync） | 是 | 否（Stars: AllocTask/SubmitTask; David: AllocTaskInfoForCapture/DavidSendTask） | ApiImpl 层循环逻辑一致，底层平台实现不同 | ✓ | ✓ |

## 章节 3：接口声明对比表

| 序号 | 接口名 | 重构前 OBP 接口声明（Context 级） | 重构前 David 接口声明（全局函数） | 重构后实现（统一函数声明） | 参数变化 |
|---|---|---|---|---|---|
| 1 | Memcpy2DAsync | `Context::MemCopy2DAsync(void* dst, uint64_t dstPitch, const void* src, uint64_t srcPitch, uint64_t width, uint64_t height, rtMemcpyKind_t kind, uint64_t* realSize, Stream* stm, uint64_t fixedSize)` | `Memcpy2DAsync(void* dst, uint64_t dstPitch, const void* src, uint64_t srcPitch, uint64_t width, uint64_t height, rtMemcpyKind_t kind, uint64_t* realSize, Stream* stm, uint64_t fixedSize)` | `Memcpy2DAsync(void* dst, uint64_t dstPitch, const void* src, uint64_t srcPitch, uint64_t width, uint64_t height, rtMemcpyKind_t kind, uint64_t* realSize, Stream* stm, uint64_t fixedSize)` | 无变化 |

## 章节 4：逐接口详细变更

### MemCopy2DAsync

**重构前 OBP 调用链：**
```
rtMemcpy2dAsync (api_c.cc:1267)
  → apiInstance->MemCopy2DAsync()
  → ApiImpl::MemCopy2DAsync (api_impl.cc:6631)
    → curCtx->MemCopy2DAsync() [循环调用]
    → Context::MemCopy2DAsync (context.cc:2008)
      → stm->AllocTask() + MemcpyAsyncTaskInitV2()
      → device_->SubmitTask()
```

**重构前 David 调用链：**
```
rtMemcpy2dAsync (api_c.cc:1267)
  → apiInstance->MemCopy2DAsync()
  → ApiImplDavid::MemCopy2DAsync (api_impl_david.cc:794) [override]
    → Memcpy2DAsync() [循环调用]
    → Memcpy2DAsync (memcpy_starsv2.cc:71)
      → AllocTaskInfoForCapture() + MemcpyAsyncTaskInitV2()
      → DavidSendTask()
```

**重构后 OBP 调用链：**
```
rtMemcpy2dAsync (api_c.cc:1267)
  → apiInstance->MemCopy2DAsync()
  → ApiImpl::MemCopy2DAsync (api_impl.cc:6631)
    → Memcpy2DAsync() [循环调用]
    → Memcpy2DAsync (memcpy_stars.cc:57)
      → stm->AllocTask() + MemcpyAsyncTaskInitV2()
      → stm->Device_()->SubmitTask()
```

**重构后 David 调用链：**
```
rtMemcpy2dAsync (api_c.cc:1267)
  → apiInstance->MemCopy2DAsync()
  → ApiImpl::MemCopy2DAsync (api_impl.cc:6631) [继承基类]
    → Memcpy2DAsync() [循环调用]
    → Memcpy2DAsync (memcpy_starsv2.cc:71) [CMake 选择]
      → AllocTaskInfoForCapture() + MemcpyAsyncTaskInitV2()
      → DavidSendTask()
```

**实现文件位置：**
- 统一函数声明：`src/runtime/core/inc_c/memcpy_c.hpp`
- Stars 平台实现：`src/runtime/core/src/launch/memcpy_stars.cc`
- David 平台实现：`src/runtime/core/src/launch/memcpy_starsv2.cc`

## 章节 5：补充变更

### UT 适配
- `tests/ut/runtime/runtime/test/rt_utest_context.cc`：
  - 3 处 `ctx->MemCopy2DAsync()` 改为 `Memcpy2DAsync()`
  - 2 个测试（`MemCopy2DAsync_invalid_stream`、`MemCopy2DAsync_test`）中补充 `stream->context_ = ctx` 设置和 SubmitTask mock 适配
- `tests/ut/runtime/runtime/test/platform/910B/rt_utest_context.cc`：
  - 5 处 `ctx->MemCopy2DAsync()` 改为 `Memcpy2DAsync()`
  - 2 个测试同上适配

## 章节 6：关键文件变更归档

| 文件路径 | 变更类型 | 说明 |
|---|---|---|
| `src/runtime/core/src/launch/memcpy_stars.cc` | 新增函数 | Stars 平台 `Memcpy2DAsync` 全局函数 |
| `src/runtime/core/src/api_impl/api_impl.cc` | 修改 | `ApiImpl::MemCopy2DAsync` 改为调用全局 `Memcpy2DAsync` |
| `src/runtime/core/src/api_impl/api_impl_david.cc` | 删除 | 删除 `ApiImplDavid::MemCopy2DAsync` override |
| `src/runtime/core/inc_c/api_impl_david.hpp` | 删除 | 删除 `MemCopy2DAsync` override 声明 |
| `src/runtime/inc/context/context.hpp` | 删除 | 删除 `MemCopy2DAsync` 成员函数声明 |
| `src/runtime/core/src/context/context.cc` | 删除 | 删除 `Context::MemCopy2DAsync` 实现 |
| `tests/ut/runtime/runtime/test/rt_utest_context.cc` | 适配 | UT 调用点改为全局函数 |
| `tests/ut/runtime/runtime/test/platform/910B/rt_utest_context.cc` | 适配 | UT 调用点改为全局函数 |
