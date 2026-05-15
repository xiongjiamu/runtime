---
name: runtime-commit
description: 将当前工作区的所有修改提交到 git，根据变更内容自动生成 commit message，然后 push 到远程分支。当用户请求提交代码、运行 /runtime-commit、或希望将修改提交并推送时触发。
---

# Runtime Commit

将当前变更智能提交并推送到远程。

## 执行流程

### 1. 安全检查

```bash
git branch --show-current
```

若当前为 master/main 分支，立即终止并警告用户。

### 2. 检查工作区状态

```bash
git status
git diff --stat
git diff
```

确认存在变更。若工作区干净，提示用户无需操作并终止。

### 3. 分析变更内容并生成 commit message

根据 diff 内容分析变更类型，生成符合以下规范的 commit message：

**格式规范：**
- 首行：`<type>: <简要描述>`（中文描述，不超过 72 字符）
- 空行
- 正文：变更要点（可选，用于复杂变更）

**type 选择规则：**
- `feat` — 新功能
- `fix` — Bug 修复
- `refactor` — 重构（不改变外部行为）
- `perf` — 性能优化
- `test` — 测试相关
- `docs` — 文档变更
- `style` — 格式调整（不影响逻辑）
- `chore` — 构建/工具/依赖变更

**参考最近提交风格：**

```bash
git log --oneline -5
```

若仓库有明显的 commit message 风格（如使用【Feature】前缀），优先遵循仓库风格。

### 4. 暂存并提交

```bash
git add -A
git commit -m "<生成的commit message>"
```

### 5. 推送到远程

```bash
git push
```

若当前分支未设置上游：

```bash
git push -u origin $(git branch --show-current)
```

### 6. 确认结果

```bash
git log --oneline -1
```

展示提交结果。

## 注意事项

- 禁止在 master/main 分支上直接提交，检测到时立即终止。
- 提交前向用户展示生成的 commit message 和变更范围，获得确认后再执行。
- 不要提交可能包含敏感信息的文件（.env、credentials 等），发现时警告用户。
