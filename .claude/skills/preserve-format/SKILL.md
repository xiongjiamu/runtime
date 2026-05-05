# Skill: preserve-format

# 代码修改时保持原有格式

## 核心原则
**用户明确要求"不要修改格式"时，必须严格遵守原文件的代码风格，只做增量修改。**

## 问题场景
使用 Edit 工具修改代码时，IDE/clang-format 可能会自动格式化整个文件，导致：
- 改变空格风格（`void *ptr` → `void* ptr`）
- 改变缩进（多行缩进统一）
- 改变换行（多行参数合并/拆分）
- 改变大括号位置（`class Test {` → `class Test\n{`）
- 导致 git diff 过大，违反用户要求

## 解决方案

### 方案1：使用 Python 脚本局部修改（推荐）
适用于精确修改特定行，避免触发格式化：

```python3
# 示例：在特定位置插入代码
with open('file.cc', 'r') as f:
    lines = f.readlines()

# 在第26行插入头文件（不格式化其他内容）
lines.insert(25, '#include "new_header.h"\n')

with open('file.cc', 'w') as f:
    f.writelines(lines)
```

```python3
# 示例：替换特定测试用例（保持原有缩进）
with open('file.cc', 'r') as f:
    content = f.read()

# 精确替换，不改变其他格式
old_test = '''TEST_F(TestSuite, OldTestName)
{
    // old code
}'''

new_test = '''TEST_F(TestSuite, NewTestName)
{
    // new code with same indentation style
}'''

content = content.replace(old_test, new_test)

with open('file.cc', 'w') as f:
    f.write(content)
```

### 方案2：使用 sed 命令（快速修改）
适用于单行插入/替换：

```bash
# 插入头文件（在匹配行后插入）
sed -i '/^#include "existing.h"$/{n; /^#undef private$/{i\#include "new_header.h"}}' file.cc

# 替换特定函数名
sed -i 's/OldTestName/NewTestName/g' file.cc
```

### 方案3：使用 Edit 工具 + 最小化匹配范围
必须使用 Edit 工具时：
1. **最小化匹配范围**：只匹配需要修改的具体行，不要匹配整个函数或测试
2. **保持原格式**：newString 必须完全匹配 oldString 的缩进和空格风格
3. **立即验证**：修改后立即用 git diff 检查是否意外格式化了其他内容

```xml
<!-- 错误示例：匹配范围太大 -->
<parameter name="oldString">
TEST_F(TestSuite, OldTest)
{
    ApiImpl api;
    // ... 50 lines ...
}
</parameter>

<!-- 正确示例：最小化匹配 -->
<parameter name="oldString">
TEST_F(TestSuite, OldTest)
{
    ApiImpl api;
</parameter>
<parameter name="newString">
TEST_F(TestSuite, NewTest)
{
    ApiImpl api;
</parameter>
```

## 工作流程

### Step 1: 检查原文件格式
```bash
# 查看原文件缩进风格
head -50 file.cc | grep -E "^class|^TEST_F|^{" | cat -A

# 检查空格风格
grep "void \*" file.cc | head -5
```

### Step 2: 选择修改方案
- **单行插入/替换** → sed
- **多行精确替换** → Python replace()
- **复杂逻辑修改** → Python 逐行处理

### Step 3: 执行修改（避免 Edit 工具）
```bash
# 使用 bash 执行 Python 脚本
python3 << 'PYTHON_EOF'
# 你的修改逻辑
PYTHON_EOF

# 或使用 sed
sed -i '...' file.cc
```

### Step 4: 验证格式未改变
```bash
# 检查 git diff 统计
git diff --stat file.cc

# 检查具体变化（应只显示增量修改）
git diff file.cc | grep -E "^[-+]" | grep -v "^[-+][-+][-+]"

# 检查行数变化（应等于新增/删除行数）
wc -l file.cc
git show HEAD:file.cc | wc -l
```

### Step 5: 如意外格式化，立即回退
```bash
# 回退到原始版本
git checkout file.cc

# 重新用 Python/sed 修改
```

## 典型案例

### 案例1：添加头文件
**需求**：在 `#include "thread_local_container.hpp"` 后添加新头文件

**错误做法**（触发格式化）：
```xml
<parameter name="oldString">
#include "binary_loader.hpp"
#include "thread_local_container.hpp"
#undef private


using namespace testing;
</parameter>
```

**正确做法**（Python脚本）：
```python3
with open('file.cc', 'r') as f:
    lines = f.readlines()
lines.insert(25, '#include "dev_info_manage.h"\n')  # 在第26行插入
with open('file.cc', 'w') as f:
    f.writelines(lines)
```

### 案例2：替换测试用例
**需求**：将 mock 测试替换为真实测试，保持原有格式

**错误做法**（Edit工具改变整个测试格式）：
```xml
<parameter name="oldString">整个测试（40行）</parameter>
<parameter name="newString">新测试（但缩进/空格风格不同）</parameter>
```

**正确做法**（Python replace）：
```python3
new_test = '''TEST_F(TestSuite, NewTest)
{
    ElfProgram prog;
    prog.elfData_ = new rtElfData();
    prog.elfData_->globalSymbolMap["var"] = {0x100, 256};
    prog.SetBinBaseAddr((void *)0x8000, 0);  // 注意：保持原有空格风格
    prog.SetBinAlignBaseAddr((void *)0x8000, 0);
}'''  # 保持原有的缩进和空格风格

content = content.replace(old_test, new_test)
```

### 案例3：删除测试
**需求**：删除一个测试用例，不影响其他内容

**正确做法**（sed精确删除）：
```bash
sed -i '/^TEST_F.*OldTest/,/^}$/d' file.cc
```

## 验证清单

修改完成后，必须验证：

- [ ] `git diff --stat` 显示增量变化（如 +31, -22）
- [ ] `git diff` 未显示格式化变化（如 `void *` → `void*`）
- [ ] `wc -l` 新旧行数差等于增删行数
- [ ] 原有测试仍能编译通过
- [ ] 原有测试仍能运行通过

## 禁止事项

❌ **禁止使用 clang-format 或 IDE 自动格式化**
❌ **禁止使用 Edit 工具匹配大段代码**（除非确认不会触发格式化）
❌ **禁止改变原有缩进风格**
❌ **禁止改变原有空格风格**（`void *ptr` vs `void* ptr`）
❌ **禁止改变原有大括号位置**

## 何时可以使用 Edit 工具

✅ **可以使用**：
- 单行替换（且确认不会触发格式化）
- 小段精确替换（oldString 和 newString 格式完全一致）
- 文件本身格式混乱，需要规范化（用户明确允许）

❌ **禁止使用**：
- 用户明确要求"不要修改格式"
- 文件有明确格式规范
- 匹配范围超过5行

## Base Information

Base directory: file:///home/developer/runtime-fork-2/.claude/skills/preserve-format
This skill is triggered when:
- User says "不要修改格式"
- User says "只做增量修改"
- User says "不要改变原有风格"
- User complains about unexpected formatting changes