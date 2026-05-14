# ErrMsg宏预处理分析技能

## 描述

扫描 CANN Runtime 代码中的 ErrMsg 上报宏调用点，识别每个调用点的实际生效错误码，生成 Markdown 报告供后续分析使用。

**核心能力**：
- 识别54个 ErrMsg 上报宏
- 识别每个调用点的实际错误码（识别率 99.7%）
- 区分 preset（硬编码）、preset_mapping（映射）、input（传入）三种类型
- 输出宏维度和文件维度两种汇总视图

## 触发场景

- 用户请求分析 ErrMsg 宏体系
- 用户要求扫描错误上报宏调用点
- 用户说"ErrMsg宏分析"、"错误宏展开"、"宏调用点扫描"
- **其他 Skill 需要先扫描调用点作为输入**（如调用点合理性分析）

## 调用方式

### 命令行调用

```bash
# 扫描 src 目录（默认）
python3 .claude/skills/errmsg-macro-preprocessor/errmsg_macro_preprocessor.py --scan src

# 扫描多个目录
python3 .claude/skills/errmsg-macro-preprocessor/errmsg_macro_preprocessor.py \
    --scan src/runtime src/dfx

# 指定输出文件
python3 .claude/skills/errmsg-macro-preprocessor/errmsg_macro_preprocessor.py \
    --scan src --output custom_report.md
```

### Skill 内调用（供其他 Skill 使用）

其他 Skill 可通过以下方式调用本 Skill：

```python
# 在新 Skill 中调用
import subprocess
import json

def scan_errmsg_macros(scan_paths: list, output_path: str = "errmsg_macro_report.md") -> dict:
    """
    调用 errmsg-macro-preprocessor 进行扫描
    
    Args:
        scan_paths: 要扫描的目录/文件列表
        output_path: 输出报告路径
    
    Returns:
        {
            "total": int,      # 调用点总数
            "identified": int, # 识别出错误码的数量
            "rate": float,     # 识别率
            "report_path": str # 报告路径
        }
    """
    cmd = [
        "python3",
        ".claude/skills/errmsg-macro-preprocessor/errmsg_macro_preprocessor.py",
        "--scan", *scan_paths,
        "--output", output_path
    ]
    result = subprocess.run(cmd, capture_output=True, text=True)
    # 解析输出: "Report: xxx.md, Total: 4332, Identified: 4317"
    parts = result.stdout.strip().split(", ")
    return {
        "report_path": parts[0].split(": ")[1],
        "total": int(parts[1].split(": ")[1]),
        "identified": int(parts[2].split(": ")[1]),
        "rate": int(parts[2].split(": ")[1]) / int(parts[1].split(": ")[1])
    }
```

### Bash 工具调用

```bash
# 在 agent 任务中调用
python3 .claude/skills/errmsg-macro-preprocessor/errmsg_macro_preprocessor.py --scan src 2>&1
# 输出: Report: errmsg_macro_report.md, Total: 4332, Identified: 4317
```

## 输入参数

| 参数 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| --scan | list[str] | 必填 | 要扫描的目录或文件路径，支持多个 |
| --output | str | errmsg_macro_report.md | 输出 Markdown 报告路径 |

## 输出

### 终端输出

```
Report: errmsg_macro_report.md, Total: 4332, Identified: 4317
```

### Markdown 报告结构

```markdown
# ErrMsg宏分析报告

## 1. ErrMsg上报宏列表
| 宏名 | 是否预置错误码 | 内部/外部 |
|------|----------------|-----------|
| ...  | ...            | ...       |

## 2. 宏展开链详解
### 2.1 REPORT_INNER_ERR_MSG
- 展开链说明

## 3. 调用点列表（宏维度汇总）
### 3.1 REPORT_INNER_ERR_MSG (150次调用)
| 文件 | 行号 | 实际生效错误码 | 错误码来源 | 调用代码 |

## 4. 调用点列表（文件维度汇总）
### 4.1 src/runtime/api/api_c.cc (共200次ErrMsg上报)
| 行号 | 宏名 | 实际生效错误码 | 错误码来源 | 调用代码 |

## 5. 附录
- 内部错误码格式：xx9999
- 外部预定义错误码格式：Exxxxx
```

## 错误码识别类型

| 类型 | 说明 | 示例 |
|------|------|------|
| **preset** | 宏内部硬编码错误码，无需传入 | RT_LOG_OUTER_MSG_INVALID_PARAM → EE1003 |
| **preset_mapping** | 宏内部有映射规则，参数决定错误码 | RT_LOG_CALL_MSG(ERR_MODULE_GE) → EE9999 |
| **input** | 调用者传入错误码参数 | REPORT_INNER_ERR_MSG("EE1001") → EE1001 |

## 未识别情况（合理）

以下情况无法静态识别错误码：
- 动态变量：`errMsg.first`, `moduleType`, `error`
- 函数调用：`msg.GetErrCode()`, `GetTsErrModuleType(...)`
- 非错误码参数：`ERROR_FREE`, `errBuf`

这些标记为 `preset_mapping:unknown` 或 `input:missing`，需运行时分析或人工审查。

## 技术实现要点

1. **多行宏处理**：使用括号深度计算而非简单找 `)`，正确处理条件表达式
2. **宏定义排除**：排除含 `#define`、`##__VA_ARGS__`、行尾 `\` 的行
3. **错误码常量映射**：内置18个 RT_* 常量到错误码的映射
4. **54个宏元数据**：MACRO_INFO 字典包含每个宏的错误码类型和展开链

## 关键文件

| 文件 | 说明 |
|------|------|
| `errmsg_macro_preprocessor.py` | 主脚本（342行） |
| `DEVELOPMENT_SUMMARY.md` | 开发总结文档 |
| `src/dfx/error_manager/error_code.json` | 外部预定义错误码（384个） |
| `src/runtime/core/inc/base.hpp` | RT_LOG_* 宏定义 |
| `src/runtime/core/inc/common/error_message_manage.hpp` | 核心ErrMsg宏定义 |
| `include/dfx/base/err_msg.h` | REPORT_* 宏定义 |
| `src/runtime/api/api_c.h` | COND_RETURN_* 宏定义 |

## 典型用例

### 用例1：调用点合理性分析的前置步骤

```bash
# Step 1: 扫描调用点
python3 .claude/skills/errmsg-macro-preprocessor/errmsg_macro_preprocessor.py --scan src

# Step 2: 分析报告中的调用点
# 新 Skill 读取 errmsg_macro_report.md，检查：
# - 错误码是否符合业务场景
# - 内部错误是否用于正确场景
# - 外部错误是否使用预定义值
```

### 用例2：特定模块扫描

```bash
# 仅扫描 adump 模块
python3 .claude/skills/errmsg-macro-preprocessor/errmsg_macro_preprocessor.py \
    --scan src/dfx/adump --output adump_errmsg_report.md
```

## 从报告中提取错误码列表

扫描完成后，可用以下命令从报告中提取所有已识别的错误码（去重）：

### 命令1：提取所有错误码并统计出现次数

```bash
# 提取已识别错误码（排除 '-' 未识别项），统计出现次数，按次数降序
grep -E "^\| .+ \| .+ \| [EW][A-Z0-9][0-9]{4} \| (preset|preset_mapping|input)" errmsg_macro_report.md \
    | awk -F'|' '{print $4}' \
    | tr -d ' ' \
    | sort \
    | uniq -c \
    | sort -rn
```

输出示例：
```
   5490 EE9999
   1496 EE1004
    702 EE1003
    462 EE1001
    144 EL9999
     54 EE1006
     ...
```

### 命令2：仅输出错误码列表（无统计）

```bash
# 仅输出去重后的错误码列表
grep -E "^\| .+ \| .+ \| [EW][A-Z0-9][0-9]{4} \| (preset|preset_mapping|input)" errmsg_macro_report.md \
    | awk -F'|' '{print $4}' \
    | tr -d ' ' \
    | sort -u
```

输出示例：
```
E29999
E30003
E30004
...
EE9999
EI9999
EL9999
WE9999
```

### 命令3：区分内部错误码和外部错误码

```bash
# 内部错误码（xx9999格式）
grep -E "^\| .+ \| .+ \| [A-Z]{2}9999 \| (preset|preset_mapping|input)" errmsg_macro_report.md \
    | awk -F'|' '{print $4}' \
    | tr -d ' ' \
    | sort -u

# 外部预定义错误码（Exxxxx格式，排除xx9999）
grep -E "^\| .+ \| .+ \| [EW][A-Z0-9][0-9]{4} \| (preset|preset_mapping|input)" errmsg_macro_report.md \
    | awk -F'|' '{print $4}' \
    | tr -d ' ' \
    | grep -v "[A-Z]{2}9999" \
    | sort -u
```

### Python 脚本方式（供其他 Skill 调用）

```python
import re
from pathlib import Path

def extract_error_codes(report_path: str) -> dict:
    """
    从报告中提取所有已识别错误码
    
    Returns:
        {
            "all_codes": ["EE9999", "EE1001", ...],  # 去重后的错误码列表
            "internal_codes": ["EE9999", "EL9999", ...],  # 内部错误码
            "external_codes": ["EE1001", "EE1003", ...],  # 外部错误码
            "code_counts": {"EE9999": 5490, ...}  # 错误码出现次数
        }
    """
    content = Path(report_path).read_text()
    
    # 匹配表格行：| 文件 | 行号 | 错误码 | 来源 | ...
    pattern = r"^\| .+ \| .+ \| ([EW][A-Z0-9][0-9]{4}) \| (preset|preset_mapping|input)"
    matches = re.findall(pattern, content, re.MULTILINE)
    
    codes = [m[0] for m in matches]
    internal_pattern = re.compile(r"^[A-Z]{2}9999$")
    
    from collections import Counter
    code_counts = Counter(codes)
    
    all_codes = sorted(set(codes))
    internal_codes = sorted([c for c in all_codes if internal_pattern.match(c)])
    external_codes = sorted([c for c in all_codes if not internal_pattern.match(c)])
    
    return {
        "all_codes": all_codes,
        "internal_codes": internal_codes,
        "external_codes": external_codes,
        "code_counts": dict(code_counts.most_common())
    }

# 使用示例
result = extract_error_codes("errmsg_macro_report.md")
print(f"本次扫描共识别 {len(result['all_codes'])} 种错误码")
print(f"内部错误码: {result['internal_codes']}")
print(f"外部错误码: {result['external_codes']}")
```

### 输出结果示例

```
本次扫描共识别 34 种错误码

内部错误码: ['EE8888', 'EE9999', 'EK9999', 'EL9999', 'EZ9999', 'E29999', 'E39999', 'EI9999', 'WE9999']
外部错误码: ['E30003', 'E30004', 'E30005', 'E30006', 'E30007', 'E30008', 'E39005', 'E39006', 'E39007', 'E39009', 'EE1001', 'EE1002', 'EE1003', 'EE1004', 'EE1005', 'EE1006', 'EE1007', 'EE1011', 'EE1012', 'EE1013', 'EE1014', 'EE1015', 'EE1017', 'EE1018', 'EE2002', 'WE0001']

错误码使用频次:
  EE9999: 5490 次（内部错误，最常见）
  EE1004: 1496 次（参数空指针）
  EE1003: 702 次（参数无效）
  EE1001: 462 次（参数无效）
  ...
```

## 扩展建议

如需扩展此 Skill：
1. 新增 ErrMsg 宏：在 MACRO_INFO 字典添加配置
2. 新增错误码常量：在 ERROR_CODE_CONSTANTS 添加映射
3. 新增映射规则：在 RT_MODULE_TYPE_TO_ERR_MSG 或 RT_ERROR_CODE_TO_ERR_MSG 添加

## 相关 Skill

- **调用点合理性分析**（待开发）：读取本 Skill 输出，分析错误码使用是否合理
- **错误码一致性检查**（待开发）：检查同类型错误是否使用相同错误码