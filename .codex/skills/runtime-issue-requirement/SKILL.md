---
name: runtime-issue-requirement
description: 根据 Runtime 仓库提交历史、分支差异或用户指定 commit/range 生成中文需求建议 Issue。当用户请求生成需求 Issue、需求建议、从提交记录反推 issue，或运行 /runtime-issue-requirement、提到 runtime-issue-requirement 时触发；最终只返回指定 Issue 模板正文。
---

# Runtime Issue Requirement

根据 Runtime 仓库提交历史生成可直接粘贴到 Issue 页面的中文需求建议。

## 执行原则

- 只执行只读 git 命令，不修改工作区，不提交，不推送。
- 最终回复只包含 Issue 正文，不添加寒暄、分析过程、命令输出摘要或额外说明。
- 使用中文，内容必须基于提交标题、提交正文、diff、文件路径、分支名和用户已提供的信息。
- 不编造提出部门、团队、客户、收益数据、测试结论或未在提交中体现的业务背景。
- 若某个栏目无法从证据中确认，写“提交历史未体现，需补充。”。
- 保留模板中的 `Backgroud` 拼写，不改成 `Background`。

## 信息收集

优先读取当前仓库信息：

```bash
git branch --show-current
git status --short
git log --oneline --decorate -20
git branch -r
```

确定分析范围：

1. 若用户指定 commit、commit range、base 分支或目标分支，使用用户指定范围。
2. 否则优先使用存在的 `origin/master`，其次 `origin/main`、`master`、`main`。
3. 若上述基线不存在，使用当前分支 upstream。
4. 若仍无法确定基线，只分析最近一次提交。

读取提交与变更摘要：

```bash
git merge-base HEAD <base>
git log --no-merges --format='%h %an <%ae>%n%s%n%b' <merge-base>..HEAD
git diff --stat <merge-base>..HEAD
git diff --name-status <merge-base>..HEAD
```

必要时查看关键提交或关键文件 diff：

```bash
git show --stat --summary --find-renames <commit>
git diff <merge-base>..HEAD -- <path>
```

若对比范围内没有提交，改用：

```bash
git show --stat --summary --find-renames HEAD
git show --format='%h %an <%ae>%n%s%n%b' --no-patch HEAD
```

## 生成规则

### 标题

- 使用 `# [Requirement|需求建议]: <标题名>`。
- 标题概括需求目标或新增能力，避免写成机械的提交说明。
- 若提交主要是重构，标题描述重构带来的需求目标，例如接口统一、调用链归一、平台隔离或维护性提升。

### Backgroud（背景信息）

- 描述从提交历史中能确认的新需求是什么，以及它解决的问题。
- 优先说明用户侧或工程侧痛点，再说明提交中体现出的变更方向。
- 若只能确认代码做了什么，不能确认业务背景，明确写“提交历史显示...；具体业务背景需补充。”。

### Origin（信息来源）

- 只填写用户明确提供的部门/团队，或提交正文、分支名、Issue 链接中明确出现的部门/团队信息。
- 不要仅凭作者邮箱、文件路径或模块名推断提出方。
- 未发现明确来源时写“提交历史未体现，需补充。”。

### Benefit / Necessity（价值/作用）

- 基于变更内容描述价值、必要性和应用场景，例如提升接口一致性、降低维护成本、支持新能力、改善异常处理、减少平台耦合等。
- 可以从 diff 的行为变化做合理归纳，但不要编造量化收益。
- 若收益不明确，写可确认的工程价值，并补充“具体业务收益需补充。”。

### Design（设计方案）

- 概括总体设计思路，优先写调用链、模块边界、关键类/函数、数据流和兼容性处理。
- 对重构类提交，说明新旧路径如何收敛、平台实现如何隔离、公共接口如何保持兼容。
- 对新增功能，说明入口、核心流程、状态/配置、错误处理和测试覆盖线索。
- 可以使用简短伪代码，但不要粘贴大段 diff。

## 输出格式

严格使用以下模板，并填充内容。不要保留 HTML 注释。

```markdown
# [Requirement|需求建议]: 标题名
## Backgroud（背景信息）
<请描述新需求的功能是什么，解决了什么问题。>
## Origin（信息来源）
<请说明是哪个部门/团队提出的需求；无法确认时写“提交历史未体现，需补充。”。>
## Benefit / Necessity （价值/作用）
<请描述该需求的价值、应用场景等。>
## Design（设计方案）
<请描述/解释设计的总体思路，可以使用伪代码。>
```
