---
name: runtime-commit-amend
description: 将当前工作区的所有修改追加到上一次 commit（git commit --amend），然后 force push 到远程分支。当用户请求 amend 提交、运行 /runtime-commit-amend、或希望将修改追加到上次提交并推送时触发。
---

# Runtime Commit Amend

将当前变更追加到上一次提交并推送到远程。

## 执行流程

### 1. 检查工作区状态

```bash
git status
git log --oneline -1
```

确认存在未暂存或已暂存的变更，并展示上一次 commit 信息。若工作区干净（无任何变更），提示用户无需操作并终止。

### 2. 暂存所有变更

```bash
git add -A
```

将所有修改（包括新增、删除、修改的文件）加入暂存区。

### 3. 追加到上一次提交

```bash
git commit --amend --no-edit
```

将暂存的变更追加到上一次 commit，保持原 commit message 不变。

### 4. 推送到远程

```bash
git push --force-with-lease
```

使用 `--force-with-lease` 安全地强制推送（防止覆盖他人提交）。若当前分支未设置上游，使用：

```bash
git push --force-with-lease -u origin $(git branch --show-current)
```

### 5. 确认结果

推送成功后，展示最终的 commit 信息：

```bash
git log --oneline -1
```

## 注意事项

- 禁止在 master/main 分支上执行 amend + force push，若检测到当前为 master/main 分支，立即终止并警告用户。
- 执行前向用户确认上一次 commit 信息和当前变更范围，获得用户同意后再执行。
- 若 push 失败，展示错误信息并提供排查建议。
