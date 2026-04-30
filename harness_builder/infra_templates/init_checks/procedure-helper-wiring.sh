#!/usr/bin/env bash
set -u

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd -P)"
. "$script_dir/lib.sh"
require_tool rg
require_tool node

NATIVE_ROOT="$(detect_native_root)"
RESIDENT_RULES="$(detect_resident_rules)"
PROCEDURE_DIR="$(detect_procedure_dir)"
PROCEDURE_MANIFEST="$(detect_procedure_manifest)"
NATIVE_HELPER_DIR="$(detect_native_helper_dir)"
WORKFLOW_STATE_PATH="$(detect_workflow_state_path)"
STATE_RECALCULATE_HELPER_NAME="${STATE_RECALCULATE_HELPER_NAME:-recalculate-state.cjs}"

fail=0
require_file() {
  if [ ! -f "$1" ]; then
    echo "MISSING: $1" >&2
    fail=1
  fi
}
require_exec() {
  require_file "$1"
  if [ -f "$1" ] && [ ! -x "$1" ]; then
    echo "NOT EXECUTABLE: $1" >&2
    fail=1
  fi
}
require_contains() {
  if [ -f "$1" ] && ! rg -n --fixed-strings -- "$2" "$1" >/dev/null; then
    echo "UNWIRED: $1 does not reference $2" >&2
    fail=1
  fi
}
normalize_dir() {
  (cd "$1" 2>/dev/null && pwd -P) || printf '%s\n' "$1"
}

require_file "$RESIDENT_RULES"
require_file "$PROCEDURE_MANIFEST"
require_contains "$RESIDENT_RULES" "$(basename "$PROCEDURE_MANIFEST")"

for procedure in resume workflow test-unit review commit; do
  require_file "$PROCEDURE_DIR/$procedure.md"
done
for helper in run-commit-gate evaluate-commit-state.cjs mark-test-pass.cjs mark-review-pass.cjs check-memory-integrity.cjs "$STATE_RECALCULATE_HELPER_NAME" set-workflow-mode.cjs; do
  require_file "$NATIVE_HELPER_DIR/$helper"
done
require_exec "$NATIVE_HELPER_DIR/pre-commit"
require_exec "$NATIVE_HELPER_DIR/prepare-commit-msg"
require_exec "$NATIVE_HELPER_DIR/run-commit-gate"

require_contains "$NATIVE_HELPER_DIR/pre-commit" "run-commit-gate"
require_contains "$NATIVE_HELPER_DIR/prepare-commit-msg" "run-commit-gate"
require_contains "$NATIVE_HELPER_DIR/run-commit-gate" "evaluate-commit-state.cjs"
require_contains "$PROCEDURE_DIR/resume.md" "$STATE_RECALCULATE_HELPER_NAME"
require_contains "$PROCEDURE_DIR/resume.md" "set-workflow-mode.cjs"
require_contains "$PROCEDURE_DIR/workflow.md" "set-workflow-mode.cjs"
require_contains "$PROCEDURE_DIR/test-unit.md" "mark-test-pass.cjs"
require_contains "$PROCEDURE_DIR/review.md" "mark-review-pass.cjs"
require_contains "$PROCEDURE_DIR/review.md" "--print-review-scope"
require_contains "$PROCEDURE_DIR/review.md" "Do not stamp external review"
require_contains "$PROCEDURE_DIR/commit.md" "pre-commit"
require_contains "$PROCEDURE_DIR/commit.md" "knowledge-capture decision"
if [ -f "$PROCEDURE_DIR/lint-memory.md" ]; then
  require_contains "$PROCEDURE_DIR/lint-memory.md" "check-memory-integrity.cjs"
fi

hooks_path="$(git config --get core.hooksPath 2>/dev/null || true)"
if [ "$(normalize_dir "$hooks_path")" != "$(normalize_dir "$NATIVE_HELPER_DIR")" ]; then
  if [ -z "${GIT_HOOK_CHAIN_DOC:-}" ] || [ ! -f "$GIT_HOOK_CHAIN_DOC" ]; then
    echo "UNWIRED: core.hooksPath is '$hooks_path', expected '$NATIVE_HELPER_DIR' or documented hook-chain file via GIT_HOOK_CHAIN_DOC" >&2
    fail=1
  fi
fi

WORKFLOW_STATE_PATH="$WORKFLOW_STATE_PATH" node "$NATIVE_HELPER_DIR/set-workflow-mode.cjs" status >/dev/null || fail=1

exit "$fail"
