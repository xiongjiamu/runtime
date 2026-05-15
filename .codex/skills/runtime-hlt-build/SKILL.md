---
name: runtime-hlt-build
description: CANN Runtime HLT smoke-testing 编包流程。Use only when 用户明确要求编译、编包、build、重新生成 npu_runtime_hlt 或 build_out 的 testcase tar.gz。若用户只是要求 HLT 验证、运行 rtstest_host、部署/解压已下载或预编译 testcase 包，不要使用本 skill，应使用 runtime-hlt-run。
---

# Runtime HLT 编包

用于 CANN `test-dev/smoke-testing/cann-npu-runtime` 的 HLT 编包。除非用户明确说要“编译”“编包”“build”“重新生成 testcase 包”，否则不要执行本流程。

## 触发边界

- 只在用户明确要求编译/编包/生成 `*-testcase-*.tar.gz` 时使用。
- 用户说“HLT 验证”“运行 HLT”“rtstest_host”“部署已下载包”“预编译包”“现成包”时，默认使用 `runtime-hlt-run`，不要编译。
- 如果用户已下载编译好的 testcase 包，只需解压、补齐 `rttest_data`、source Ascend 环境并运行；不要清理 `cann-npu-runtime/build` 或执行 `build.sh`。

## 路径

默认工作目录：

```bash
/mnt/workspace/gitCode/cann/test-dev/smoke-testing
```

如果用户给了其他 `smoke-testing` 路径，以用户路径为准。入口脚本是外层 `smoke-testing/build.sh`，需要生成 `tar.gz` 时不要只跑 `cann-npu-runtime/build.sh`。

## 产品形态

编包前优先确认目标机器产品形态：

```bash
npu-smi info
```

按 `npu-smi` 的 `Name` / `Chip` / SoC 信息选择 `--product`：

```text
910B、910B1、910B2、910B3、910B4、Ascend910B* -> ascend910B
Ascend910_93xx、910_93、A3                     -> ascend910_93
Ascend950、950、A5                             -> ascend950
```

如果无法判断，先查看脚本支持项：

```bash
bash build.sh --help
```

不要把 `ascend910_93` 照搬到 `910B3` 机器上；`910B3` 应使用 `--product=ascend910B`。

## 编包

产品形态确认后执行：

```bash
cd /mnt/workspace/gitCode/cann/test-dev/smoke-testing
rm -rf cann-npu-runtime/build build_out
bash build.sh --product=<PRODUCT> --target=npu_runtime_hlt
```

如果 Ascend 安装路径不是默认 `/usr/local/Ascend/cann`，追加：

```bash
--ascend_install_path=<PATH>
```

清理 `cann-npu-runtime/build` 和 `build_out` 是为了避免 CMake 缓存旧的 `PRODUCT`。如果用户明确要求增量编译，可以跳过清理，但产品切换时必须清理。

产物在：

```bash
build_out/*-testcase-*.tar.gz
```

包名前缀映射：

```text
ascend910B   -> 910b-testcase-...
ascend910_93 -> A3-testcase-...
ascend950    -> A5-testcase-...
```

## 编包后交付

编包成功后只需记录最新产物路径：

```bash
cd /mnt/workspace/gitCode/cann/test-dev/smoke-testing
PKG="$(ls -t build_out/*-testcase-*.tar.gz | head -1)"
printf '%s\n' "$PKG"
```

后续解包和执行交给 `runtime-hlt-run`。不要在本 skill 中自动运行 `rtstest_host`。

## 常见问题

- `ASCEND_HOME_PATH not exists`：通常不一定阻断，但如果 CCEC 找不到，先 source 实际安装路径下的 `aarch64-linux/bin/setenv.bash` 或设置 `ASCEND_HOME_PATH`。
- 切换 `--product` 后结果异常：清理 `cann-npu-runtime/build` 和 `build_out` 后重编。
