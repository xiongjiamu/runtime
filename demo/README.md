# fork_plog_demo — plog fork PID 复现 demo

本 demo 用于复现（以及验证修复）进程 `fork` 后 plog 日志出现两个 bug 的问题。

---

## 问题背景

### Bug 1 — 子进程日志文件名中包含父进程 PID

日志文件名格式为 `plog-<PID>_<timestamp>.log`。  
`PlogFileMgrInit()` 在主进程初始化时将 `getpid()` 硬编码进全局结构体 `g_plogFileList` 的 `aucFileHead` 字段（如 `"plog-12345_"`）。  
`fork()` 之后子进程通过 CoW 继承了这块内存，`aucFileHead` 仍是父进程 PID，子进程写出的日志文件因此也以父进程 PID 命名。

### Bug 2 — 父子进程写同一个文件

由于父子进程的 `aucFileHead` 完全相同，`PlogCreateNewFileName()` 为两个进程生成相同的文件名（前缀相同，时间戳生成在父进程写之后、子进程写之前时可能也相同），导致父子进程往同一个 `run/plog/plog-<PARENT_PID>_*.log` 文件追加内容，日志互相混淆。

### 根因

`PlogForkCallback()`（在子进程第一次写日志时由 `CheckPid()` 调用）只清空了 pingpong 缓冲区、重置了 flush 线程 ID，**没有**刷新 `aucFileHead` 和 `pid` 字段。

### 修复方案

`PlogForkCallback()` 末尾调用新增的 `PlogReinitFileList()`：

- 读取子进程的 `getpid()`
- 更新所有 `PlogFileList.pid` 和 `aucFileHead`（如 `"plog-<CHILD_PID>_"`）
- 重置 `currIndex`、`fileNum` 使子进程从新文件开始写

修复涉及文件：
- `src/dfx/log/liblog/slog/plog/plog_file_mgr.c` — 新增 `PlogReinitFileList()`
- `src/dfx/log/liblog/slog/plog/plog_file_mgr.h` — 声明
- `src/dfx/log/liblog/slog/plog/plog_host_log.c` — `PlogForkCallback()` 末尾调用

---

## demo 内容

| 文件 | 说明 |
|------|------|
| `fork_plog_bug_demo_standalone.c` | **独立** demo，直接模拟 plog 核心逻辑，无需完整项目 build 环境，可在 macOS/Linux 上直接编译运行 |
| `run_standalone.sh` | 一键编译并运行独立 demo |
| `fork_plog_demo.c` | 完整版 demo，使用公开 dlog API（`DlogRecord` / `DlogFlush`）触发真实 plog 路径 |
| `CMakeLists.txt`   | 将完整版 demo 编译为可执行文件，链接 `slog` 共享库 |
| `run_demo.sh`      | 完整版 demo 的构建 + 运行脚本 |

---

## 快速验证（推荐）

独立 demo 只依赖系统 C 编译器，无需任何额外依赖：

```bash
chmod +x demo/run_standalone.sh
./demo/run_standalone.sh
```

---

## 完整版构建（需要 CANN 环境）

### 1. 在 cmake build tree 内构建

临时在根目录 `CMakeLists.txt` 末尾（`add_subdirectory(src/dfx/log/liblog)` 之后）加一行：

```cmake
add_subdirectory(demo)
```

然后只构建 demo target：

```bash
cmake --build <build_dir> --target fork_plog_demo
```

### 2. 直接运行脚本

```bash
chmod +x demo/run_demo.sh
./demo/run_demo.sh <build_dir>      # build_dir 默认为 ./build
```

---

## 实际验证输出（已运行确认）

### 场景 1 — Bug 复现（`enable_fix=0`）

```
  [PlogFileMgrInit] pid=40322, aucFileHead="plog-40322_"

  Files in run/plog/
    plog-40322_*.log          ← 只有父进程 PID 的文件名

  Content per file
    plog-40322_*.log
      [PARENT pid=40322] lines: YES
      [CHILD  pid=40326] lines: YES    ← 父子进程混写同一文件

  [BUG CONFIRMED]  Child wrote into the parent's file.
```

### 场景 2 — 修复验证（`enable_fix=1`，调用 `PlogReinitFileList`）

```
  [PlogFileMgrInit]    pid=40322, aucFileHead="plog-40322_"
  [PlogReinitFileList] pid=40333, aucFileHead now="plog-40333_"  ← 子进程刷新

  Files in run/plog/
    plog-40322_*.log     ← 父进程 PID
    plog-40333_*.log     ← 子进程 PID（独立文件）

  Content per file
    plog-40322_*.log  →  ONLY [PARENT] lines
    plog-40333_*.log  →  ONLY [CHILD]  lines

  [PASS]  Fix works correctly.
```

---
