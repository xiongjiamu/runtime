# AGENTS.md

华为 CANN Runtime 运行时组件，提供 Ascend NPU 编程接口。

## 构建

联网构建：
```bash
export CMAKE_TLS_VERIFY=0
bash build.sh
```

离线构建：先 `python download_3rd_party.py`，再 `bash build.sh --cann_3rd_lib_path=third_party`

仅编译 host 侧（跳过 device 侧 NPU 代码）：`bash build.sh --build_host_only`

Debug 构建：`bash build.sh --build-type=Debug`

清理构建产物：`rm -rf build/ build_out/ output/`

### 构建架构

- 默认同时编译 host 侧（x86_64/aarch64）和 device 侧（aarch64 NPU）
- device 侧编译依赖 `ASCEND_HOME_PATH` 环境变量指向的 toolkit 工具链
- 产物：`build_out/cann-npu-runtime_<version>_linux-<arch>.run`

## UT 测试

```bash
bash tests/build_ut.sh --ut=<module> --target=<target> -c
```

### UT 模块映射

| 模块 | 路径 | 常用 target |
|------|------|------------|
| acl | tests/ut/acl | `ascendcl_utest` |
| runtime | tests/ut/runtime/runtime | `runtime_ut` |
| adump | tests/ut/adump | `adump_ut` |
| msprof | tests/ut/msprof | `msprof_ut` |
| slog | tests/ut/slog | `slog_ut` |
| atrace | tests/ut/atrace | `atrace_ut` |
| mmpa | tests/ut/mmpa | `mmpa_utest` |
| queue_schedule | tests/ut/queue_schedule | - |
| aicpu_sched | tests/ut/aicpu_sched | `aicpu_sched_ut` |
| tsd | tests/ut/tsd | `tsd_ut` |
| platform | tests/ut/platform/ut | `platform_ut` |
| runtime_c | tests/ut/runtime/runtime_c/testcase | - |

示例：`bash tests/build_ut.sh --ut=acl --target=ascendcl_utest -c`

### UT 参数说明

- `--ut=<module>`：指定模块（可选，默认 full）
- `--target=<target>`：指定编译目标（可从模块 `CMakeLists.txt` 中 `add_custom_target` 查看）
- `-c`：启用覆盖率统计（依赖 `lcov`）
- `--asan`：启用 AddressSanitizer（依赖 libasan/libubsan/libtsan）
- `--cann_3rd_lib_path=<PATH>`：指定第三方依赖路径

### 覆盖率与 ASAN 注意事项

- 覆盖率：`sudo apt install lcov`；Ubuntu 24.04 脚本会自动传入 `--ignore-errors` 适配
- ASAN：通常集成在 gcc 中，缺失时安装 `libasan6 libubsan1 libtsan2`（版本需匹配 gcc）

## 目录结构

| 目录 | 用途 |
|------|------|
| `include/` | 对外发布的头文件 |
| `src/acl/` | ACL API 实现 |
| `src/runtime/` | Runtime 核心实现 |
| `src/dfx/` | 维测组件（adump/msprof/log/trace） |
| `src/mmpa/` | 内存池与多进程管理 |
| `src/platform/` | 平台适配层 |
| `src/tsd/` | TSD（Task Schedule Driver） |
| `tests/ut/` | 单元测试 |
| `example/` | 样例代码 |
| `cmake/` | CMake 构建配置 |
| `scripts/` | 辅助脚本（含签名、OAT 检查） |

## 开发规范

- 代码风格：Google Style + `.clang-format`
- 提交前会自动运行 `clang-format` 和 OAT 合规检查（`.pre-commit-config.yaml`）
- 安装 pre-commit：`pip install pre-commit && pre-commit install`

## GitCode 工作流

- PR 模板：`.gitcode/PULL_REQUEST_TEMPLATE.zh-CN.md`
- PR/issue 技能：`.claude/skills/gitcode-pr/SKILL.md`、`.claude/skills/gitcode-issue/SKILL.md`
- 非简单 bug 修复需先通过 Issue 讨论方案
