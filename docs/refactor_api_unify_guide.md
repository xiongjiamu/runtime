# Runtime 接口归一重构操作指南

本文档详细说明如何使用 `/refactor-api-unify` Skill 完成接口归一重构的全流程。

---

## 1 背景

Runtime 的接口分层架构正在从"Context 承载主逻辑"迁移到"统一全局函数 + CMake 平台选择"模式。

**重构前**（以 `rtMemcpyAsync` 为例）：

OBP 和 David 的调用链不统一，OBP 主逻辑在 Context 成员函数中，David 则直接调用全局函数：

```
OBP 路径：
  rtMemcpyAsync -> ApiImpl::MemcpyAsync -> curCtx->MemcopyAsync -> Context::MemcopyAsync

David 路径：
  rtMemcpyAsync -> ApiImplDavid::MemcpyAsync -> MemcopyAsync（全局函数）
```

**重构后**：

OBP 和 David 共享统一的调用链模板，Context 不再承载主逻辑，由 CMake 选择平台实现文件：

```
OBP 路径：
  rtMemcpyAsync -> ApiImpl::MemcpyAsync -> MemcopyAsync（全局函数，memcpy_stars.cc）

David 路径：
  rtMemcpyAsync -> ApiImpl::MemcpyAsync（继承） -> MemcopyAsync（全局函数，memcpy_starsv2.cc）
```

目标调用链模板：

```
rtXxx(...)
  -> apiInstance->Xxx(...)
  -> ApiImpl::Xxx(...)  /  ApiImplDavid::Xxx(...)
  -> 统一全局函数（无平台后缀）
  -> 平台实现文件（*_stars.cc / *_starsv2.cc / *_common.cc，由 CMake 选择）
```

已落地的接口：`rtMemcpyAsync`、`rtStreamSwitchEx`（Cond&Label）、`rtCmoTaskLaunch`（CMO&Barrier）、`rtMemcpy2dAsync`。

---

## 2 重构前准备

### 2.1 明确重构的目标接口

你只需要确定**要重构哪些接口**，然后把接口名交给 Skill 即可。Skill 在步骤 1 中会自动分析每个接口的调用链，并判定是否真正需要重构（不满足条件的接口会被自动排除）。

确定目标接口的方式：

1. 根据任务分配，直接获取需要重构的接口名称
2. 通过以下命令快速查看当前还有哪些接口未完成归一：
   ```bash
   # 查看 ApiImpl 中还有哪些方法通过 curCtx 调用（即待重构的候选接口）
   grep -n "curCtx->" src/runtime/core/src/api_impl/api_impl.cc | grep -v "DefaultStream_\|Device_\|Context_"
   ```

### 2.2 确认分支与环境

cann/runtime 主仓不允许直接 push，需要通过个人 fork 仓库提交代码。以下假设个人 fork 仓库的 remote 名称为 `myfork`。

```bash
# 如果还未 fork，先在 GitCode 上 fork cann/runtime，然后添加 remote
git remote add myfork https://gitcode.com/<你的用户名>/runtime.git

# 从主仓 master 拉取最新代码并创建重构分支
git checkout master && git pull origin master
git checkout -b refactor/<模块名>_$(date +%Y%m%d)

# 确认构建环境可用
bash build.sh
```

---

## 3 执行重构

### 3.1 调用 Skill

在 Claude Code 中输入：

```
/refactor-api-unify <模块名> <接口列表>
```

**示例**：

```bash
# 单接口
/refactor-api-unify memory rtMemcpy2dAsync

# 多接口（逗号分隔，无空格）
/refactor-api-unify memory rtMemcpy2dAsync,rtMemsetAsync
```

参数说明：
- 第一个参数：模块名，用于确定头文件和平台文件的命名（如 `memcpy_c.hpp`、`memcpy_stars.cc`）
- 第二个参数：待重构的 C API 接口名，多个用逗号分隔

### 3.2 Skill 自动执行的 13 个步骤

| 步骤 | 内容 | 是否需要人工干预 |
|---|---|---|
| 1 | 现状分析，产出对比总表 | 建议 Review 分析结果是否准确 |
| 2 | 统一函数设计（命名 + 签名） | 可根据需要调整命名 |
| 3 | 文件布局（确认/新增平台文件） | 通常无需干预 |
| 4 | 实现迁移（Context -> 全局函数） | - |
| 5 | 调用点改造（ApiImpl 层） | - |
| 6 | Context 清理 | - |
| 7 | CMake 适配 | - |
| 8 | 构建验收 | **若失败需配合排查** |
| 9 | UT 适配 | - |
| 10 | LLT 验收 | **若失败需配合排查** |
| 11 | 静态检查 | - |
| 12 | 代码 Review + 冗余收敛 | 建议人工二次 Review |
| 13 | 输出重构报告 | - |

### 3.3 执行过程中的常见问题

**Q1：Claude Code 执行中出现 Not Responding 怎么办？**

Skill 执行过程中涉及构建、LLT 等耗时操作，Claude Code 可能出现无响应状态。此时直接回复 `继续` 即可，Claude Code 会从中断处继续执行后续步骤。

**Q2：Claude Code 弹出工具权限确认怎么办？**

执行过程中会涉及文件读写、命令执行等操作，Claude Code 可能弹出权限确认弹窗。确认操作内容合理后点击允许即可。如果频繁弹窗，可以在 Claude Code 设置中将常用工具（如 Read、Edit、Bash）设为自动允许。

**Q3：Skill 执行到一半发现分析结果有误怎么办？**

Skill 在步骤 1 会输出接口对比总表，**建议在此处暂停 Review**。如果发现调用链分析有误或接口遗漏，直接指出错误让 Claude Code 修正后再继续后续步骤。越早发现问题，返工成本越低。

**Q4：对话过长导致 Claude Code 上下文丢失怎么办？**

接口较多或重构过程中多次修复问题时，对话可能变得很长。如果发现 Claude Code 出现遗漏或重复操作，可以简要概括当前进度和剩余工作，让它重新对齐上下文。

---

## 4 重构后提交

重构报告（`docs/` 下的 `*_refactor_report.md`）**不需要提交**到代码仓库，仅作为本地参考和 Review 材料。其他所有修改文件都需要提交。

```bash
# 查看变更文件
git status

# 排除 docs 目录下的重构报告，添加其他所有修改
git add src/ tests/

# 提交（遵循仓库 commit message 规范）
git commit -m "[refactor] <模块名>接口归一：<简要描述>

将<接口名>的OBP路径从Context成员函数迁出到统一全局函数，
与David侧对齐，实现调用链归一化。"

# 推送到个人 fork 仓库
git push -u myfork HEAD
```

---

## 5 HLT 验证（人工上板）

Skill 自动完成的验证范围：编译构建（步骤 8）+ 单元测试 LLT（步骤 10）。

**HLT（High Level Test）目前未开源**，需要手动出包并上板验证。这是重构合入前的必须环节。

### 5.1 出包

```bash
# 构建完成后，run 包位于：
ls build/cann-npu-runtime_*.run
```

### 5.2 验证平台

需要在 **A2 或 A3** 和 **A5** 上分别验证，覆盖 v100 和 v200 两条路径：

| 平台 | 对应 so | 说明 | 是否必须 |
|---|---|---|---|
| **A2 / A3** | `libruntime_v100.so` | 验证 OBP (Stars) 路径 | 二选一 |
| **A5** | `libruntime_v200.so` | 验证 David 路径 | 必须 |

即最少需要验证 **两个平台**：A2/A3 中任选一个（覆盖 v100）+ A5（覆盖 v200）。

### 5.3 HLT 用例筛选

HLT 用例需要从 HLT 仓库中筛选出调用了本次重构接口的用例。方法是在 HLT 用例目录中文本搜索目标接口的 C API 名称：

```bash
# 进入 HLT 用例目录（以实际路径为准）
cd <hlt_repo>/tests/

# 搜索调用了目标接口的用例文件
grep -rn "rtMemcpy2dAsync" --include="*.cc" --include="*.cpp" --include="*.py"

# 多接口批量搜索
grep -rn "rtMemcpy2dAsync\|rtMemcpyReduceAsync" --include="*.cc" --include="*.cpp" --include="*.py"
```

从搜索结果中提取涉及的用例名称，作为上板验证的执行范围。如果某个接口未搜索到直接调用的 HLT 用例，可以选择包含该接口上层功能（如 2D memcpy 相关的算子用例）的用例进行间接覆盖。

### 5.4 验证要点

1. **功能**：使用涉及目标接口的算子或模型，确认端到端执行无报错，输出结果正确
2. **性能**：确认无性能劣化（重构仅调整调用链路径，不改变实际执行逻辑，理论上不会影响性能）

### 5.5 HLT 验证记录

建议记录以下信息用于 MR Review：

```
HLT 验证结果：
- A2/A3 (v100)：PASS / FAIL + 简要说明（标注实际使用的平台）
- A5 (v200)：PASS / FAIL + 简要说明
验证用例：<HLT 用例名称>
```

---

## 6 在 GitCode 上提交 PR（MR）

代码推送到个人 fork 仓库后，需要在 GitCode 网站上创建 Merge Request 向主仓合入。

### 6.1 创建 MR

1. 打开浏览器，进入你的个人 fork 仓库页面：`https://gitcode.com/<你的用户名>/runtime`
2. push 后页面顶部通常会出现"创建合并请求"的提示条，点击即可；如未出现，手动操作：
   - 点击左侧菜单 **合并请求** -> **新建合并请求**
   - 源分支选择你的重构分支（如 `refactor/memory_20260331`）
   - 目标分支选择主仓的 `master` 分支（`cann/runtime : master`）
3. 点击 **比较分支后继续**

### 6.2 填写 MR 信息

- **标题**：`[refactor] <模块名>接口归一：<简要描述>`
- **描述**：建议包含以下内容：

```markdown
## 变更说明
将 <接口名> 的 OBP 路径从 Context 成员函数迁出到统一全局函数，与 David 侧对齐，实现调用链归一化。

## 变更文件
- src/runtime/core/src/launch/memcpy_stars.cc — 新增 Stars 平台全局函数
- src/runtime/core/src/api_impl/api_impl.cc — ApiImpl 改为调用全局函数
- ...（列出关键变更文件）

## 测试验证
- LLT：xx 个相关用例全部 PASSED
- HLT：
  - A2/A3 (v100)：PASS（标注实际平台）
  - A5 (v200)：PASS
  - 验证用例：<使用的模型或算子名称>
```

### 6.3 指定审查人并提交

1. 在 **审查者** 栏指定模块负责人或团队成员进行 Code Review
2. 确认信息无误后，点击 **创建合并请求**
3. 等待 CI 门禁通过和审查人批准后合入

---

## 7 完整流程总结

> 注：第 6 步（提 MR）可以在 HLT 验证前或验证后进行，但 MR 合入前必须完成 HLT 验证并在 MR 描述中补充验证结果。

```
┌─────────────────────────────────────────────────┐
│  准备阶段                                        │
│  1. 确认目标接口（grep Context 调用链）            │
│  2. 创建重构分支                                  │
│  3. 确认构建环境可用                               │
└──────────────────────┬──────────────────────────┘
                       ▼
┌─────────────────────────────────────────────────┐
│  执行阶段                                        │
│  /refactor-api-unify <模块名> <接口列表>          │
│  Skill 自动执行 13 个步骤                         │
│  （构建 + LLT 验证 + 静态检查 + Code Review）     │
└──────────────────────┬──────────────────────────┘
                       ▼
┌─────────────────────────────────────────────────┐
│  提交阶段                                        │
│  1. 人工二次 Review 变更                          │
│  2. git add （排除 docs/ 下的重构报告）            │
│  3. git commit + git push myfork                 │
└──────────────────────┬──────────────────────────┘
                       ▼
┌─────────────────────────────────────────────────┐
│  HLT 验证阶段                                    │
│  1. 出包                                         │
│  2. 在 A2/A3（二选一）+ A5 上板验证                │
│  3. 记录验证结果                                  │
└──────────────────────┬──────────────────────────┘
                       ▼
┌─────────────────────────────────────────────────┐
│  提交 MR                                        │
│  在 GitCode 上从 myfork 向主仓创建 MR            │
│  附上 HLT 验证记录，指定审查人，等待合入          │
└─────────────────────────────────────────────────┘
```

---

## 8 已完成的重构记录

| 模块 | 接口 | 分支 | 状态 |
|---|---|---|---|
| Cond & Label | rtStreamSwitchEx 等 | - | 已合入 |
| CMO & Barrier | rtCmoTaskLaunch 等 | - | 已合入 |

如有疑问，可联系模块负责人或查阅已完成重构的 commit 记录作为参考。
