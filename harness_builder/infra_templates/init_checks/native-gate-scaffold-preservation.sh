#!/usr/bin/env bash
set -u

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd -P)"
. "$script_dir/lib.sh"
require_tool rg
builder_root="$(cd "$script_dir/../.." && pwd -P)"
builder_native_gate="${BUILDER_NATIVE_GATE:-$builder_root/infra_templates/native_git_gate}"
hook_root="${HOOK_ROOT:-$(detect_native_helper_dir)}"

failed=0
for wrapper in run-commit-gate pre-commit prepare-commit-msg; do
  if [ ! -f "$hook_root/$wrapper" ]; then
    echo "MISSING native hook wrapper: $hook_root/$wrapper" >&2
    failed=1
    continue
  fi
  if [ ! -x "$hook_root/$wrapper" ]; then
    echo "NOT EXECUTABLE native hook wrapper: $hook_root/$wrapper" >&2
    failed=1
  fi
done

if [ -f "$hook_root/pre-commit" ] && ! rg -n --fixed-strings -- "run-commit-gate" "$hook_root/pre-commit" >/dev/null; then
  echo "UNWIRED native hook wrapper: $hook_root/pre-commit does not call run-commit-gate" >&2
  failed=1
fi
if [ -f "$hook_root/prepare-commit-msg" ] && ! rg -n --fixed-strings -- "run-commit-gate" "$hook_root/prepare-commit-msg" >/dev/null; then
  echo "UNWIRED native hook wrapper: $hook_root/prepare-commit-msg does not call run-commit-gate" >&2
  failed=1
fi
if [ -f "$hook_root/run-commit-gate" ] && ! rg -n --fixed-strings -- "evaluate-commit-state.cjs" "$hook_root/run-commit-gate" >/dev/null; then
  echo "UNWIRED native hook runner: $hook_root/run-commit-gate does not call evaluate-commit-state.cjs" >&2
  failed=1
fi

for helper in evaluate-commit-state.cjs mark-test-pass.cjs mark-review-pass.cjs check-memory-integrity.cjs recalculate-state.cjs set-workflow-mode.cjs; do
  [ -f "$builder_native_gate/$helper" ] || continue
  if [ ! -f "$hook_root/$helper" ]; then
    echo "MISSING native helper: $hook_root/$helper" >&2
    failed=1
    continue
  fi
  if ! cmp -s "$builder_native_gate/$helper" "$hook_root/$helper"; then
    echo "NOTICE: $helper differs from builder scaffold; audit capability preservation before continuing"
    failed=1
  fi
done

exit "$failed"
