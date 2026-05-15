---
name: runtime-hlt-run
description: 执行 CANN Runtime HLT 验证：编译当前 runtime 包、部署 runtime 包，然后在 /mnt/workspace/gitCode/cann/910b-testcase-9.0.0-aarch64 使用预编译 HLT 包筛选并运行匹配当前变更的 rtstest_host 用例。Use when 用户要求 HLT 验证、部署验证、运行 HLT、运行 rtstest_host，或说明 HLT 用例已经编译好。本 skill 不编译 HLT 用例，不执行 test-dev/smoke-testing/build.sh 生成 testcase 包。
---

# Runtime HLT 验证

用于当前 Runtime 仓做 HLT 验证：先编译并部署当前 runtime 包，再运行已经下载或已经解包的 HLT testcase 包。HLT testcase 包是预编译产物，本 skill **禁止编译 HLT 用例**，不要执行 `test-dev/smoke-testing/build.sh` 或 `cann-npu-runtime/build.sh`。

## 默认路径

- Runtime 仓：`/mnt/workspace/gitCode/cann/runtime`
- HLT 源码目录：`/mnt/workspace/gitCode/cann/test-dev/smoke-testing/cann-npu-runtime`
- 固定预编译包目录：`/mnt/workspace/gitCode/cann/910b-testcase-9.0.0-aarch64`
- 示例 HLT testcase：`RTS_STREAM_0001`
- 示例执行命令：`./rtstest_host RTS_STREAM_0001`
- 默认预编译包搜索目录：`/mnt/workspace/gitCode/cann`
- repo-local evidence：当前 Runtime 仓下的 `.codex/test_runs/hlt/`

Runtime 安装路径优先级：用户指定路径 > `ASCEND_HOME_PATH` > `/home/developer/Ascend/cann-9.0.0` > `/usr/local/Ascend/latest`。

默认必须在固定预编译包目录下执行筛选出的 HLT testcase。`./rtstest_host RTS_STREAM_0001` 只是命令格式示例，不是固定默认用例。只有用户明确指定 testcase 名时，才跳过相关性筛选；但仍必须先做基线成功确认，基线通过后再运行当前分支。

## 固定流程

1. 读取仓库状态并准备 evidence：

```bash
cd /mnt/workspace/gitCode/cann/runtime
git status --short --branch
mkdir -p .codex/test_runs/hlt
```

2. 编译当前 Runtime 包。可以清理 Runtime 仓的 `build` 和 `build_out` 以避免旧缓存；不要清理或编译 HLT 工程。

```bash
cd /mnt/workspace/gitCode/cann/runtime
bash build.sh --ascend_install_path=<ASCEND_INSTALL_PATH> --version 9.0.0
```

3. 部署当前 Runtime 包，并保存安装日志：

```bash
REPO=/mnt/workspace/gitCode/cann/runtime
INSTALL_LOG="$REPO/.codex/test_runs/hlt/install_runtime_$(date +%Y%m%d_%H%M%S).log"
RUN_PKG="$(ls -t "$REPO"/build_out/cann-npu-runtime_*_linux-aarch64.run | head -1)"
"$RUN_PKG" --quiet --upgrade --install-path=<ASCEND_INSTALL_PATH> > "$INSTALL_LOG" 2>&1
```

4. 准备预编译 HLT 包。默认使用固定目录：

```bash
PKG_DIR=/mnt/workspace/gitCode/cann/910b-testcase-9.0.0-aarch64
```

只有固定目录不存在，或用户明确给出其他包目录/tar 包时，才查找：

```bash
find /mnt/workspace/gitCode/cann -maxdepth 2 \( -type d -name '*testcase*' -o -type f -name '*testcase-*.tar.gz' \) | sort
```

910B/910B3 常见包名为 `910b-testcase-9.0.0-aarch64` 或 `910b-testcase-*.tar.gz`。如果拿到 tar 包，只解压到独立目录：

```bash
PKG=/mnt/workspace/gitCode/cann/910b-testcase-9.0.0-aarch64.tar.gz
PKG_DIR=/mnt/workspace/gitCode/cann/910b-testcase-9.0.0-aarch64
rm -rf "$PKG_DIR"
mkdir -p "$PKG_DIR"
tar -zxf "$PKG" -C "$PKG_DIR"
```

如果解压后 `rtstest_host` 不在 `PKG_DIR` 根目录，查找实际目录并把 `PKG_DIR` 指向包含 `rtstest_host` 的目录。`rttest_data` 必须与 `rtstest_host` 同级；缺失时从 HLT 源码目录复制：

```bash
HLT_SRC=/mnt/workspace/gitCode/cann/test-dev/smoke-testing/cann-npu-runtime
cp -r "$HLT_SRC/rttest_data" "$PKG_DIR/"
```

5. 执行 HLT 前必须先到 HLT 源码目录寻找相关用例。这个步骤是固定流程，不是可选检查；只允许读取和搜索源码，不要执行 HLT build：

```bash
HLT_SRC=/mnt/workspace/gitCode/cann/test-dev/smoke-testing/cann-npu-runtime
cd "$HLT_SRC"
```

结合 `origin/master..HEAD` 的 Runtime 变更文件、接口名、函数名和模块关键词，在 `func`、`inc` 下搜索相关 HLT：

```bash
cd /mnt/workspace/gitCode/cann/runtime
git diff --name-only origin/master..HEAD
git diff --stat origin/master..HEAD

cd /mnt/workspace/gitCode/cann/test-dev/smoke-testing/cann-npu-runtime
rg -n "(<rtXxx>|<UnifiedXxx>|<module_keyword>|<changed_file_keyword>)" func inc -g '*.{cpp,cc,h,hpp}'
```

从命中的 `TEST_F(RTS, XXX)` 或 `TEST(RTS, XXX)` 提取 testcase 名，格式为 `RTS_XXX`。筛选结果必须记录到 evidence 或最终回复中。

6. 候选用例必须先做基线成功确认，只有基线成功的 testcase 才能用于当前分支验证。基线 ref 默认取用户指定对比范围的左端；未指定时使用 `origin/master`：

```bash
BASE_REF="${BASE_REF:-origin/master}"
BASE_COMMIT="$(git rev-parse "$BASE_REF")"
```

当用户要求“验证当前代码仓从 origin/master 以来的提交”时，必须确认每个候选 testcase 在 `origin/master` 当前指向的最后一个提交上可跑通，也就是修改前能跑通。做法是切换 Runtime 仓到 `BASE_COMMIT`，编译、部署该基线 runtime 包，然后用同一个预编译 HLT 包逐个运行候选 testcase，并保存到 `.codex/test_runs/hlt/baseline_<BASE_SHORT>/`。只允许将满足“基线通过标准”的 testcase 继续用于当前 HEAD；基线失败、不可用、找不到、超时的 testcase 必须剔除，并在最终回复中说明。

基线确认会切换工作树，执行前必须检查并保护未提交改动：如果存在会被 checkout 覆盖的跟踪文件改动，停止并请用户处理；不要自动 stash、reset 或 checkout 覆盖用户改动。未跟踪 evidence/log 文件不影响。基线运行完成后切回原分支或原 HEAD，再编译、部署当前代码并执行通过基线确认的 testcase。

7. 运行前检查，不触发 HLT build：

```bash
test -x "$PKG_DIR/rtstest_host"
test -d "$PKG_DIR/rttest_data"
```

如果检查失败，停止并说明缺少现成 HLT 包内容；不要自动执行 `test-dev/smoke-testing/build.sh`。

## 环境脚本

优先 source 本次 Runtime 部署路径下的环境脚本：

```bash
if [ -f "<ASCEND_INSTALL_PATH>/aarch64-linux/bin/setenv.bash" ]; then
  source "<ASCEND_INSTALL_PATH>/aarch64-linux/bin/setenv.bash"
elif [ -f "<ASCEND_INSTALL_PATH>/bin/setenv.bash" ]; then
  source "<ASCEND_INSTALL_PATH>/bin/setenv.bash"
else
  echo "setenv.bash not found under <ASCEND_INSTALL_PATH>"
  exit 1
fi
```

指定物理卡时：

```bash
export ASCEND_RT_VISIBLE_DEVICES=<NPU_ID>
```

## 用例筛选

如果用户已经给出 testcase，例如 `RTS_STREAM_0001`，将其作为候选用例并跳过相关性筛选，但必须先验证该 testcase 在基线 ref 上通过；只有基线通过，才运行当前分支。否则必须根据当前变更筛选对应 HLT，不要固定运行示例用例。执行 HLT 之前必须先进入 HLT 源码目录：

```bash
cd /mnt/workspace/gitCode/cann/test-dev/smoke-testing/cann-npu-runtime
```

然后结合 Runtime 仓 `origin/master..HEAD` 的变更文件和接口/模块关键词做搜索。

从变更文件、函数名、接口名、模块名中提取关键词，例如 `rtStream*`、`rtMalloc`、`rtEvent*`、`rtSetDevice`、`rtGetSocSpec`、`soc version`、`chipType`、`model compatibility`、`platform`。

按接口或模块筛选时，在 HLT 源码中搜索接口名、统一函数名或模块关键字：

```bash
HLT_SRC=/mnt/workspace/gitCode/cann/test-dev/smoke-testing/cann-npu-runtime
rg -n "(<rtXxx>|<UnifiedXxx>|<module_keyword>|<changed_file_keyword>)" "$HLT_SRC/func" "$HLT_SRC/inc" -g '*.{cpp,cc,h,hpp}'
```

从命中的文件附近提取 testcase 宏：

```text
TEST_F(RTS, STREAM_0001) -> RTS_STREAM_0001
TEST(RTS, STREAM_0001)   -> RTS_STREAM_0001
```

常见文件与模块映射：

```text
rt_stream.cpp / test_stream.cpp            -> RTS_STREAM_*
rt_memory.cpp / test_memory.cpp            -> RTS_MEMORY_*
rt_event.cpp / test_event.cpp              -> RTS_EVENT_*
rt_context.cpp / test_context.cpp          -> RTS_CONTEXT_*
rt_notify.cpp / test_notify.cpp            -> RTS_NOTIFY_*
rt_countnotify.cpp / test_countnotify.cpp  -> RTS_COUNTNOTIFY_* 或 RTS_CNTNOTIFY_*
rt_dma_generalize.cpp                      -> RTS_DMA_*
rt_kernel.cpp / test_kernel.cpp            -> RTS_KERNEL_*
rt_device.cpp / test_device.cpp            -> RTS_DEVICE_*
```

优先选择覆盖目标接口主路径、异常路径和跨平台差异点的最小用例集。若只命中模块级用例，优先运行该模块下最相关的 1 到 3 个 testcase。用户要求全量时再运行全量 `./rtstest_host`。

如果根据变更无法找到明确匹配的 testcase，停止并说明筛选依据和未找到原因，不要用 `RTS_STREAM_0001` 兜底。

筛选结果只是候选集，不是最终运行集。最终运行集必须是候选集中在 `BASE_COMMIT` 上已经通过的子集；如果候选集全部在基线失败或不可用，停止当前分支 HLT 验证，并说明没有可作为回归验证依据的基线成功用例。

## 执行

单用例运行并保存 evidence；下面的 `RTS_STREAM_0001` 只是示例，实际运行筛选出的 testcase：

```bash
REPO=/mnt/workspace/gitCode/cann/runtime
PKG_DIR=/mnt/workspace/gitCode/cann/910b-testcase-9.0.0-aarch64
CASE=RTS_STREAM_0001
LOG="$REPO/.codex/test_runs/hlt/${CASE}.log"

cd "$PKG_DIR"
source <ASCEND_INSTALL_PATH>/aarch64-linux/bin/setenv.bash
export DATAMASTER_RUN_MODE=1
timeout 300s ./rtstest_host "$CASE" > "$LOG" 2>&1
STATUS=$?
cat "$LOG"
exit "$STATUS"
```

多用例运行时逐个执行并分别保存日志，避免一个长日志难以定位：

```bash
for CASE in RTS_STREAM_0001 RTS_STREAM_0101; do
  LOG="$REPO/.codex/test_runs/hlt/${CASE}.log"
  timeout 300s ./rtstest_host "$CASE" > "$LOG" 2>&1 || exit $?
done
```

基线与当前分支使用同一套通过标准。建议日志命名区分阶段：

```bash
BASE_LOG="$REPO/.codex/test_runs/hlt/baseline_${BASE_SHORT}/${CASE}.log"
HEAD_LOG="$REPO/.codex/test_runs/hlt/head_${HEAD_SHORT}/${CASE}.log"
```

## 通过标准

用例日志需同时满足：

- `rtstest_host` 退出码为 0
- 日志中对应 testcase 出现 `SUCCESS`
- 未出现 `FAIL`、`UNAVAILABLE`、`Cannot find testcase`、`Segmentation fault`、`core dumped`、`timeout`

如果出现 `Cannot find testcase`，回到 HLT 源码确认宏名和包版本是否匹配；不要通过修改运行命令掩盖问题。

## 输出要求

最终回复包含：

- runtime 包路径与部署路径
- 已运行的预编译 HLT 包目录
- 候选 testcase 列表、基线通过 testcase 列表、被剔除 testcase 及原因
- 每个 testcase 的结果
- 基线与当前分支的 evidence 日志路径
- 未运行或失败的原因
