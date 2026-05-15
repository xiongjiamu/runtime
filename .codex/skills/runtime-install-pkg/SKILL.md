---
name: runtime-install-pkg
description: 下载并安装 CANN toolkit 与产品形态匹配的 ops run 包。Use when 用户要求从 ascend.devcloud.huaweicloud.com 的 cann-run-mirror/software/master 日期目录下载 Ascend-cann-toolkit、Ascend-cann-*-ops 包，安装 CANN 9.x/Runtime/toolkit/ops，或运行 runtime-install-pkg。
---

# Runtime Install Pkg

用于从 CANN master run 包镜像按日期目录下载当前机器匹配的 toolkit 包和 ops 包，并安装到本机用户态 Ascend 目录。

## 默认约定

- 远端根目录：`https://ascend.devcloud.huaweicloud.com/artifactory/cann-run-mirror/software/master`
- 下载目录：`/mnt/workspace/gitCode/cann/<日期>/`
- 安装根目录：`/home/developer/Ascend`
- shell rc 追加行：`source /home/developer/Ascend/cann/set_env.sh`，同时写入 `/home/developer/.bashrc` 和 `/home/developer/.zshrc`
- 命令参数必须写 `--install-path`，不要写成 `--insatll-path`。

## 识别包名

1. 从用户请求中获取日期目录，如 `20260429000325123`。如未给出，先询问日期目录。
2. 识别架构：

```bash
ARCH_RAW="$(uname -m)"
case "${ARCH_RAW}" in
  aarch64) ARCH_PKG="linux-aarch64" ;;
  x86_64) ARCH_PKG="linux-x86_64" ;;
  *) echo "Unsupported arch: ${ARCH_RAW}" && exit 1 ;;
esac
```

3. 识别产品形态：

```bash
npu-smi info
```

已知映射：

```text
910B、910B1、910B2、910B3、910B4、Ascend910B* -> 910b
```

遇到未列出的产品形态时，不要猜 ops 包名前缀；先查看远端目录，选择与产品形态、版本和架构匹配的 `Ascend-cann-*-ops_<VERSION>_<ARCH_PKG>.run`。

4. 识别版本。若用户没有指定版本，优先从远端目录中匹配 toolkit 包名，例如 `Ascend-cann-toolkit_9.0.0_linux-aarch64.run`，提取 `9.0.0`。

## 下载

使用 `wget -c` 支持断点续传。以日期 `20260429000325123`、版本 `9.0.0`、架构 `linux-aarch64`、产品 `910b` 为例：

```bash
DATE_DIR=20260429000325123
VERSION=9.0.0
ARCH_PKG=linux-aarch64
OPS_PRODUCT=910b
BASE_URL="https://ascend.devcloud.huaweicloud.com/artifactory/cann-run-mirror/software/master/${DATE_DIR}"
DEST_DIR="/mnt/workspace/gitCode/cann/${DATE_DIR}"

mkdir -p "${DEST_DIR}"
wget -c -P "${DEST_DIR}" "${BASE_URL}/Ascend-cann-toolkit_${VERSION}_${ARCH_PKG}.run"
wget -c -P "${DEST_DIR}" "${BASE_URL}/Ascend-cann-${OPS_PRODUCT}-ops_${VERSION}_${ARCH_PKG}.run"
```

下载后校验文件存在与大小：

```bash
ls -lh "${DEST_DIR}"
stat -c '%n %s bytes' "${DEST_DIR}"/*.run
```

## 安装

先进入下载目录，再按 toolkit、ops 顺序安装：

```bash
cd "${DEST_DIR}"
chmod +x "Ascend-cann-toolkit_${VERSION}_${ARCH_PKG}.run" \
  "Ascend-cann-${OPS_PRODUCT}-ops_${VERSION}_${ARCH_PKG}.run"

./"Ascend-cann-toolkit_${VERSION}_${ARCH_PKG}.run" --full -q --install-path=/home/developer/Ascend
./"Ascend-cann-${OPS_PRODUCT}-ops_${VERSION}_${ARCH_PKG}.run" --install -q --install-path=/home/developer/Ascend
```

如果已有同版本残留导致安装失败，根据安装器提示决定是否加 `--force`，不要默认强制覆盖。

## 更新环境

安装完成后，把 source 行追加到 `/home/developer/.bashrc` 和 `/home/developer/.zshrc` 末尾，因为不确定用户使用 bash 还是 zsh。若某个文件不存在则创建；若该行已存在，不删除、不去重：

```bash
for rc_file in /home/developer/.bashrc /home/developer/.zshrc; do
  touch "${rc_file}"
  grep -qxF 'source /home/developer/Ascend/cann/set_env.sh' "${rc_file}" \
    || printf '\nsource /home/developer/Ascend/cann/set_env.sh\n' >> "${rc_file}"
done
```

当前 shell 需要立即使用新环境时，执行：

```bash
source /home/developer/Ascend/cann/set_env.sh
```

## 验收

至少确认：

```bash
ls -ld /home/developer/Ascend/cann /home/developer/Ascend/cann-* 2>/dev/null || true
tail -n 5 /home/developer/.bashrc
tail -n 5 /home/developer/.zshrc
```

如用户是为了运行 Runtime HLT，用安装后的环境重新打开 shell 或重新 `source /home/developer/Ascend/cann/set_env.sh` 后再运行测试，避免继续加载旧版本 `/home/developer/Ascend/cann-8.5.0/lib64`。
