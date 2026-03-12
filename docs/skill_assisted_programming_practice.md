# 使用 Skill 辅助 Runtime 编程实践

> 以 `rtMemcpy2dAsync` 接口重构归一为例

## 1. 背景：为什么需要 Skill

### 1.1 问题现状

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

### 1.2 Skill 的价值

Claude Code 的 Skill（自定义斜杠命令）机制恰好解决了上述问题：

| 痛点 | Skill 如何解决 |
|---|---|
| 重复沟通 | 将完整的架构约束、步骤流程、验收标准固化为可复用的 prompt 模板 |
| 一致性 | 硬编码禁止项和验收清单，AI 每次执行都遵循同一标准 |
| 知识沉淀 | 每次重构的经验反馈可迭代更新到 skill 文件中 |
| 效率提升 | 一条命令启动完整重构流程，从分析到验收全链路自动化 |

---

## 2. Skill 的制作过程

### 2.1 文件位置与命名

Skill 文件存放在仓库的 `.claude/commands/` 目录下，以 `.md` 格式编写：

```
.claude/
└── commands/
    └── refactor-api-unify.md    # 对应 /refactor-api-unify 命令
```

文件名即命令名，使用时在 Claude Code 中输入 `/refactor-api-unify` 即可调用。

### 2.2 参数设计

Skill 支持通过 `$ARGUMENTS` 接收用户传入的参数：

```markdown
> 用法：`/refactor-api-unify <模块名> <接口列表，逗号分隔>`

任务是把 **$ARGUMENTS[0]** 模块中的以下接口分层结构...

目标接口列表（逗号分隔）：**$ARGUMENTS[1]**
```

- `$ARGUMENTS[0]`：模块名（如 `memory`）
- `$ARGUMENTS[1]`：接口列表，支持逗号分隔传入多个（如 `rtMemcpy2dAsync` 或 `rtMemcpy2dAsync,rtMemcpyReduceAsync`）

### 2.3 Skill 内容结构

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

### 2.4 关键设计要点

#### 2.4.1 以已落地代码为对齐模板

不用抽象规则描述目标架构，而是直接指向仓库中已存在的实现：

```markdown
参考对齐对象（已落地）：
- `rtMemcpyAsync`：`ApiImpl/ApiImplDavid -> MemcopyAsync -> memcpy_stars.cc / memcpy_starsv2.cc`
- `rtStreamSwitchEx`：`ApiImpl/ApiImplDavid -> CondStreamSwitchEx -> cond_stars.cc / cond_starsv2.cc`
```

AI 可以直接读取这些参考文件理解目标形态，比纯文字描述更精确。

#### 2.4.2 表格驱动的分析框架

步骤 1 要求 AI 先产出结构化的对比表格，再决定是否需要重构：

- **接口对比总表**：纵览重构前后的实现路径
- **接口声明对比表**：精确对比参数签名差异
- **重构必要性判定**：基于"是否经过 Context"自动筛选目标接口

这确保了 AI 不会盲目开始改代码，而是先分析再动手。

#### 2.4.3 修改即重验的闭环机制

步骤 8-12 形成验收循环，任何修改都必须重新跑完整验收链：

```
步骤 8（构建验收） -> 步骤 9（UT 适配） -> 步骤 10（LLT 验收）
-> 步骤 11（静态检查） -> 步骤 12（代码 Review）
```

循环终止条件：步骤 12 完成后无任何代码修改产生。这避免了"修了一个问题又引入另一个问题"的情况。

#### 2.4.4 明确的禁止项

列出 11 条不可触碰的红线，让 AI 在执行过程中有明确的自检标准：

```markdown
1. 新增或保留 ForStars / ForDavid 后缀函数名
2. ApiImpl / ApiImplDavid 继续通过 curCtx->Xxx 承载目标接口主逻辑
3. 同一目标库同时编译 *_stars.cc 和 *_starsv2.cc 中的同名实现
...
```

---

## 3. 如何使用 Skill

### 3.1 基本用法

在 Claude Code 中输入：

```
/refactor-api-unify memory rtMemcpy2dAsync
```

- 第一个参数 `memory`：模块名
- 第二个参数 `rtMemcpy2dAsync`：目标接口

Skill 会自动展开为完整的 prompt，AI 开始按 13 个步骤依次执行。

### 3.2 多接口批量重构

支持逗号分隔传入多个接口：

```
/refactor-api-unify memory rtMemcpy2dAsync,rtMemcpyReduceAsync
```

AI 会在步骤 1 中统一分析所有接口，在后续步骤中批量处理。

### 3.3 执行过程中的交互

Skill 启动后，AI 会：

1. 自动读取目标接口的所有相关代码
2. 产出分析表格供你 review
3. 逐步执行代码改造
4. 运行构建和测试验证
5. 产出完整的重构报告

你可以在任何步骤介入，提供反馈或调整方向。

---

## 4. 实践效果：rtMemcpy2dAsync 重构

### 4.1 重构概览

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

### 4.2 架构变化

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

### 4.3 关键变更文件

| 文件 | 变更说明 |
|---|---|
| `memcpy_stars.cc` | 新增 `Memcpy2DAsync` 全局函数（从 Context 迁移） |
| `api_impl.cc` | `curCtx->MemCopy2DAsync(...)` 改为 `Memcpy2DAsync(...)` |
| `api_impl_david.cc` | 删除 `MemCopy2DAsync` override |
| `api_impl_david.hpp` | 删除 `MemCopy2DAsync` override 声明 |
| `context.hpp` / `context.cc` | 删除 `MemCopy2DAsync` 成员函数 |

---

## 5. 经验总结与迭代建议

### 5.1 Skill 的优势

- **一键启动**：从分析到验收，一条命令驱动完整流程
- **质量一致**：禁止项和验收清单确保每次重构达到相同标准
- **知识复用**：历次重构经验持续沉淀到 skill 文件中
- **可审计**：每次执行都产出标准化的重构报告

### 5.2 Skill 的局限

- **复杂场景需人工介入**：当接口存在非典型的调用路径时，AI 可能需要人工指导
- **LLT 不稳定**：全量 UT 运行可能超时或 coredump，需要精准筛选用例（skill 中已内置应对策略）
- **Prompt 维护成本**：skill 文件需要随架构演进持续更新

### 5.3 迭代方向

1. **扩展模块覆盖**：当前 skill 已支持任意模块名和接口列表，可直接用于 stream、event 等模块的重构
2. **丰富参考范例**：每完成一次重构，将其报告加入 skill 的"已完成范例"部分，供后续参考
3. **细化异常处理**：根据实际遇到的边界情况，补充更多的判定规则和应对策略
