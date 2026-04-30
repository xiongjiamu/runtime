#!/usr/bin/env bash
set -u

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd -P)"
. "$script_dir/lib.sh"
require_tool rg

PROCEDURE_DIR="$(detect_procedure_dir)"
skill_root="${SKILL_ROOT:-$PROCEDURE_DIR}"

if [ ! -d "$skill_root" ]; then
  echo "MISSING: skill root $skill_root" >&2
  exit 1
fi

if rg -n '\{project_name\}|\{memory\}|\{dev_notes\}|\{spec\}|\{design\}|\{test_dir\}|\{implementation\}|PORTING INSTRUCTIONS|SETUP AGENT|not ready to use|\{\|' "$skill_root"; then
  echo "ERROR: unadapted skill template content remains in $skill_root" >&2
  exit 1
fi

echo "skill template leak scan ok"
