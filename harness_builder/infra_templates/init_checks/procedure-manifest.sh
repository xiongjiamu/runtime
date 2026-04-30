#!/usr/bin/env bash
set -u

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd -P)"
. "$script_dir/lib.sh"
require_tool rg

RESIDENT_RULES="$(detect_resident_rules)"
PROCEDURE_MANIFEST="$(detect_procedure_manifest)"

test -f "$PROCEDURE_MANIFEST" || { echo "MISSING: $PROCEDURE_MANIFEST" >&2; exit 1; }
rg -n "$(basename "$PROCEDURE_MANIFEST")|COMMANDS.md|Procedure Manifest" "$RESIDENT_RULES" >/dev/null || {
  echo "ERROR: resident rules do not link procedure manifest" >&2
  exit 1
}
if rg -n '\{[a-z_]+\}|PORTING INSTRUCTIONS' "$PROCEDURE_MANIFEST"; then
  echo "ERROR: procedure manifest still contains template residue" >&2
  exit 1
fi
rg -n '^## STOP Gate References' "$PROCEDURE_MANIFEST" >/dev/null || {
  echo "ERROR: procedure manifest lacks STOP Gate References section" >&2
  exit 1
}

echo "procedure manifest ok"
