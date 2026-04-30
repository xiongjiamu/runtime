#!/usr/bin/env bash
set -u

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd -P)"
. "$script_dir/lib.sh"
require_tool rg

RESIDENT_RULES="$(detect_resident_rules)"
MEMORY_DIR="${MEMORY_DIR:-memory}"
failed=0

if [ ! -d "$MEMORY_DIR" ]; then
  echo "MISSING: $MEMORY_DIR" >&2
  exit 1
fi

if [ -f "$MEMORY_DIR/architecture.md" ]; then
  if rg -n 'PORTING INSTRUCTIONS|Starter Template|\{[a-z_]+\}' "$MEMORY_DIR/architecture.md"; then
    echo "ERROR: memory architecture still contains template residue" >&2
    failed=1
  fi
else
  echo "MISSING: $MEMORY_DIR/architecture.md" >&2
  failed=1
fi

if [ -f "$MEMORY_DIR/MEMORY_INDEX.md" ]; then
  if rg -n ']\((\.\./|/|[A-Za-z]:\\)|`(\.\./|[A-Za-z]:\\)' "$MEMORY_DIR/MEMORY_INDEX.md"; then
    echo "ERROR: MEMORY_INDEX contains non repo-root-relative path cues or links" >&2
    failed=1
  fi
else
  echo "MISSING: $MEMORY_DIR/MEMORY_INDEX.md" >&2
  failed=1
fi

if rg -q '<!--\s*memory-mode:\s*REPO-ONLY\s*-->' "$RESIDENT_RULES" 2>/dev/null; then
  if [ -f "$MEMORY_DIR/architecture.md" ] && rg -n '\$AUTO|AUTO-MEMORY|auto-memory|memory-canonical|canonical side|mirror' "$MEMORY_DIR/architecture.md"; then
    echo "ERROR: REPO-ONLY memory architecture still contains auto-memory/mirror language" >&2
    failed=1
  fi
  if rg -n 'sync-memory|\$AUTO|~/.claude/projects|auto-memory' "$RESIDENT_RULES" "$MEMORY_DIR" 2>/dev/null | \
    rg -v 'compatibility|not active|inactive|not private|versioned|repo-visible|AUTO-MEMORY|REPO-ONLY|No auto-memory|no auto-memory|if your platform has auto-memory'; then
    echo "ERROR: REPO-ONLY mode has active-looking auto-memory instructions" >&2
    failed=1
  fi
  if [ -f "$MEMORY_DIR/feedback_README.md" ]; then
    rg -n 'versioned|not private|not for private|repo-visible' "$MEMORY_DIR/feedback_README.md" >/dev/null || {
      echo "ERROR: REPO-ONLY feedback docs lack repo-visible privacy boundary" >&2
      failed=1
    }
  fi
fi

exit "$failed"
