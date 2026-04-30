#!/usr/bin/env bash
set -u

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd -P)"
. "$script_dir/lib.sh"
require_tool node

if [ -n "${HOOK_ROOT:-}" ]; then
  hook_roots="$HOOK_ROOT"
else
  native_root="$(detect_native_root)"
  hook_roots="$native_root/hooks/workflow .claude/hooks/workflow .codex/hooks/workflow .opencode/hooks/workflow"
fi

checked=0
failed=0
seen=" "
for hook_root in $hook_roots; do
  case "$seen" in *" $hook_root "*) continue ;; esac
  seen="$seen$hook_root "
  [ -d "$hook_root" ] || continue
  state_file="${STATE_SCHEMA_FILE:-$hook_root/state.cjs}"
  [ -f "$state_file" ] || continue
  checked=1
  node - "$hook_root" "$state_file" <<'NODE' || failed=1
const fs = require('fs');
const path = require('path');
const hookRoot = process.argv[2];
const stateFile = path.resolve(process.argv[3]);
const schema = require(stateFile).DEFAULT_STATE || {};
const declared = new Set(Object.keys(schema));
const used = new Set();

for (const name of fs.readdirSync(hookRoot)) {
  if (!name.endsWith('.cjs') || name === path.basename(stateFile)) continue;
  const text = fs.readFileSync(path.join(hookRoot, name), 'utf8');
  for (const match of text.matchAll(/(?<![/'"`A-Za-z])state\.([a-z_]+)/g)) {
    if (match[1] !== 'cjs' && match[1] !== 'json') used.add(match[1]);
  }
  for (const match of text.matchAll(/state\[['"]([a-z_]+)['"]\]/g)) {
    used.add(match[1]);
  }
}

let failed = false;
for (const field of [...used].sort()) {
  if (!declared.has(field)) {
    console.error(`ORPHAN: state.${field} read by a hook but not in DEFAULT_STATE`);
    failed = true;
  }
}
if (failed) process.exit(1);
console.log(`hook state schema ok: ${hookRoot}`);
NODE
done

if [ "$checked" -eq 0 ]; then
  echo "SKIP: no CJS hook state schema found" >&2
  exit 0
fi

exit "$failed"
