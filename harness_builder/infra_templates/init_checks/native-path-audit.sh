#!/usr/bin/env bash
set -u

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd -P)"
. "$script_dir/lib.sh"
require_tool rg

native_root="$(detect_native_root)"
if [ -z "${REFERENCE_PATH_PATTERN:-}" ]; then
  case "$native_root" in
    .codex) reference_pattern='\.claude|\.opencode' ;;
    .opencode) reference_pattern='\.claude|\.codex' ;;
    .claude) reference_pattern='\.codex|\.opencode' ;;
    *) reference_pattern='\.claude|\.codex|\.opencode' ;;
  esac
else
  reference_pattern="$REFERENCE_PATH_PATTERN"
fi

if [ ! -e "$native_root" ]; then
  echo "ERROR: native root not found: $native_root" >&2
  exit 1
fi

if rg -n "$reference_pattern" "$native_root" --glob '!**/git-hooks/**' 2>/dev/null; then
  echo "ERROR: active native root contains stale reference-platform paths" >&2
  exit 1
fi

echo "native path audit ok"
