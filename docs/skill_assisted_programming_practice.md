# 使用 Skill 辅助 Runtime 编程实践

> 以 `rtMemcpy2dAsync` 接口重构归一为例 [CANN Runtime PR #635](https://gitcode.com/cann/runtime/pull/635 "null")

## 1. Skill 简介

### 1.1 什么是 Agent

Agent（智能体）是指具备**自主推理、规划和工具调用**能力的 AI 系统。与传统的"一问一答"式对话 AI 不同，Agent 构成了一个感知—思考—行动的闭环：

- **自主规划**：接收到目标后，自行将复杂任务分解为多个子步骤，决定执行顺序
- **工具调用**：能够操作外部工具和环境——读写文件、调用 API、执行命令、查询数据库等
- **闭环迭代**：观察每一步的执行结果，根据反馈动态调整策略，持续推进直到任务完成

Agent 的核心理念可以概括为 **"LLM + 工具 + 循环"**：大语言模型提供推理和决策能力，工具提供与外部世界交互的手段，循环机制使 Agent 能够在多轮交互中不断修正和推进。

业界典型的 Agent 产品包括：Claude Code（编程 Agent）、Cursor/Windsurf（IDE 集成 Agent）、Devin（软件工程 Agent）等。以 Claude Code 为例，你给它一个任务描述，它会自动分析代码、制定方案、修改文件、运行验证，而不是仅仅给出建议文本。

### 1.2 什么是 Skill

Skill（技能）是 Agent 生态中的一个重要概念，指的是**预定义的、可复用的任务模板**，用于指导 Agent 按照特定的流程和约束完成某一类任务。

从本质上看，Skill 解决的是 Agent 使用中的一个核心矛盾：Agent 的通用能力很强，但在特定领域任务中，用户每次都需要手动提供大量上下文（流程步骤、约束条件、验收标准等）才能让 Agent 精准执行。Skill 将这些领域知识固化为可复用的模板，实现 **"一次编写，反复使用"**。

不同 Agent 平台对 Skill 的实现形式各有不同，但核心思想一致：

| Agent 平台 | Skill 的实现形式 | 存放位置 |
|---|---|---|
| Claude Code | 自定义斜杠命令（Custom Slash Commands） | `.claude/commands/*.md` |
| Cursor | Rules / Notepads | `.cursor/rules/` |
| GitHub Copilot | Custom Instructions / Reusable Prompts | `.github/copilot-instructions.md` |

Skill 的共性特点：

- **可复用的 Prompt 模板**：将任务的角色定义、执行步骤、约束条件、验收标准等固化为文件，避免每次重复输入
- **支持参数化**：通过占位符接收用户传入的参数，实现同一流程适配不同目标
- **版本可控**：作为仓库中的文件，可以随代码一起版本管理、Code Review、持续迭代

以 Claude Code 为例，Skill 以 Markdown 文件形式存放在 `.claude/commands/` 目录下，文件名即命令名（如 `refactor-api-unify.md` 对应 `/refactor-api-unify` 命令），通过 `$ARGUMENTS` 占位符接收参数。

### 1.3 Skill 与 Agent 的关系

简单来说：**Agent 是执行引擎，Skill 是任务蓝图**。

| 概念 | 类比 | 作用 |
|---|---|---|
| Agent | 一位能力全面的工程师 | 具备读代码、改代码、跑构建、分析问题的通用能力 |
| Skill | 一份详细的操作 SOP | 告诉工程师做什么、怎么做、做到什么标准 |

二者是互补关系：

- **Agent 没有 Skill**：能力强但缺乏领域指引，用户每次都要从零描述任务上下文，效率低且一致性难保证
- **Skill 没有 Agent**：有完善的流程定义但无法自动执行，只是一份静态文档
- **Agent + Skill**：Agent 加载 Skill 中的完整知识，按照预定义流程自主执行，兼具通用能力和领域精度

---

## 2. 背景：为什么需要 Skill

### 2.1 问题现状

Runtime 仓库的接口归一重构是一项高度模式化但细节繁琐的工作。以"将接口从 Context 成员函数迁移到统一全局函数"为例，每个接口的重构都需要经过固定的 13 个步骤：

1. 现状分析（调用链梳理、接口对比）
2. 统一函数设计
3. 文件布局确认
4. 实现迁移
5. ApiImpl 层调用点改造
6. Context 清理
7. CMake 适配
8. 构建验收
9. UT 适配
10. LLT 验收
11. 静态检查
12. 代码 Review
13. 输出重构报告

每次重构都需要与 AI 反复沟通这些步骤、约束和验收标准，存在以下痛点：

- **重复沟通成本高**：每次都要向 AI 解释架构模板、调用链模式、禁止项等上下文
- **执行一致性难保证**：纯对话驱动容易遗漏步骤或放松约束
- **知识难以沉淀**：前一次重构积累的经验无法直接复用到下一次
- **上下文窗口压力大**：大段约束描述占用宝贵的 context 空间

### 2.2 Skill 的价值

Claude Code 的 Skill（自定义斜杠命令）机制恰好解决了上述问题：

| 痛点 | Skill 如何解决 |
|---|---|
| 重复沟通 | 将完整的架构约束、步骤流程、验收标准固化为可复用的 prompt 模板 |
| 一致性 | 硬编码禁止项和验收清单，AI 每次执行都遵循同一标准 |
| 知识沉淀 | 每次重构的经验反馈可迭代更新到 skill 文件中 |
| 效率提升 | 一条命令启动完整重构流程，从分析到验收全链路自动化 |

---

## 3. Skill 的制作过程

### 3.1 文件位置与命名

Skill 文件存放在仓库的 `.claude/commands/` 目录下，以 `.md` 格式编写：

```
.claude/
└── commands/
    └── refactor-api-unify.md    # 对应 /refactor-api-unify 命令
```

文件名即命令名，使用时在 Claude Code 中输入 `/refactor-api-unify` 即可调用。

### 3.2 参数设计

Skill 支持通过 `$ARGUMENTS` 接收用户传入的参数：

```markdown
> 用法：`/refactor-api-unify <模块名> <接口列表，逗号分隔>`

任务是把 **$ARGUMENTS[0]** 模块中的以下接口分层结构...

目标接口列表（逗号分隔）：**$ARGUMENTS[1]**
```

- `$ARGUMENTS[0]`：模块名（如 `memory`）
- `$ARGUMENTS[1]`：接口列表，支持逗号分隔传入多个（如 `rtMemcpy2dAsync` 或 `rtMemcpy2dAsync,rtMemcpyReduceAsync`）

### 3.3 Skill 内容结构

整个 skill 文件约 360 行，结构如下：

```
# 标题与用法说明
## Role              - 角色定义与任务描述
## 术语口径           - 统一术语（OBP/Stars/David 等）
## 调用链模板         - 硬约束：以 rtMemcpyAsync 为唯一对齐模板
## 执行步骤（共 13 步）
  ├── 步骤 1：现状分析（含 3 张分析表格模板）
  ├── 步骤 2-7：设计与实现
  ├── 步骤 8-12：验收循环（修改即重验）
  └── 步骤 13：输出重构报告
## 禁止项             - 11 条红线，出现即不达标
## 架构验收清单        - Definition of Done
## 代码格式化约束
## Copyright 约束
## 已完成的重构范例     - 供 AI 参考已有的重构案例
```

### 3.4 关键设计要点

#### 3.4.1 以已落地代码为对齐模板

不用抽象规则描述目标架构，而是直接指向仓库中已存在的实现：

```markdown
参考对齐对象（已落地）：
- `rtMemcpyAsync`：`ApiImpl/ApiImplDavid -> MemcopyAsync -> memcpy_stars.cc / memcpy_starsv2.cc`
- `rtStreamSwitchEx`：`ApiImpl/ApiImplDavid -> CondStreamSwitchEx -> cond_stars.cc / cond_starsv2.cc`
```

AI 可以直接读取这些参考文件理解目标形态，比纯文字描述更精确。

#### 3.4.2 表格驱动的分析框架

步骤 1 要求 AI 先产出结构化的对比表格，再决定是否需要重构：

- **接口对比总表**：纵览重构前后的实现路径
- **接口声明对比表**：精确对比参数签名差异
- **重构必要性判定**：基于"是否经过 Context"自动筛选目标接口

这确保了 AI 不会盲目开始改代码，而是先分析再动手。

#### 3.4.3 修改即重验的闭环机制

步骤 8-12 形成验收循环，任何修改都必须重新跑完整验收链：

```
步骤 8（构建验收） -> 步骤 9（UT 适配） -> 步骤 10（LLT 验收）
-> 步骤 11（静态检查） -> 步骤 12（代码 Review）
```

循环终止条件：步骤 12 完成后无任何代码修改产生。这避免了"修了一个问题又引入另一个问题"的情况。

#### 3.4.4 明确的禁止项

列出 11 条不可触碰的红线，让 AI 在执行过程中有明确的自检标准：

```markdown
1. 新增或保留 ForStars / ForDavid 后缀函数名
2. ApiImpl / ApiImplDavid 继续通过 curCtx->Xxx 承载目标接口主逻辑
3. 同一目标库同时编译 *_stars.cc 和 *_starsv2.cc 中的同名实现
...
```

---

## 4. 如何使用 Skill

### 4.1 基本用法

在 Claude Code 中输入：

```
/refactor-api-unify memory rtMemcpy2dAsync
```

- 第一个参数 `memory`：模块名
- 第二个参数 `rtMemcpy2dAsync`：目标接口

Skill 会自动展开为完整的 prompt，AI 开始按 13 个步骤依次执行。

### 4.2 多接口批量重构

支持逗号分隔传入多个接口：

```
/refactor-api-unify memory rtMemcpy2dAsync,rtMemcpyReduceAsync
```

AI 会在步骤 1 中统一分析所有接口，在后续步骤中批量处理。

### 4.3 执行过程中的交互

Skill 启动后，AI 会：

1. 自动读取目标接口的所有相关代码
2. 产出分析表格供你 review
3. 逐步执行代码改造
4. 运行构建和测试验证
5. 产出完整的重构报告

你可以在任何步骤介入，提供反馈或调整方向。

以本文的实践为例，完整的协作流程如下：

```
用户输入: /refactor-api-unify memory rtMemcpy2dAsync
         ↓
Skill 展开: 加载 .claude/commands/refactor-api-unify.md，
           填充参数，生成完整 Prompt
         ↓
Agent 执行: 按照 Prompt 中定义的 13 个步骤，
           调用工具自主完成重构任务
```
---
## 5. 实践效果：rtMemcpy2dAsync 重构

### 5.1 重构概览

使用 `/refactor-api-unify memory rtMemcpy2dAsync` 完成了以下工作：

| 维度 | 结果 |
|---|---|
| 涉及文件 | 9 个文件（源码 6 个 + UT 3 个） |
| Context 清理 | 删除 `Context::MemCopy2DAsync` 声明与实现 |
| 继承收敛 | 删除 `ApiImplDavid::MemCopy2DAsync` override，改为继承基类 |
| 平台隔离 | Stars 实现 `memcpy_stars.cc` / David 实现 `memcpy_starsv2.cc` |
| UT 适配 | 3 个测试文件从 Context 调用改为全局函数调用 |
| 构建验证 | v100/v200/v201 三个 so 构建通过，符号校验通过 |
| LLT 验证 | 相关用例全部通过 |

### 5.2 架构变化

**重构前**（调用链经过 Context）：

```
rtMemcpy2dAsync
  -> ApiImpl::MemCopy2DAsync
    -> curCtx->MemCopy2DAsync        // OBP: 经过 Context
      -> Context::MemCopy2DAsync
  -> ApiImplDavid::MemCopy2DAsync    // David: override
    -> Memcpy2DAsync (全局函数)
```

**重构后**（统一全局函数，Context 解耦）：

```
rtMemcpy2dAsync
  -> ApiImpl::MemCopy2DAsync         // David 继承基类，无需 override
    -> Memcpy2DAsync (全局函数)
      -> memcpy_stars.cc             // Stars 平台（CMake 选择）
      -> memcpy_starsv2.cc           // David 平台（CMake 选择）
```

### 5.3 关键变更文件

| 文件 | 变更说明 |
|---|---|
| `memcpy_stars.cc` | 新增 `Memcpy2DAsync` 全局函数（从 Context 迁移） |
| `api_impl.cc` | `curCtx->MemCopy2DAsync(...)` 改为 `Memcpy2DAsync(...)` |
| `api_impl_david.cc` | 删除 `MemCopy2DAsync` override |
| `api_impl_david.hpp` | 删除 `MemCopy2DAsync` override 声明 |
| `context.hpp` / `context.cc` | 删除 `MemCopy2DAsync` 成员函数 |

---

## 6. 经验总结与迭代建议

### 6.1 Skill 的优势

- **一键启动**：从分析到验收，一条命令驱动完整流程
- **质量一致**：禁止项和验收清单确保每次重构达到相同标准
- **知识复用**：历次重构经验持续沉淀到 skill 文件中
- **可审计**：每次执行都产出标准化的重构报告

### 6.2 Skill 的局限

- **复杂场景需人工介入**：当接口存在非典型的调用路径时，AI 可能需要人工指导
- **LLT 不稳定**：全量 UT 运行可能超时或 coredump，需要精准筛选用例（skill 中已内置应对策略）
- **Prompt 维护成本**：skill 文件需要随架构演进持续更新

### 6.3 迭代方向

1. **扩展模块覆盖**：当前 skill 已支持任意模块名和接口列表，可直接用于 stream、event 等模块的重构
2. **丰富参考范例**：每完成一次重构，将其报告加入 skill 的"已完成范例"部分，供后续参考
3. **细化异常处理**：根据实际遇到的边界情况，补充更多的判定规则和应对策略
