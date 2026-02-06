# AGENTS.md - CANN Runtime Project Context

## 1. 项目身份 (Project Identity)
**名称**: CANN Runtime (Compute Architecture for Neural Networks - Runtime)
**仓库地址**: https://gitcode.com/cann/runtime
**描述**: 本项目是昇腾 AI 软件栈（CANN）的核心组件，提供 Ascend NPU 的运行时环境、用户编程接口以及维测功能组件。它是连接上层应用/框架与底层硬件驱动的关键桥梁。

## 2. 核心能力与模块 (Core Capabilities & Modules)

### 2.1 Runtime 核心组件
负责 NPU 的运行时管理，核心逻辑位于 `src/runtime`。
- **设备管理**: NPU 设备的生命周期管理。
- **流 (Stream) 管理**: 任务执行流的调度与同步。
- **事件 (Event) 管理**: 跨流同步与任务依赖控制。
- **内存管理**: 设备侧内存的申请、释放与优化。
- **任务调度**: 算子下发与执行调度。

### 2.2 维测功能组件 (Diagnostics & Profiling)
负责性能分析与故障定位，核心逻辑位于 `src/dfx`。
- **性能调优 (msprof)**:
    - 采集 AI 任务在 SoC NPU IP 加速器上的关键性能指标。
    - 用于定位软硬件瓶颈，提升任务效率。
- **精度调试 (adump)**:
    - 提供单算子或整网模型的输入/输出数据 Dump。
    - 用于精度对齐（与标杆数据对比）及异常分析（AI Core Error）。
    - 记录 Workspace 和 Tiling 信息。
- **日志 (log)**:
    - 提供进程级日志打印与落盘功能。
    - `msnpureport`: 命令行工具，用于导出设备侧日志及查询设备状态。

## 3. 目录结构导航 (Directory Map)
Agent 在检索代码时应关注以下关键路径：

- **构建与脚本**:
    - `cmake/`: CMake 编译配置。
    - `scripts/`: 辅助构建脚本。
    - `build.sh`: **主编译入口**。
    - `install_deps.sh`: 依赖安装脚本。
- **源代码 (`src/`)**:
    - `src/acl/`: Ascend CL 对外 API 接口实现。
    - `src/runtime/`: Runtime 核心逻辑实现。
    - `src/dfx/`: 包含 `adump`, `log`, `msprof`, `trace` 等维测模块。
    - `src/mmpa/`: 多媒体处理适配层。
- **头文件 (`include/`)**:
    - `include/external/`: 对外暴露的公共头文件。
    - `include/driver/`: 驱动相关底层头文件。
- **测试 (`tests/`)**:
    - `tests/ut/`: 单元测试用例。
    - `tests/build_ut.sh`: **UT 编译入口**。

## 4. 开发与构建工作流 (Development & Build Workflow)

### 4.1 环境依赖 (Prerequisites)
在执行构建前，必须满足以下条件：
- **OS**: Linux (openEuler 等)
- **Toolchain**:
    - `gcc`: [7.3.0, 13]
    - `cmake`: >= 3.16.0
    - `python`: >= 3.7.0
- **CANN Toolkit**: 必须安装匹配版本的 `Ascend-cann-toolkit` 并配置环境变量 (`source set_env.sh`)。
- **依赖安装**: 运行 `bash install_deps.sh`。

### 4.2 源码编译 (Compilation)
**指令**:
```bash
export CMAKE_TLS_VERIFY=0
bash build.sh