#!/usr/bin/env bash
# ─────────────────────────────────────────────────────────────────────────────
# run_standalone.sh — 编译并运行独立 demo（无需完整项目构建环境）
#
# 用法：
#   ./demo/run_standalone.sh
#
# 只依赖系统 C 编译器（cc/gcc/clang）和标准 POSIX 库，可在
# macOS / Linux 上直接运行，无需 CANN SDK 或 slog 库。
# ─────────────────────────────────────────────────────────────────────────────
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC="${SCRIPT_DIR}/fork_plog_bug_demo_standalone.c"
BIN="/tmp/fork_plog_demo_standalone"

echo ""
echo "Compiling: ${SRC}"
cc -o "${BIN}" "${SRC}"
echo "Binary   : ${BIN}"
echo ""
echo "Running..."
echo ""

"${BIN}"
