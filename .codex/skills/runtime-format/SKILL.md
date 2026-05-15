---
name: runtime-format
description: 对 Runtime 仓库代码执行增量格式化。仅格式化本次修改的代码行，使用仓库 .clang-format 配置，跳过重命名文件，禁止全文件格式化和行尾符号修改。当用户请求格式化代码、运行 /runtime-format 时触发。
---

# Runtime 代码增量格式化

对当前 git 工作区中已修改的 C/C++ 文件执行增量格式化。

## 约束规则

1. **使用仓库配置**：以 `clang-format -style=file` 执行，自动查找仓库根目录的 `.clang-format`
2. **仅格式化修改行**：只对本次修改涉及的代码行/代码块执行格式化，禁止全文件格式化
3. **跳过重命名文件**：通过 `git diff --cached --name-status` 或 `git diff --name-status` 检查，状态为 `Rxx` 的文件不得格式化
4. **零噪声**：禁止引入纯格式化变更（即不改变逻辑的空白/缩进调整），格式化后若 `git diff` 仅有空白变化则还原
5. **保持行尾符号**：严禁修改行尾符号（CRLF/LF），不得在格式化过程中转换换行符。文件原先使用什么行尾符，修改后必须保持一致。格式化完成后需通过 `git diff --check` 检查是否引入了行尾符变化，若有则还原
6. **Edit 工具禁止修改含混合行尾的文件**：对于包含混合行尾（如同时含 CRLF 和 LF）的文件，禁止使用 Edit 工具修改，因为 Edit 工具会统一行尾符导致差异。必须使用 `sed -i` 做行级删除/替换，或先 `git show HEAD~1:<file>` 恢复原始文件再用 `sed` 应用修改，以保留原始的混合行尾状态

## 执行流程

### 1. 获取修改文件列表

```bash
# 已暂存的文件
git diff --cached --name-only --diff-filter=ACM -- '*.cc' '*.h' '*.hpp' '*.cpp'

# 未暂存的文件
git diff --name-only --diff-filter=ACM -- '*.cc' '*.h' '*.hpp' '*.cpp'
```

### 2. 排除重命名文件

```bash
# 获取重命名文件列表并排除
git diff --cached --name-status | grep '^R' | awk '{print $3}'
git diff --name-status | grep '^R' | awk '{print $3}'
```

将上述重命名文件从待格式化列表中移除。

### 3. 获取修改行范围

对每个待格式化文件，通过 `git diff -U0` 提取修改行号范围：

```bash
git diff -U0 <file> | grep '^@@' | sed -E 's/.*\+([0-9]+)(,([0-9]+))?.*/\1:\3/'
```

将行号范围转换为 clang-format 的 `--lines=<start>:<end>` 参数。

### 4. 执行增量格式化

```bash
clang-format -style=file --lines=<start>:<end> -i <file>
```

对每个文件的每个修改行范围分别执行。

### 5. 验证结果

格式化完成后检查每个文件：
- 若 `git diff <file>` 仅包含空白/缩进变化且无逻辑变更，还原该文件（`git checkout -- <file>`）
- 若包含有意义的格式化修正，保留

### 6. 行尾符验证

对所有修改的文件，逐个比对修改前后的文件类型，确保行尾符未发生变化：

```bash
for file in $(git diff HEAD~1 --name-only --diff-filter=M); do
    [ -f "$file" ] || continue
    old_type=$(git show HEAD~1:"$file" | file - | sed 's|/dev/stdin: ||')
    new_type=$(file "$file" | sed "s|$file: ||")
    if [ "$old_type" != "$new_type" ]; then
        echo "DIFF: $file  OLD=$old_type  NEW=$new_type"
    fi
done
```

若发现行尾符变化：
- **混合行尾文件**（CRLF + LF）：从原始版本恢复（`git show HEAD~1:<file> > <file>`），然后用 `sed -i` 做行级修改
- **纯 CRLF/LF 文件**：检查是否因 Edit 工具导致转换，若是则从原始版本恢复后重新应用修改
- **ASCII 变 UTF-8**：检查是否引入了非 ASCII 字符（如中文注释），若有则改为英文

### 7. 未修改行格式变更排查

**关键原则**：clang-format 增量格式化可能会"波及"修改行附近的未修改代码，导致纯格式噪声。格式化完成后必须排查并还原这类无意义变更。

**排查方法：**

```bash
# 对比 origin/master，检查是否有非本次修改内容的行被格式化
git diff origin/master...HEAD -- '*.cc' '*.h' '*.hpp' | grep -E '^\+[^+]|^\-[^-]'
```

逐一检查所有 diff 行，如果删除行（`-`）和新增行（`+`）的内容完全相同（仅空格、缩进、换行位置不同），则属于纯格式噪声，必须还原。

**常见波及场景：**
- **花括号初始化列表重排**：如 `.rtsqVirtualAddr = {A, B, C, D}` 被 clang-format 重排为多行或单行格式。原始文件中这些行并未修改，但因相邻行被格式化而被波及
- **注释前空格变化**：如 `// comment` 前的空格数被调整
- **运算符周围空格**：如 `| TS_WITH_HBM ,` 尾部空格被删除
- **缩进对齐**：相邻行的缩进因格式化而被统一

**处理方法：**
- 对于混合行尾文件，使用 Python 二进制模式读写还原，避免行尾符被破坏
- 对于普通文件，可用 `sed -i` 精确还原受影响的行

### 8. cmake 文件行尾符专项检查

**重点关注**：仓库中的 cmake 文件（`*.cmake`、`CMakeLists.txt`）普遍存在 CRLF 与 LF 混合行尾的情况。格式化流程中虽然不会对 cmake 文件执行 clang-format，但若使用 Edit 工具修改了 cmake 文件（如增删编译源文件列表），Edit 工具会将混合行尾统一为单一行尾符，导致大量无意义的 diff。

**处理规则：**
- 对所有变更的 cmake 文件执行行尾符检查（同步骤 6）
- 若发现行尾符从 `CRLF, LF line terminators` 变为 `CRLF line terminators`（或反之），必须恢复原始文件并改用 `sed -i` 重新应用变更
- `sed -i` 插入新行时，若周围行为 CRLF 行尾，需在行末追加 `\r`（如 `sed -i '/pattern/a\    new line content\r'`）
- `sed` 的 `$` 无法匹配 CRLF 行尾中的 `\r`，模式匹配时需注意

```bash
# cmake 文件行尾符检查
for file in $(git diff HEAD~1 --name-only -- '*.cmake' '**/CMakeLists.txt'); do
    [ -f "$file" ] || continue
    old_type=$(git show HEAD~1:"$file" 2>/dev/null | file - | sed 's|/dev/stdin: ||')
    new_type=$(file "$file" | sed "s|$file: ||")
    if [ "$old_type" != "$new_type" ]; then
        echo "MISMATCH: $file  OLD=$old_type  NEW=$new_type"
    fi
done
```
