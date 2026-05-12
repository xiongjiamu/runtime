# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

> 重要：开始任何工作之前，请先阅读仓根 [AGENTS.md](../AGENTS.md)。本文件只补充 AGENTS.md 未覆盖、且 Claude 高频使用的内容；项目概述/目录结构/基础构建以 AGENTS.md 为准。
>
> 默认用中文回答。

## UT（tests/）

UT 入口脚本是 `tests/build_ut.sh`，按模块归档。模块名→路径的映射定义在 `tests/build_ut.sh` 顶部的 `ut_path_map`（如 `acl`、`runtime`、`runtime_c`、`platform`、`qs`/`queue_schedule`、`aicpusd`/`aicpu_sched`、`slog`、`atrace`、`msprof`、`adump`、`tsd`、`error_manager`、`mmpa`、以及聚合的 `full`）。

```bash
# 单模块单 target 跑 UT，并采集覆盖率
bash tests/build_ut.sh --ut=msprof --target=acp_utest -c --cann_3rd_lib_path=<3rd_party_path>

# 跑某模块全部 target
bash tests/build_ut.sh --ut=msprof -c --cann_3rd_lib_path=<3rd_party_path>

# 跑整仓 UT
bash tests/build_ut.sh --ut=full -c --cann_3rd_lib_path=<3rd_party_path>

# 联网环境可省略 --cann_3rd_lib_path
```

每个模块的具体 target 列表来自该模块 CMakeLists 的 `add_custom_target`（例如 `tests/ut/msprof/{acp,driver,job_wrapper,message,transport}/CMakeLists.txt`）。`-c` 触发 gcov 插桩 + lcov 汇总；`--asan` 开 AddressSanitizer。

UT 产物落在 `build/`、`output/`，覆盖率落在 `cov/`。清掉后重跑：`rm -rf build/ output/ cov/`。

## 覆盖率采集坑（必看）

1. **`_exit(ret)` 不会 flush gcov**。`tests/ut/msprof/*/main.cpp` 必须显式调 `__gcov_dump`/`__gcov_exit`（weak symbol，未插桩时为 nullptr），然后再 `_exit(ret)`。`acp/testcase/main.cpp` 与 `job_wrapper/test/main.cpp` 已是此模式，新增 main 沿用即可。
2. **`tests/ut/CMakeLists.txt` 只设了 `CMAKE_CXX_FLAGS`，未设 `CMAKE_C_FLAGS`**：C 源文件不会被 gcov 插桩，导致 `osal_*_utest` 等模块 C 文件覆盖率为 0。新增模块若含 C 源，需要同步设 `CMAKE_C_FLAGS`。
3. 多 target 聚合用 `gcovr 8.6`；如出现 `no_working_dir_found` 警告，加 `--gcov-ignore-errors=no_working_dir_found`。
4. 单测进程退出时如出现 SIGBUS / 析构 crash（典型 `analysis::dvvp::common::singleton::Singleton` 等），优先用 `__gcov_dump()` + `_exit()` 跳过全局析构链。

## 测试代码惯例

- **不修改既有测试**：本仓主线是"新增 test 文件 + CMake 挂载"，不要在没有明确需求时改动旧 utest。`_exit` → `__gcov_dump` + `_exit` 这种插桩缺陷修复属于例外，需要明确说明。
- **不动 `src/dfx/msprof/` 等业务源码**用来"提覆盖率"。覆盖率提升的合规路径是补 UT。
- 新增 utest 文件按模块归档到 `tests/ut/<module>/<existing-sub>/`，同步追加到该 `CMakeLists.txt` 的 `testSrc` 或 `localSrcFiles`，不要新建平行目录。
- mock 用 `mockcpp` 2.7-h5：`MOCKER_CPP(...)` 必须配对 `GlobalMockObject::verify()` 在 `TearDown` 或测试末尾，否则跨用例污染。重载函数 mock 时要用 `static_cast<>` 或 `bool(Cls::*)(const X) const` 形式显式指定签名，避免编译期歧义。
- `_utest` 二进制内部出现"singleton 已初始化"类污染时，用 fixture 在 `SetUp/TearDown` 显式 reset 静态状态；不要在测试之间依赖隐式顺序。

## 常用单测调试

```bash
# 跑某个 gtest，过滤单条 case
./build/tests/ut/<module>/<target> --gtest_filter='SUITE.CASE'

# 列出 target 内所有 case
./build/tests/ut/<module>/<target> --gtest_list_tests
```

## 代码风格

- `.clang-format` 已配置（Google base + 自定义大括号换行 + 120 列）。提交前用 `clang-format -i -style=file <file>` 格式化。
- 详细 review 规则见 [`.claude/runtime-code-review-rules.md`](runtime-code-review-rules.md)。

## skill 触发

- 用户说"提 PR / push 到远端 / 拉 PR 评论" → 用 `gitcode-pr` skill（不要直接 `gh`，本仓托管在 gitcode）。
- 用户说"review / 检视代码" → 用 `runtime-review` skill。
- 用户说"跑 LLT / 验证覆盖率"→ 用 `runtime-llt` skill。
- 新增 aclrt 接口全流程 → 用 `aclrt-interface-development` skill。
