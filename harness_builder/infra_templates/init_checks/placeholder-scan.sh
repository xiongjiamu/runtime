#!/usr/bin/env bash
set -u

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd -P)"
. "$script_dir/lib.sh"
require_tool rg

RESIDENT_RULES="$(detect_resident_rules)"
PROCEDURE_DIR="$(detect_procedure_dir)"
PROCEDURE_MANIFEST="$(detect_procedure_manifest)"

scan_paths=()
for path in "$RESIDENT_RULES" "$PROCEDURE_MANIFEST" WORKFLOW.md PROJECT.md; do
  [ -e "$path" ] && scan_paths+=("$path")
done
shopt -s nullglob
for path in memory/*.md dev_notes/*.md "$PROCEDURE_DIR"/*.md design/*.md spec/*.md \
            test*/TEST_PLAN.md tests*/TEST_PLAN.md */ARCHITECTURE.md */*/ARCHITECTURE.md; do
  [ -e "$path" ] && scan_paths+=("$path")
done
shopt -u nullglob

if [ "${#scan_paths[@]}" -eq 0 ]; then
  echo "ERROR: no files available for placeholder scan" >&2
  exit 1
fi

failed=0
if grep -rnE '\{[a-z_]+\}' "${scan_paths[@]}" 2>/dev/null | grep -vE '\{-|\{\||\{\+'; then
  echo "ERROR: unresolved placeholder tokens remain" >&2
  failed=1
fi
if rg -n '\{\|' "${scan_paths[@]}" 2>/dev/null; then
  echo "ERROR: optional brace rows remain in active project files" >&2
  failed=1
fi

exit "$failed"
