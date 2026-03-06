#!/usr/bin/env bash
# ─────────────────────────────────────────────────────────────────────────────
# run_demo.sh — build and run fork_plog_demo
#
# Usage:
#   ./demo/run_demo.sh [<build_dir>]
#
#   <build_dir>  Path to the cmake build output directory.
#                Default: <repo_root>/build
#
# What the script does:
#   1. Verifies the demo binary exists (gives instructions if it does not).
#   2. Runs fork_plog_demo which:
#        a. Writes logs from the parent process.
#        b. Forks a child process that also writes logs.
#        c. Reports which files were created in run/plog/ and whether
#           each file was written by the parent, the child, or both.
#   3. Cleans up the temporary log directory afterward.
# ─────────────────────────────────────────────────────────────────────────────
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
BUILD_DIR="${1:-${REPO_ROOT}/build}"
DEMO_BIN="${BUILD_DIR}/demo/fork_plog_demo"

# ─── sanity checks ───────────────────────────────────────────────────────────
if [[ ! -f "${DEMO_BIN}" ]]; then
    echo ""
    echo "  ERROR: demo binary not found at:"
    echo "         ${DEMO_BIN}"
    echo ""
    echo "  To build it:"
    echo "    1. Temporarily add the following line to the root CMakeLists.txt"
    echo "       (after the 'add_subdirectory(src/dfx/log/liblog)' line):"
    echo ""
    echo "         add_subdirectory(demo)"
    echo ""
    echo "    2. Rebuild:"
    echo ""
    echo "         cmake --build '${BUILD_DIR}' --target fork_plog_demo"
    echo ""
    exit 1
fi

# ─── run ─────────────────────────────────────────────────────────────────────
echo ""
echo "Running: ${DEMO_BIN}"
echo ""

cd "${SCRIPT_DIR}"   # PWD used as log root inside the demo
"${DEMO_BIN}"

echo ""
echo "Tip: to observe the ORIGINAL BUG, comment out the PlogReinitFileList()"
echo "     call in  src/dfx/log/liblog/slog/plog/plog_host_log.c"
echo "     (inside PlogForkCallback), rebuild, and run this script again."
echo ""
