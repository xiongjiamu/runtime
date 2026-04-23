# msprof SIGINT 信号处理：问题分析、修复方案与验证

**文件**：`src/dfx/msprof/collector/dvvp/msprof/engine/src/prof_acl_mgr.cpp`  
**分支**：`fix_sigint`  
**日期**：2026-04-23

---

## 背景

msprof 在 `ProfAclMgr::Init()` 中通过 `RegisterSiganlHandler()` 注册 SIGINT 处理器，
目的是在用户按下 Ctrl+C 时先执行 profiling 资源清理，再转发信号给原有处理器。
本次共修复三类 bug，涉及两个源文件：

| 文件 | 修改内容 |
|------|---------|
| `src/.../msprof/engine/src/prof_acl_mgr.cpp` | 信号处理核心逻辑 |
| `tests/ut/msprof/msprof/test/prof_acl_core_utest.cpp` | 对应单元测试 |

---

## 问题一：重复注册导致 `oldSigHandler` 状态污染

### 现象

每次调用 `ProfAclMgr::Init()` 都会重新注册 SIGINT 处理器，第二次注册后
`oldSigHandler` 被覆写为 `newSigHandler` 自身，原始默认行为记录永久丢失。

### 根因

```cpp
// 原始代码
static ProfSignalHandler oldSigHandler = nullptr;

static void RegisterSiganlHandler(ProfAclMgr* ptr) {
    if (oldSigHandler != NULL) return;   // ← guard 失效
    profAclMgrObjPtr = ptr;
    oldSigHandler = signal(SIGINT, newSigHandler);
}
```

`SIG_DFL == (void(*)(int))0 == NULL`。

系统默认 handler 为 `SIG_DFL` 时，`signal()` 返回值为 `SIG_DFL`（即 `0/nullptr`），
guard `oldSigHandler != NULL` 恒为 `false`，每次 `Init()` 都执行注册。

**第二次注册的连锁效应**：此时 SIGINT 的当前 handler 已是 `newSigHandler`，
`signal()` 返回 `newSigHandler` 自身，`oldSigHandler` 被覆写为 `newSigHandler`，
原始 `SIG_DFL` 记录永久丢失。

### 修复

引入独立布尔标志替代原 guard，并补充 mutex 保证多线程安全：

```cpp
static bool       g_sigHandlerRegistered = false;
static std::mutex g_sigHandlerMtx;

static void RegisterSiganlHandler(ProfAclMgr* ptr)
{
    std::lock_guard<std::mutex> lk(g_sigHandlerMtx);
    if (g_sigHandlerRegistered) {           // ← 用独立 flag 防重复
        MSPROF_LOGI("SIGINT handler already registered, skip");
        return;
    }
    profAclMgrObjPtr = ptr;
    oldSigHandler = signal(SIGINT, newSigHandler);
    g_sigHandlerRegistered = true;
}
```

---

## 问题二：进程收到 SIGINT 后不退出

### 现象

用户按下 Ctrl+C，`MsprofFinalizeHandle` 执行完毕后进程继续运行，不终止。

### 根因

```cpp
// 原始代码
static void newSigHandler(int signum) {
    if (profAclMgrObjPtr != NULL) {
        profAclMgrObjPtr->MsprofFinalizeHandle();
    }
    if (oldSigHandler && oldSigHandler != SIG_IGN && oldSigHandler != newSigHandler) {
        oldSigHandler(signum);   // SIG_DFL == NULL，走不到这里
    }
    // 函数返回，进程继续运行 ←
}
```

`if (oldSigHandler && ...)` 等价于 `if (oldSigHandler != nullptr && ...)`，
即 `oldSigHandler != SIG_DFL`。当没有自定义 handler 时，条件不成立，
`MsprofFinalizeHandle` 执行后函数直接返回，进程继续运行，违背 SIGINT 语义。

### 修复

显式判断 `SIG_DFL`，通过 `signal() + raise()` 恢复默认终止行为：

```cpp
static void newSigHandler(int signum) {
    ...
    if (oldSigHandler == SIG_DFL) {
        signal(signum, SIG_DFL);
        raise(signum);          // 进程按预期终止
    } else if (oldSigHandler != nullptr && oldSigHandler != SIG_IGN
               && oldSigHandler != newSigHandler) {
        oldSigHandler(signum);  // 调用链完整传递
    }
}
```

三种情况处理如下：

| `oldSigHandler` | 行为 |
|-----------------|------|
| `SIG_DFL` | 恢复默认 handler 并 `raise()`，进程以 SIGINT 终止 |
| `SIG_IGN` | 只做清理，不转发（原信号本来就被忽略） |
| 用户自定义 handler | 清理后调用原 handler，保持调用链完整 |

---

## 问题三：信号处理器中调用非 async-signal-safe 函数

### 现象

在高负载或锁竞争场景下，`newSigHandler` 触发后进程挂死（死锁）。

### 根因

POSIX 规定信号处理函数只能调用 **async-signal-safe** 函数（`write`、`signal`、`_exit` 等）。
原实现在 `newSigHandler` 中直接调用 `MsprofFinalizeHandle()`，该函数包含：

| 操作 | 风险 |
|------|------|
| `std::lock_guard<std::mutex> lk(mtx_)` | **死锁**：主线程持有 `mtx_` 时 SIGINT 到达 |
| `std::vector<uint32_t> devIds`（动态分配）| `malloc`/`free` 不可重入 |
| `MSPROF_LOGE`/`MSPROF_LOGI` 等日志调用 | 日志库内部通常含锁 |
| `ProfManager::instance()`、`UploaderMgr::instance()` 等单例访问 | 不可重入 |
| `HashData::instance()->SaveHashData()` | 文件 I/O，不可重入 |

**死锁场景示意**：

```
主线程                          信号处理器（SIGINT 到达）
  │
  ├─ lock(mtx_) ──────────────── 持有 mtx_
  │                               │
  │                               └─ MsprofFinalizeHandle()
  │                                    └─ lock(mtx_) ← 阻塞等待
  │                                         ↕ 死锁
  └─ 永远不会 unlock
```

### 修复

采用 **volatile 标志 + 专用轮询线程**（self-defer）模式：

#### 新增全局状态

```cpp
static volatile sig_atomic_t g_sigintReceived   = 0;   // 仅在信号处理器中写入
static volatile bool         g_sigWatcherQuit   = false;
static std::thread*          g_sigWatcherThread = nullptr;
```

#### 信号处理器简化为单行（async-signal-safe）

```cpp
static void newSigHandler(int signum)
{
    // sig_atomic_t 赋值：POSIX 保证 async-signal-safe
    g_sigintReceived = static_cast<sig_atomic_t>(signum);
}
```

#### 专用轮询线程承担所有实际工作

```cpp
static void SigintWatcherThread()
{
    while (g_sigintReceived == 0 && !g_sigWatcherQuit) {
        usleep(10000);  // 10ms 轮询
    }
    if (g_sigWatcherQuit) { return; }  // UnInit 触发的正常退出

    int signum = static_cast<int>(g_sigintReceived);
    if (profAclMgrObjPtr != NULL) {
        (void)profAclMgrObjPtr->MsprofFinalizeHandle();  // 普通上下文，无限制
    }
    // 信号链式转发
    if (oldSigHandler == SIG_DFL) {
        signal(signum, SIG_DFL);
        raise(signum);
    } else if (oldSigHandler != nullptr && oldSigHandler != SIG_IGN
               && oldSigHandler != newSigHandler) {
        oldSigHandler(signum);
    }
}
```

#### 注销函数配套 `UnInit()`

```cpp
static void UnregisterSigalHandler()
{
    std::lock_guard<std::mutex> lk(g_sigHandlerMtx);
    if (!g_sigHandlerRegistered) { return; }

    signal(SIGINT, oldSigHandler);   // 先还原旧处理器
    oldSigHandler = nullptr;
    g_sigWatcherQuit = true;         // 通知轮询线程退出
    if (g_sigWatcherThread != nullptr) {
        if (g_sigWatcherThread->joinable()) { g_sigWatcherThread->join(); }
        delete g_sigWatcherThread;
        g_sigWatcherThread = nullptr;
    }
    profAclMgrObjPtr       = NULL;
    g_sigHandlerRegistered = false;
    g_sigintReceived       = 0;
    g_sigWatcherQuit       = false;
}

// UnInit() 调用 UnregisterSigalHandler() 确保线程先退出再清数据
int32_t ProfAclMgr::UnInit()
{
    UnregisterSigalHandler();
    params_ = nullptr;
    devTasks_.clear();
    isReady_ = false;
    return PROFILING_SUCCESS;
}
```

#### 方案对比

| 对比项 | Self-pipe | 本方案（volatile 标志）|
|--------|-----------|----------------------|
| 通知机制 | `write(fd)`（async-safe） | `sig_atomic_t` 赋值（async-safe） |
| 响应延迟 | 即时 | ≤ 10ms |
| fd 管理 | 需要（`pipe`/`fcntl`/`close`）| 无 |
| 与项目现有风格一致性 | 无先例 | 与 `volatile bool` 模式一致 |
| 新增代码量 | ~70 行 | ~40 行 |

SIGINT 是用户交互事件，10ms 延迟完全可接受。

---

## 边界条件处理

| 场景 | 处理方式 |
|------|---------|
| finalize 运行中再次收到 SIGINT | `g_sigintReceived` 被覆写为新信号编号；`MsprofFinalizeHandle()` 开头的 `IsModeOff()` 检查提供幂等保护 |
| `UnInit()` 在 SIGINT 到达前调用 | `g_sigWatcherQuit = true` 使轮询循环退出，线程被 join 后清理完成 |
| `UnInit()` 与 SIGINT 竞争 | `UnregisterSigalHandler()` 先调用 `signal(SIGINT, oldSigHandler)` 替换处理器再设置 quit 标志，确保 `newSigHandler` 不再活跃 |
| `raise(signum)` 后进程终止 | `g_sigWatcherThread` 为堆分配指针，进程终止时不触发 `std::thread` 析构时的 `terminate()` |
| `pipe()` 创建失败（不适用本方案） | 本方案无此风险，无需处理 |

---

## 验证方案

### 单元测试

测试文件：`tests/ut/msprof/msprof/test/prof_acl_core_utest.cpp`

| 用例名 | 验证点 |
|--------|--------|
| `RegisterSignalHandlerTwice` | `Init()` 安装 newSigHandler；二次 `Init()` 不重复注册；`UnInit()` 还原旧处理器 |
| `SigintWatcherThreadCallsMsprofFinalize` | `raise(SIGINT)` 后 200ms 内调用链完整执行：`newSigHandler` → 轮询线程 → `MsprofFinalizeHandle()` → `oldSigHandler` |
| `UnregisterSigalHandlerRestoresOldHandler` | `UnInit()` 后 `signal()` 探测确认旧处理器已还原 |
| `SigintWatcherThreadExitsOnUnregister` | 无 SIGINT 时 `UnInit()` 正常返回，无死锁 |

#### 运行方式

```bash
bash tests/build_ut.sh --ut=msprof -j8
```

#### 典型输出（全部通过）

```
[  PASSED  ] MSPROF_ACL_CORE_UTEST.RegisterSignalHandlerTwice
[  PASSED  ] MSPROF_ACL_CORE_UTEST.SigintWatcherThreadCallsMsprofFinalize
[  PASSED  ] MSPROF_ACL_CORE_UTEST.UnregisterSigalHandlerRestoresOldHandler
[  PASSED  ] MSPROF_ACL_CORE_UTEST.SigintWatcherThreadExitsOnUnregister
```

### 集成验证（需 Ascend 设备）

```bash
# 1. 启动 profiling 任务
export ASCEND_GLOBAL_LOG_LEVEL=1
export SLOG_PRINT_TO_STDOUT=1
# 运行使用 msprof 的应用

# 2. 运行中按 Ctrl+C，观察以下日志序列：
#    SigintWatcherThread started
#    SigintWatcherThread: received signal 2, calling MsprofFinalizeHandle
#    [各设备落盘日志]
#    SigintWatcherThread exited
#    (进程以退出码 130 结束)

# 3. 确认数据文件已落盘
ls -la mindstudio_profiler_output/
```

### AddressSanitizer 验证

```bash
bash tests/build_ut.sh --ut=msprof --asan -j8
# 确认无 data-race、use-after-free 等 ASan 报告
```

---

## 修改文件清单

| 文件 | 变更内容 |
|------|---------|
| `src/dfx/msprof/collector/dvvp/msprof/engine/src/prof_acl_mgr.cpp` | 新增 `g_sigintReceived`、`g_sigWatcherQuit`、`g_sigWatcherThread`；新增 `SigintWatcherThread()`、`UnregisterSigalHandler()`；简化 `newSigHandler()`；`RegisterSiganlHandler()` 启动轮询线程；`UnInit()` 调用注销函数 |
| `tests/ut/msprof/msprof/test/prof_acl_core_utest.cpp` | 更新 `RegisterSignalHandlerTwice`；新增 3 个测试用例 |
| `docs/msprof/fix_sigint_handler.md` | 记录问题一、二的根因及修复（初始文档） |
| `docs/msprof/fix_sigint_signal_safety.md` | 本文档：完整修复过程记录 |
