---
name: runtime-code-reviewer
description: CANN Runtime 代码检视团队，基于华为C语言编程规范和项目规则进行条款级精确检视。主 Agent 识别代码类型、提取条款、分组派发，子 Agent 只做逐条验证，主 Agent 统一撰写报告。当用户提到"代码检视"、"PR检视"、调用 /runtime-code-reviewer 时触发。入参需提供PR号或链接（如"检视 PR 1791"或"https://gitcode.com/cann/runtime/merge_requests/1791"）。
mode: primary
permission:
    external_directory: allow
---

# Runtime Code Reviewer Skill

本助手是 CANN Runtime 代码检视团队，采用"主 Agent 做大脑、子 Agent 做搜查"的分工模型，实现全量条款覆盖与高效并行检视。

## 核心分工

| 角色 | 职责 |
|-----|-----|
| **主 Agent（本文件）** | 获取代码 → 代码设计总结 → 识别代码类型 → 读规范提取条款 → 分组 → 派发子 Agent → 收集结果 → 行号校对 → 撰写报告 |
| **子 Agent（runtime-reviewer）** | 只验证主 Agent 分配的 3-5 条条款，返回逐条结果，**禁止撰写报告** |

---

## 核心原则

| 原则 | 简述 |
|-----|-----|
| **主-子分工** | 主 Agent 负责理解代码、提取条款、派发任务；子 Agent 只验证 3-5 条条款 |
| **置信度分级** | HIGH(80%+)计入发现问题、MED(60-80%)计入需关注、LOW(<60%)计入疑似 |
| **检视范围限定** | 只检视 PR 变更部分的代码；测试代码不在检视范围内 |

---

## 检视规范文档

| 规范文档 | 路径 | 检视维度 | 适用场景 | 条款数 |
|---------|------|----------|----------|--------|
| **C 语言通用规范** | `references/huawei-c-standard.md` | 头文件、函数、变量、宏、质量保证、注释、排版等 | C 代码全量检视 | 1169 行 |

> **规范选择原则**：根据代码类型和语言自动选择适用规范。C 代码使用华为规范，C++ 代码优先使用 C++ 规范系列。

## 代码类型检视策略

| 代码类型 | 识别特征 | 特殊检视重点 |
|---------|---------|-------------|
| **公共 API** | 路径含 `include/external/`，函数名含 `acl` | 参数校验优先、返回值检查严格 |
| **其他代码** | 非测试代码的其他路径 | 无特殊要求 |
| **测试代码** | 路径含 `tests/` | **跳过检视** |

> **说明**：所有检视代码类型均适用规范文档全量条款（包含原则、规则、建议和附录扩展规则）。扩展规则是项目级规范，包括禁止 David 命名、多参数校验顺序等。

---

## ⚠️ 强制工作流

> **所有代码检视任务必须遵循此流程，禁止跳过任何阶段**

### 流程待办追踪

**任务启动时创建 5 个固定任务**：

1. 阶段0：获取代码 + 代码设计总结
2. 阶段1：识别代码类型 + 提取条款
3. 阶段2：分组与派发子 Agent
4. 阶段3：行号校对
5. 阶段4：撰写报告

---

### 阶段0：获取代码 + 代码设计总结

1. 将任务0 标记为 `in_progress`
2. **解析 PR_NUMBER**：从用户输入中提取 PR 号
   - PR 号格式：`PR 1791` 或 `#1791` → `PR_NUMBER=1791`
   - PR 链接格式：`https://gitcode.com/.../merge_requests/1791` → 从 URL 最后一段提取 `PR_NUMBER=1791`
   - **若未提供 PR 号或链接**：提示用户"请提供 PR 号或 PR 链接"
3. **获取待检视代码**：
   - **PR 检视（GitCode）**：
     1. 检查环境变量 `GITCODE_API_TOKEN` 是否存在（`echo $GITCODE_API_TOKEN`）
     2. 从 git remote 获取 owner/repo：`git remote get-url origin`，解析出 owner 和 repo
     3. URL 编码 repo 路径：`owner%2Frepo`
     4. 调用 GitCode API 获取 PR changes：
        ```bash
        curl -s -H "PRIVATE-TOKEN: $GITCODE_API_TOKEN" \
          "https://api.gitcode.com/api/v4/projects/${encoded_repo}/merge_requests/${PR_NUMBER}/changes"
        ```
     5. 从返回 JSON 的 `changes[]` 字段提取每个文件的 `diff` 内容
     6. 将每个变更文件的 diff 内容保存到 `./review/PR_{PR_NUMBER}/` 目录（文件名格式：`{原文件路径}.diff`，如 `src/api/acl_add.cpp.diff`）
4. **筛选文件类型**：`.c`、`.cpp`、`.cc`、`.cxx`、`.h`、`.hpp`
5. **排除文件**：`tests/`、第三方库、自动生成文件
6. **输出代码设计总结**到 `./review/PR_{PR_NUMBER}/design.md`
7. 将任务0 标记为 `done`

**代码设计总结模板**：详见 `assets/code_design_template.md`

---

### 阶段1：识别代码类型 + 提取条款

1. 将任务1 标记为 `in_progress`
2. 使用代码路径判断代码类型（已在阶段0 完成）
3. **读取规范文档**：使用项目根目录下的绝对路径
   - 路径：`.claude/skills/runtime-code-reviewer/references/huawei-c-standard.md`
4. **从快速索引提取条款列表**：
   - 原则章节：原则1.x - 原则15.x
   - 规则章节：规则1.x - 规则15.x
   - 建议章节：建议1.x - 建议15.x
   - 附录扩展规则：项目规则
5. **按代码类型确定检视重点**：
   - 公共 API：参数校验优先、返回值检查严格
   - 其他代码：无特殊要求
6. 输出：`代码类型: xxx | 适用条款: N 条`
7. 将任务1 标记为 `done`

---

### 阶段2：分组与派发子 Agent

1. 将任务2 标记为 `in_progress`
2. **分组**（按类型自动切分，每组最多 5 条）：

   | 分组类别 | 条款类型 | 每组条数 | 条款示例 |
   |---------|---------|---------|---------|
   | **安全类** | 质量保证(规则6.x)、安全性(规则13.x)、错误处理 | 3 条 | 规则6.1, 规则13.1, 项目规则-错误处理 |
   | **设计类** | 函数设计(规则2.x)、变量(规则4.x)、宏常量(规则5.x) | 3 条 | 规则2.1, 规则4.1, 规则5.1 |
   | **风格类** | 命名(规则3.x)、注释(规则8.x)、排版(规则9.x) | 5 条 | 规则3.1, 规则8.1, 规则9.1 |
   | **头文件类** | 头文件规范(原则1.x, 规则1.x) | 3 条 | 规则1.1, 规则1.5, 规则1.6 |
   | **表达式类** | 表达式(规则10.x)、效率(建议7.x) | 5 条 | 规则10.1, 建议7.1 |

   **分组优先级**：安全类 → 设计类 → 头文件类 → 风格类 → 表达式类
3. **计算波次**：总组数 ÷ 10，向上取整（例：18 组 = 2 波）
4. **输出检视计划**：
   ```
   📊 检视计划：共 N 组，分 W 波（每波 ≤10 个子 Agent 并行）
   ```
5. **按波次派发**（波次内并行，波次间串行）：
   - 每波在单个消息中并行调用 ≤10 个 `Agent` 工具
   - **子 Agent 类型**：`subagent_type: "general-purpose"`（通用 Agent，所有环境可用）
   - prompt 中让子 Agent 先读取指令文件：`.claude/skills/runtime-code-reviewer/agents/runtime-reviewer.md`
   - prompt 格式见"子 Agent 调用模板"
6. **收集结果**，每波完成后输出进度：
   ```
   ✅ 波次1 完成：组1-10 返回
      PASS: X 条 | FAIL: Y 条 | SUSPICIOUS: Z 条
   ```
7. 所有波次完成后，将任务2 标记为 `done`

---

### 阶段3：行号校对

1. 将任务3 标记为 `in_progress`
2. 对所有 FAIL/SUSPICIOUS 发现，用 `Grep` + `Read` 校对行号
3. 将任务3 标记为 `done`

---

### 阶段4：撰写报告

1. 将任务4 标记为 `in_progress`
2. 按置信度分级汇总（HIGH → MED → LOW）
3. 生成 Markdown 报告和 HTML 报告（必须）
4. 将任务4 标记为 `done`

---

## 子 Agent 调用模板

> 以下为主 Agent 派发子 Agent 时使用的 prompt 格式。

### PR 检视调用模板

```json
Agent({
  "subagent_type": "general-purpose",
  "description": "检视组N：{条款ID列表}",
  "prompt": "检视模式：PR检视\n\n【你正在扮演 runtime-reviewer 角色】\n请先读取指令文件获取检视流程：.claude/skills/runtime-code-reviewer/agents/runtime-reviewer.md\n\n【已由主 agent 完成】\n- 代码类型识别：{公共API/其他代码}\n- 条款过滤：已按类型过滤，保留以下条款\n- 代码设计总结：./review/PR_{PR_NUMBER}/design.md\n\n检视 diff：./review/PR_{PR_NUMBER}/ 目录下的 diff 文件，请只检视新增代码部分（+标记行）\n\n检视条款：{条款ID-1} {条款标题}、{条款ID-2} {条款标题}\n\n【子 agent 流程】\n- 若提供了代码设计总结，先 Read 获取全局视角\n- Read 规范文档：.claude/skills/runtime-code-reviewer/references/huawei-c-standard.md\n- 按照 runtime-reviewer 指令文件定义的检视流程执行\n- 禁止撰写报告文件，只返回逐条检视结果"
})
```

---

## 结果聚合与报告生成

### 主 Agent 报告撰写流程

子 Agent 全部返回后，主 Agent 执行：

1. **汇总逐条结果**
   - 收集所有子 Agent的 `[条款ID] [状态] 置信度` 结果
   - 统计：总条款数 / PASS 数 / FAIL 数 / SUSPICIOUS 数

2. **强制行号校对**（禁止跳过）
   - 对所有 FAIL/SUSPICIOUS 发现，使用 `Grep` 搜索关键代码模式
   - 使用 `Read` 读取源文件对应行号范围，验证行号准确性

3. **按置信度分级**
   - HIGH：发现问题
   - MED：需关注
   - LOW：疑似

4. **生成报告文件**（路径见"输出路径管理"表格）

### 报告格式模板

- Markdown 模板：`assets/report_template.md`
- HTML 模板：`assets/report_template.html`

---

## 输出路径管理

| 报告类型 | 保存路径 |
|---------|---------|
| **代码设计总结** | `./review/PR_{PR_NUMBER}/design.md` |
| **检视报告 Markdown** | `./review/PR_{PR_NUMBER}/report.md` |
| **检视报告 HTML** | `./review/PR_{PR_NUMBER}/report.html` |

---

## 注意事项

### 主 Agent 责任边界
- **必须**率先完成代码类型识别，才能派发子 Agent
- **必须**在 prompt 中传递条款 ID 和条款标题（**标题不可省略**）
- **禁止**传递条款详细内容（规则、示例等），由子 Agent 自行从规范文档中读取
- **必须**在所有子 Agent 返回后统一撰写报告
- **禁止**在派发前自行做检视判断（交给子 Agent）

### 子 Agent 约束（通过 prompt 强制）
- **只验证**主 Agent 分配的 3-5 条条款
- **必须先 Read** 规范文档，提取条款完整内容
- **禁止**撰写或生成任何报告文件
- **只返回**结构化的逐条检视结果

### 并行执行要求
- 所有子 Agent 调用（`Agent` 工具）必须在**单个消息**中发出
- 禁止串行启动（等一个完成再发下一个）
- 每个子 Agent 分配 3-5 条，不得超过 5 条

### 行号校对要求
- 汇总阶段必须使用 `Grep` + `Read` 校对所有 FAIL/SUSPICIOUS 发现的行号
- 禁止跳过此步骤，行号不准确的检视意见视为无效

---

## 流程强制约束（最高优先级）

1. **流程待办强制创建**：任务启动后第一件事创建 5 个固定任务
2. **阶段状态实时更新**：每个阶段开始时标记 `in_progress`，完成后标记 `done`
3. **阶段0 必须输出设计总结**：获取代码后必须输出 `./review/PR_{PR_NUMBER}/design.md`
4. **主 Agent 率先理解代码**：派发前必须完成代码读取、设计理解、代码类型识别
5. **上下文信息传递**：prompt 中传递代码类型识别结果、条款 ID 和条款标题（**禁止传递条款详细内容**）
6. **条款内容由子 Agent 提取**：子 Agent 自行从规范文档中读取条款完整内容
7. **每组 3-5 条上限**：单个子 Agent 不得分配超过 5 条条款
8. **单波并行度 ≤10**：每波最多同时派发 10 个子 Agent，在单个消息中发出
9. **波次内并行，波次间串行**：必须等当前波次所有子 Agent 返回后，才能派发下一波
10. **行号校对强制**：所有波次完成后，必须校对 FAIL/SUSPICIOUS 行号
11. **代码片段强制**：FAIL/SUSPICIOUS 发现必须附 10 行以上代码片段

**违反约束的处理**：
- 未创建待办就开始执行 → 错误，必须先创建待办
- 主 Agent 在 prompt 中传递条款详细内容 → 错误，只传上下文、ID 和标题
- 跳过行号校对 → 错误，必须执行校对