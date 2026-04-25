---
name: runtime-pr-desc
description: 根据 Runtime 仓库当前分支的 git 提交内容生成提交 PR 的中文描述。当用户请求生成 PR 描述、运行 /runtime-pr-desc、或提到 runtime-pr-desc 时触发；最终只返回生成好的 PR 描述正文。
---

# Runtime PR Description

根据当前分支相对目标基线的提交内容，生成可直接粘贴到 PR 页面的中文描述。

## 执行原则

- 只执行只读 git 命令，不修改工作区，不提交，不推送。
- 最终回复只包含 PR 描述正文，不添加寒暄、分析过程、命令输出摘要或额外说明。
- 使用中文，内容基于 git 提交、diff、文件路径和用户已提供的信息，不编造 Issue、测试结论或文档更新。
- 若提交内容中没有可确认的信息，对应位置写“无”或“提交内容未体现，需补充。”。

## 信息收集

优先读取当前仓库信息：

```bash
git branch --show-current
git status --short
git log --oneline --decorate -20
git branch -r
```

确定对比基线：

1. 若用户指定 base 分支或 commit，使用用户指定值。
2. 否则优先使用存在的 `origin/master`，其次 `origin/main`、`master`、`main`。
3. 若上述基线不存在，使用当前分支 upstream。
4. 若仍无法确定基线，只分析最近一次提交。

读取提交内容：

```bash
git merge-base HEAD <base>
git log --no-merges --format='%h %s%n%b' <merge-base>..HEAD
git diff --stat <merge-base>..HEAD
git diff --name-status <merge-base>..HEAD
```

必要时查看关键提交或关键文件的 diff：

```bash
git show --stat --summary --find-renames <commit>
git diff <merge-base>..HEAD -- <path>
```

若对比范围内没有提交，改用：

```bash
git show --stat --summary --find-renames HEAD
git show --format='%h %s%n%b' --no-patch HEAD
```

## 内容生成规则

### 描述

- 说明改动原因、核心方案和影响范围。
- 优先概括行为变化，不逐文件罗列机械修改。
- 对重构类改动，说明接口、调用链、平台隔离、依赖关系或维护性收益。
- 对修复类改动，说明问题现象、根因和修复方式。
- 对新增功能，说明能力边界和主要实现路径。

### 关联的 Issue

- 从提交标题、提交正文、分支名中提取 Issue 链接、`#数字`、`Issue #数字` 等信息。
- 未发现明确 Issue 时写“无”。

### 测试

- 只写有证据的测试：用户本轮明确提供的测试、已实际运行的命令、提交信息中明确记录的测试、或本次 diff 中新增/修改的测试用例。
- 如果只看到测试文件变更，可写“新增/更新了相关 LLT 用例”，不要声称已通过。
- 若没有测试证据，写“提交内容未体现测试信息，需补充。”。

### 文档更新

- 若变更包含 `README`、`docs/`、`.md`、接口说明、示例文档等，列出更新范围。
- 若没有文档类文件变化，写“无”。

### 类型标签

可多选，按证据勾选：

- Bug 修复：`fix`、错误处理、异常路径、崩溃、精度/功能问题修复。
- 新特性：`feat`、新增接口、新增能力、新增流程。
- 性能优化：`perf`、性能、耗时、内存、调度、并发优化。
- 文档更新：文档或注释说明为主要改动。
- 其他：重构、测试、构建、格式、代码清理、依赖调整等；勾选后在“其他，请描述：”后补充简短类型。

## 输出格式

严格使用以下模板，并填充内容。除类型标签说明注释外，不保留占位注释。

```markdown
## 描述
<详细描述改动，包括原因和方法。>

## 关联的Issue
<Issue 链接、编号，或“无”。>

## 测试
<已验证内容，或“提交内容未体现测试信息，需补充。”。>

## 文档更新
<文档更新说明，或“无”。>

## 类型标签
<!--  [x] 表示选中 -->
- [ ] Bug修复
- [ ] 新特性
- [ ] 性能优化
- [ ] 文档更新
- [ ] 其他，请描述：
```
