#!/usr/bin/env bash
set -u

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd -P)"
. "$script_dir/lib.sh"
require_tool node

failed=0
checked=0

if [ -n "${HOOK_ROOT:-}" ]; then
  roots="$HOOK_ROOT"
else
  roots="$(detect_native_helper_dir) .claude/hooks/workflow .codex/git-hooks .opencode/git-hooks .claude/git-hooks"
fi

seen=" "
for hook_root in $roots; do
  case "$seen" in *" $hook_root "*) continue ;; esac
  seen="$seen$hook_root "
  [ -d "$hook_root" ] || continue
  checked=1
  shopt -s nullglob
  for file in "$hook_root"/*.cjs; do
    node --check "$file" || failed=1
  done
  shopt -u nullglob
done

if [ "$checked" -eq 0 ]; then
  echo "SKIP: no hook/helper root found" >&2
  exit 0
fi

exit "$failed"
