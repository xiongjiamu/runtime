---
name: rafactor-api-unify-new
description: 对 CANN Runtime 接口做 harness-aware 的"调用链归一 + 平台实现物理隔离"重构。当用户要求重构接口、归一接口、统一接口调用链，或使用 $rafactor-api-unify-new 时触发；执行时复用当前仓库 PROJECT/WORKFLOW/.codex procedures、runtime-build、runtime-llt、runtime-hlt-run、runtime-review、runtime-commit、runtime-issue-requirement、runtime-pr-desc 等基础能力。
---

# Runtime 接口归一重构

把目标 Runtime 接口收敛到 `rtMemcpyAsync` 已落地的架构模式，同时接入当前仓库 Harness：会话恢复、定向 LLT evidence、HLT evidence、review evidence、docs/memory 同步和 commit gate。

用户参数格式：

```text
<模块名> <接口列表，逗号分隔>
```

示例：

```text
$rafactor-api-unify-new stream rtStreamCreate,rtStreamDestroy
```

## 执行原则

- 不要求用户额外手动跑 `/resume`；本 skill 开始时执行等价恢复步骤。
- 架构硬约束见 [references/architecture-contract.md](references/architecture-contract.md)。实施前读取它，遇到平台差异、Context 清理、CMake 或验收疑问时回到该文件。
- Harness 文件是流程事实来源：`PROJECT.md`、`WORKFLOW.md`、`.codex/COMMANDS.md`、`memory/`、`.codex/workflow_state.json`。
- 构建、LLT、HLT、review、docs/memory 同步、GitCode 提交、Issue 和 PR 描述优先复用仓库 procedure 或基础 skill；不要把这些流程重新复制进本 skill。
- HLT 只运行现成已部署包，使用 `$runtime-hlt-run`；不得在本 skill 中编包、解包或重新 build HLT。

## 0. Harness 恢复

在 Runtime 仓库根目录执行等价 `/resume` 步骤：

```bash
sed -n '1,220p' PROJECT.md
sed -n '1,260p' WORKFLOW.md
sed -n '1,220p' memory/MEMORY.md
sed -n '1,220p' memory/MEMORY_INDEX.md
sed -n '1,220p' dev_notes/session_state.md
sed -n '1,220p' dev_notes/captains_log.md
git status --short --branch
```

按 `memory/MEMORY_INDEX.md` 的 trigger 读取相关 T1 memory。若修改架构、hook、gate、state、memory sync 或 Runtime 架构事实，读取 `memory/architecture.md`。

## 1. 现状分析

读取目标接口涉及的 C API、`ApiImpl`、`ApiImplDavid`、`Context`、平台全局函数、CMake 和 UT/HLLT 路径，输出两张表：

当前仓库 Runtime core 目录速查：

- C API：`src/runtime/api/api_c.cc`，API 抽象：`src/runtime/api/api.hpp`。
- `ApiImpl`：`src/runtime/core/src/api_impl/api_impl.hpp`、`src/runtime/core/src/api_impl/api_impl.cc`。
- `ApiImplDavid`：`src/runtime/core/src/api_impl/api_impl_david.cc`，必要声明位于 `src/runtime/core/inc_c/api_impl_david.hpp`。
- `Context`：`src/runtime/core/inc/context/context.hpp`、`src/runtime/core/src/context/context.cc`。
- 统一 C 层声明：`src/runtime/core/inc_c/<module>_c.hpp`。
- 平台实现：`src/runtime/core/src/launch/<module>_stars.cc`、`<module>_starsv2.cc`、`<module>_common.cc`。
- Runtime CMake：`src/runtime/cmake/v200.cmake`、`tiny.cmake`、`cmodel.cmake`、`runtime.cmake`。
- `src/runtime/feature/` 只用于当前仍在 feature 子树的专项能力（如 aclgraph/xpu）；普通 Runtime core 接口不要新增到旧 `feature/inc_c` 或 `feature/src/launch` 路径。

接口对比总表：

| 序号 | 接口名称 | 重构前 OBP 实现 | 重构前 David 实现 | 重构后 OBP 实现 | 重构后 David 实现 | 重构前是否使用 Context | 实现是否一致 | 备注 | OBP 编入 `libruntime_v100.so` | David 编入 `libruntime_v200.so`/`libruntime_v201.so` |
|---|---|---|---|---|---|---|---|---|---|---|

接口声明对比表：

| 序号 | 接口名 | 重构前 OBP 接口声明（Context 级） | 重构前 David 接口声明（同级调用） | 重构后统一函数声明（完整参数） | 参数变化 |
|---|---|---|---|---|---|

重构必要性判定：

- 需要重构：重构前 OBP 主逻辑经过 `curCtx->Xxx` / `Context::Xxx`。
- 不需要重构：OBP 已直接调用统一全局函数且未经过 `Context`，保持现状。
- C API 若原本直接返回 `RT_ERROR_FEATURE_NOT_SUPPORT`，必须保持该 C API 行为；只重构其内部可执行路径。

不需要重构的接口从后续目标范围排除。

## 2. 实施改造

按 `architecture-contract.md` 执行：

1. 设计无 `ForStars` / `ForDavid` 后缀的统一函数名与参数并集签名。
2. 在 `src/runtime/core/inc_c/<module>_c.hpp` 声明统一函数。
3. 将平台实现落到 `src/runtime/core/src/launch/*_stars.cc`、`*_starsv2.cc`、`*_common.cc`，禁止同一目标库编入同名双实现。
4. `ApiImpl` 改为调用统一函数；`ApiImplDavid` 只在重构前已有且确有差异时保留 override。
5. 删除目标接口的 `Context` 成员声明和实现，不保留空壳或转调。
6. 更新 `src/runtime/cmake/v200.cmake`、`tiny.cmake`、`cmodel.cmake`、`runtime.cmake`（如存在）和 include 路径；统一声明目录应使用 `${RUNTIME_CORE_DIR}/inc_c`。
7. 适配 UT stub 与相关测试。

改动保持窄范围；不得回滚用户或其他 agent 的未授权改动。

## 3. 验收链

任何验收步骤发现问题并产生代码修改后，从构建开始重新执行本链路，直到 review 后无新增代码修改。

### 3.1 构建

使用 `$runtime-build` 或等价命令：

```bash
bash build.sh
```

随后做 link/nm 架构校验：

```bash
link_v100=$(find build -path "*/CMakeFiles/runtime_v100.dir/link.txt" -print -quit)
link_v200=$(find build -path "*/CMakeFiles/runtime_v200.dir/link.txt" -print -quit)
link_v201=$(find build -path "*/CMakeFiles/runtime_v201.dir/link.txt" -print -quit)
rg -n "<module>_common\.cc\.o|<module>_stars\.cc\.o" "$link_v100"
rg -n "<module>_common\.cc\.o|<module>_starsv2\.cc\.o" "$link_v200"
rg -n "<module>_common\.cc\.o|<module>_starsv2\.cc\.o" "$link_v201"

so_v100=$(find build -name "libruntime_v100.so" -print -quit)
so_v200=$(find build -name "libruntime_v200.so" -print -quit)
so_v201=$(find build -name "libruntime_v201.so" -print -quit)
nm --defined-only --demangle "$so_v100" | rg "cce::runtime::(<FuncA|FuncB>)\("
nm --defined-only --demangle "$so_v200" | rg "cce::runtime::(<FuncA|FuncB>)\("
nm --defined-only --demangle "$so_v201" | rg "cce::runtime::(<FuncA|FuncB>)\("
```

### 3.2 LLT

优先使用仓库 `/test-unit` procedure 或 `$runtime-llt`。日志必须保存到 `.codex/test_runs/` 并按 `WORKFLOW.md` 写入 `.codex/workflow_state.json`，让 commit gate 可核验。

筛选原则：

```bash
rg -n "(<rtXxx>|<UnifiedXxx>|<旧Context函数名>)" tests/ut/runtime/runtime/test/ --include="*.cc"
```

运行模板：

```bash
export ASAN_OPTIONS=handle_segv=0:detect_leaks=0
timeout 600s bash tests/build_ut.sh --ut runtime --target runtime_ut -- --gtest_filter='<filter>'
```

### 3.3 HLT

若目标接口有已部署 HLT 覆盖，调用 `$runtime-hlt-run`：

```text
$runtime-hlt-run 根据 <rtXxx 或 module_keyword> 筛选并运行相关 HLT 用例
```

或直接运行指定 testcase：

```text
$runtime-hlt-run RTS_STREAM_0001
```

HLT evidence 放在 `.codex/test_runs/hlt/`。HLT 不替代 LLT gate；它作为接口重构验收材料。

### 3.4 静态检查

```bash
rg "ForStars|ForDavid" src/runtime/core/src src/runtime/core/inc src/runtime/core/inc_c src/runtime/api
rg "curCtx->(<接口名1>|<接口名2>)" src/runtime/core/src/api_impl
rg -n "Context::(<接口名1>|<接口名2>)" src/runtime/core/inc/context/context.hpp src/runtime/core/src/context/context.cc
rg -n "rtError_t (<统一函数名1>|<统一函数名2>)\(" src/runtime/core/inc_c/<module>_c.hpp src/runtime/core/src/launch/<module>_*.cc
rg -n "<module>_(common|stars|starsv2)\.cc" src/runtime/cmake/v200.cmake src/runtime/cmake/tiny.cmake src/runtime/cmake/cmodel.cmake src/runtime/cmake/runtime.cmake
```

### 3.5 Review

先做本上下文 +1 self-review，再按 `WORKFLOW.md` 获取 +2 external review evidence。优先使用 `/review` procedure；也可调用 `$runtime-review` 做 Runtime 专项审查。

Review 至少覆盖：

- 调用链、参数透传、返回值传播、错误处理。
- `ApiImplDavid` override 保留/删除是否符合重构前继承关系。
- `*_common.cc`、`*_stars.cc`、`*_starsv2.cc` 是否无重复或错编。
- `Context` 清理、旧函数名清理、UT stub 签名适配。
- 非目标接口是否被意外修改。

## 4. 文档和 Memory

验收通过后输出 `docs/<module>_refactor_report.md`，包含：

1. 总体架构变化。
2. 最终接口对比总表。
3. 最终接口声明对比表。
4. 逐接口重构前后调用链和实现文件。
5. 补充变更。
6. 关键文件变更清单。
7. 构建、LLT、HLT、静态检查、review evidence 路径。

再执行等价 `/sync-docs`：

- 架构事实变化同步 `memory/architecture.md` 或 `design/architecture.md`。
- 测试策略变化同步 `test/TEST_PLAN.md`。
- 多轮踩坑同步 `memory/gotchas.md`。
- 当前状态变化同步 `memory/implementation_status.md` 和 `dev_notes/session_state.md`。
- 新增 memory topic 时同步 `memory/MEMORY_INDEX.md`。

最后执行 `/lint-memory` 或等价命令确保 memory integrity 通过。

## 5. GitCode 交付

在构建、LLT、必要 HLT、静态检查、review、docs/memory 和 memory integrity 全部通过后，执行交付闭环。

### 5.1 生成需求 Issue

使用 `$runtime-issue-requirement` 根据当前分支提交或即将提交的变更生成中文需求建议 Issue 正文：

```text
$runtime-issue-requirement
```

要求：

- 使用 skill 提供的 Issue 模板，保留模板字段和 `Backgroud` 拼写。
- 内容基于代码变更、提交历史、报告和测试 evidence，不编造部门、收益数据或未验证结论。
- 若用户已给出 GitCode Issue 编号或链接，读取并复用该 Issue；不要重复创建。
- 若当前环境安装了 GitCode issue 创建/读取 skill，按其流程创建或确认 Issue，并记录 Issue 编号/链接；否则在最终交付中输出可直接粘贴的 Issue 正文，等待用户创建。

### 5.2 提交并推送分支

使用 `$runtime-commit` 提交本次重构变更并 push 到 GitCode 远程分支：

```text
$runtime-commit
```

要求：

- 提交前确认不在 `master` / `main`。
- 提交范围必须只包含本次重构、报告、evidence、workflow state、必要 memory/docs 变更。
- 提交信息优先使用仓库既有风格；重构类改动通常使用 `refactor:`。
- 提交前让 native git gate 检查 staged content，确保 test evidence、review evidence、memory integrity 满足当前 harness 要求。
- 遵循 `$runtime-commit` 的确认规则；提交和 push 前展示 commit message 与变更范围。

### 5.3 生成并提交 PR 描述

使用 `$runtime-pr-desc` 生成中文 PR 描述：

```text
$runtime-pr-desc
```

要求：

- 按 PR 模板填写“描述、关联的 Issue、测试、文档更新、类型标签”。
- “关联的 Issue”填写 5.1 中的 GitCode Issue 编号或链接；若尚未创建，写待创建 Issue，并附上 5.1 生成的 Issue 正文。
- “测试”只写有 evidence 的命令和日志路径，例如构建、LLT、HLT、静态检查、review evidence。
- 若当前环境安装了 GitCode PR skill，按其流程创建 PR，并将 5.3 生成的 PR 描述作为正文；否则在最终交付中输出可直接粘贴到 GitCode PR 页面的描述。

### 5.4 触发 CI 编译

PR 创建或确认后，在 GitCode PR 下自动评论 `/compile` 触发 CI 流水线编译。

要求：

- 优先使用当前环境的 GitCode PR skill/API 能力提交 PR 普通评论；评论内容必须精确为：

```text
/compile
```

- 触发前确认已拿到 PR 编号或链接；没有 PR 时不得盲目评论。
- 若缺少 `GITCODE_API_TOKEN` 或 GitCode PR skill/API 不可用，停止自动触发并在最终交付摘要中明确写出未触发原因和需要用户手动评论 `/compile`。
- 评论成功后记录评论结果、PR 链接和触发时间；若 API 返回流水线或评论链接，也记录到最终交付摘要。
- `/compile` 触发的是远端 CI 编译，不替代本地 `bash build.sh`、LLT 或 HLT 验收。

### 5.5 最终交付摘要

最终回复必须包含：

- Git commit hash 与远程分支。
- GitCode Issue 链接或待创建 Issue 正文位置。
- GitCode PR 链接或可粘贴 PR 描述。
- `/compile` 评论是否已提交，以及 CI 流水线触发状态或未触发原因。
- 构建、LLT、HLT、review、memory integrity evidence 路径。

## Definition of Done

- 目标接口满足 `rtXxx -> apiInstance -> ApiImpl/ApiImplDavid -> 同名统一全局函数 -> 平台实现`。
- `ForStars` / `ForDavid` 命名、目标 `curCtx->Xxx` 调用、目标 `Context::Xxx` 声明/实现均已清理。
- OBP/David 一致逻辑收敛到 `*_common.cc`；差异逻辑物理隔离到平台文件。
- 统一函数签名覆盖 Stars + David 原始入参并集，单平台未使用参数显式 `UNUSED(xxx)`。
- `libruntime_v100.so`、`libruntime_v200.so`、`libruntime_v201.so` link/nm 校验通过。
- 构建、定向 LLT、必要 HLT、静态检查、review、memory integrity 均有 evidence。
- 变更报告已写入 `docs/<module>_refactor_report.md`。
- 已生成需求 Issue 模板正文并创建或准备关联 GitCode Issue。
- 已提交并 push 到 GitCode 远程分支。
- 已生成 PR 描述并创建或准备创建 GitCode PR，PR 描述关联对应 Issue。
- 已在 GitCode PR 评论 `/compile` 触发 CI 编译，或明确记录因 token/PR/API 不可用而需要用户手动触发。
