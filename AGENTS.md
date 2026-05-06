# AGENTS.md

<!-- memory-mode: REPO-ONLY -->

本文件为 agent 在此代码仓库中工作时提供指导。

## 项目概述

Runtime 是华为 CANN (Compute Architecture for Neural Networks) 的运行时组件，提供 Ascend NPU 运行时用户编程接口和运行时核心实现。

主要功能：
- **Runtime 组件**：设备管理、流管理、Event 管理、内存管理、任务调度等
- **维测功能组件**：
  - 性能调优（msprof）：采集和分析 AI 任务性能指标
  - 精度调试（adump）：Dump 算子/模型输入输出数据
  - 日志（log）：记录进程执行信息，支持故障诊断

## 构建命令

### 基础构建
```bash
# 构建运行时组件
bash build.sh

# 查看构建选项
bash build.sh --help
```

### 安装依赖
```bash
# 安装第三方依赖
bash install_deps.sh

# 下载第三方库（仅在本地网络不通时使用，网络通畅时不需要）
python3 download_3rd_party.py
```

## 目录结构

| 目录 | 用途 |
|------|------|
| `include/` | 对外发布的头文件 |
| `src/` | 源代码 |
| `src/acl/` | ACL 对外 API |
| `src/dfx/` | 维测功能模块 |
| `src/dfx/adump/` | 精度调试模块 |
| `src/dfx/msprof/` | 性能调优模块 |
| `src/dfx/log/` | 日志模块 |
| `src/runtime/` | Runtime 核心模块 |
| `tests/` | 单元测试 |
| `example/` | 样例代码 |
| `cmake/` | 构建配置 |

## 开发规范

### gitcode pr/issue 操作
@.claude/skills/default-skills/SKILL.md

### 代码风格
- 遵循 Google 开源代码规范
- 使用 .clang-format 格式化代码

## 短语
使用中文

## Codex Dev Harness

本仓已展开 Codex 原生 harness。已有 Runtime 仓指导继续有效；本节补充跨会话记忆、工作流、验证和提交门禁。

### 冷启动读取顺序

1. 先读 `PROJECT.md` 获取项目事实和路径分类。
2. 再读 `WORKFLOW.md` 获取完整实现周期。
3. 再读 `memory/MEMORY.md` 和 `memory/MEMORY_INDEX.md`，只加载与当前任务匹配的记忆文件。
4. 需要执行流程时，先查 `.codex/COMMANDS.md`，不要凭目录猜测可用命令。

### STOP Gates

| 触发 | 动作 | Gate |
|------|------|------|
| 不熟悉的 Runtime 子系统 | 先读文档、测试、记忆和现有模式 | `.codex/gates/proactive-review.md` |
| 修复没有奏效或行为不确定 | 停止猜测，重新收集证据 | `.codex/gates/research.md` |
| 修改测试或运行非单元验证 | 需要隔离测试审计或记录限制 | `.codex/gates/test-audit.md` |
| 新增外部库、ABI、弱类型集成 | 先检查接口和契约 | `.codex/gates/integration.md` |
| `git commit` | 通过 `/commit` 和 native git gate | `.codex/gates/commit.md` |

### 工作流

- 默认周期为 `full`：SPEC-READ -> TEST-READ -> MEMORY-LOOKUP -> FACT-CHECK -> SPEC-CORRECT -> DESIGN -> TEST-WRITE -> IMPLEMENT -> TEST-RUN -> REVIEW -> SPEC-UPDATE -> KNOWLEDGE-CAPTURE。
- 每次代码、文档、测试或 harness 变更后，运行相关 `/test-unit` 流程并记录证据。
- 功能完成或提交前运行 `/review <scope>`，需要自检和外部/隔离检视两层证据。
- 提交前使用 `/commit`，本地 gate 位于 `.codex/git-hooks/`，当前 `core.hooksPath` 指向该目录。
- 不使用 `--no-verify`、重写 hooks、删除 hooks 或临时改 `core.hooksPath` 绕过门禁。

### 记忆规则

- 本仓为 REPO-ONLY memory：`memory/` 是唯一权威记忆源。
- 复用性 bug 模式写入 `memory/gotchas.md`。
- 方法论经验写入 `memory/lessons_learned.md`。
- 新增长期记忆文件或新主题时，同步更新 `memory/MEMORY_INDEX.md`。
- 用户要求读取长期有效的文档、参考实现或规格时，除非只是临时日志/生成物/草稿，都要把检索线索加入 `memory/MEMORY_INDEX.md`。
- 回答“当前项目规则/流程/约束是什么”时，要说明使用的 memory/index 路径以及主要源码或文档依据；只给结论不可审计。
- 不在 repo memory 中保存 token、凭据、私有个人信息或本地机器秘密。

### 原生命令

| 触发 | 使用 |
|------|------|
| 会话开始或压缩恢复 | `/resume` |
| 用户要求暂停/恢复工作流门禁 | `/workflow` |
| 代码或文档修改后 | `/test-unit` |
| 功能完成或提交前 | `/review <scope>` |
| 提交前 | `/commit` |
| harness 或 memory 需要整理 | `/optimize-harness quick` |
