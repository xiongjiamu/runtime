#!/usr/bin/env bash
set -u

target_root="${TARGET_ROOT:-$(git rev-parse --show-toplevel)}"
builder_root="${HARNESS_BUILDER_ROOT:-}"

pwd
git rev-parse --show-toplevel
git status --short

if [ -n "$builder_root" ] && [ "$(git rev-parse --show-toplevel)" = "$builder_root" ]; then
  echo "ERROR: current git root is the builder repo, not the target repo" >&2
  exit 1
fi
if [ "$(git rev-parse --show-toplevel)" != "$target_root" ]; then
  echo "ERROR: current git root differs from TARGET_ROOT=$target_root" >&2
  exit 1
fi

echo "write boundary ok"
