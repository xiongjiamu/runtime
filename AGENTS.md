# AGENTS.md

华为 CANN Runtime 运行时组件，提供 Ascend NPU 编程接口。

## 构建

```bash
bash build.sh  # 联网构建
bash build.sh --help
```

离线构建：先 `python download_3rd_party.py`，再 `bash build.sh --cann_3rd_lib_path=third_party`

## UT 测试

```bash
bash tests/build_ut.sh --ut=<module> --target=<target> -c
```

| 模块 | 路径 |
|------|------|
| acl | tests/ut/acl |
| runtime | tests/ut/runtime/runtime |
| adump | tests/ut/adump |
| msprof | tests/ut/msprof |
| slog | tests/ut/slog |
| atrace | tests/ut/atrace |
| mmpa | tests/ut/mmpa |
| queue_schedule | tests/ut/queue_schedule |

示例: `bash tests/build_ut.sh --ut=acl --target=ascendcl_utest -c`

## 目录

| 目录 | 用途 |
|------|------|
| `include/` | 对外头文件 |
| `src/acl/` | ACL API |
| `src/runtime/` | Runtime 核心 |
| `src/dfx/` | 维测(adump/msprof/log) |

## 开发规范

代码风格: Google + `.clang-format`

gitcode pr/issue: @.claude/skills/default-skills/SKILL.md