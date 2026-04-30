#!/usr/bin/env bash
set -u

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd -P)"
. "$script_dir/lib.sh"
require_tool rg

RESIDENT_RULES="$(detect_resident_rules)"

marker_count="$(rg -n '<!--\s*memory-mode:\s*(AUTO-MEMORY|REPO-ONLY)\s*-->' "$RESIDENT_RULES" 2>/dev/null | wc -l | tr -d ' ')"
if [ "$marker_count" -gt 1 ]; then
  echo "ERROR: resident rules already contain duplicate memory-mode markers; found $marker_count in $RESIDENT_RULES" >&2
  exit 1
fi

echo "memory-mode marker ok"
