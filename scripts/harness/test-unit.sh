#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$ROOT_DIR"

scope="${1:-runtime}"
third_party_path="${CANN_3RD_LIB_PATH:-third_party}"

echo "[harness] build"
bash build.sh --cann_3rd_lib_path="$third_party_path"

echo "[harness] unit test scope: $scope"
bash tests/build_ut.sh --ut="$scope" -c --cann_3rd_lib_path="$third_party_path"

python3 scripts/harness/update_state.py test-unit
echo "[harness] workflow state updated: test-unit"
