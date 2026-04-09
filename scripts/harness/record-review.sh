#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$ROOT_DIR"

kind="${1:-}"
scope="${2:-recent}"
round_no="${3:-}"

if [ -z "$kind" ]; then
  echo "usage: scripts/harness/record-review.sh <self|external|both> [scope] [round]"
  exit 1
fi

cmd=(python3 scripts/harness/update_state.py review "$kind" --scope "$scope")
if [ -n "$round_no" ]; then
  cmd+=(--round "$round_no")
fi

"${cmd[@]}"
echo "[harness] workflow state updated: review $kind ($scope)"
