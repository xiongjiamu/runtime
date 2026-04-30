#!/usr/bin/env bash
set -u

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd -P)"
. "$script_dir/lib.sh"
builder_root="$(cd "$script_dir/../.." && pwd -P)"
skills_index="${SKILLS_INDEX:-$builder_root/skill_templates/INDEX.md}"

if [ ! -f "$skills_index" ]; then
  echo "ERROR: skill_templates/INDEX.md not found. Set SKILLS_INDEX to the builder path." >&2
  exit 1
fi

RESIDENT_RULES="$(detect_resident_rules)"
PROCEDURE_DIR="$(detect_procedure_dir)"

expected="$(mktemp)"
actual="$(mktemp)"
missing="$(mktemp)"
extra="$(mktemp)"
trap 'rm -f "$expected" "$actual" "$missing" "$extra"' EXIT

awk '/^## /{flag=0} /^## Always Create/{flag=1; next} flag && /^\|[[:space:]]*[a-z]/' \
  "$skills_index" | grep -oE '`[a-z-]+\.md`' | tr -d '`' | sort -u > "$expected"

if grep -qE '<!--\s*memory-mode:\s*AUTO-MEMORY\s*-->' "$RESIDENT_RULES" 2>/dev/null; then
  awk '/^## /{flag=0} /^## Conditionally Create/{flag=1; next} flag && /^\|[[:space:]]*[a-z]/' \
    "$skills_index" | grep -oE '`sync-memory\.md`' | tr -d '`' >> "$expected"
  sort -u -o "$expected" "$expected"
fi

find "$PROCEDURE_DIR" -maxdepth 1 -type f -name '*.md' -exec basename {} \; 2>/dev/null | sort -u > "$actual"
comm -23 "$expected" "$actual" > "$missing"
comm -13 "$expected" "$actual" > "$extra"

if [ -s "$missing" ]; then
  sed 's/^/MISSING: /' "$missing" >&2
fi
if [ -s "$extra" ]; then
  sed 's/^/EXTRA: /' "$extra"
fi

[ ! -s "$missing" ]
