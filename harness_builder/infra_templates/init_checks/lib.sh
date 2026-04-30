#!/usr/bin/env bash

require_tool() {
  command -v "$1" >/dev/null 2>&1 || {
    echo "ERROR: required tool not found: $1" >&2
    exit 127
  }
}

first_existing_file() {
  for candidate in "$@"; do
    [ -f "$candidate" ] && { printf '%s\n' "$candidate"; return 0; }
  done
  return 1
}

first_existing_dir() {
  for candidate in "$@"; do
    [ -d "$candidate" ] && { printf '%s\n' "$candidate"; return 0; }
  done
  return 1
}

detect_native_root() {
  if [ -n "${NATIVE_ROOT:-}" ]; then
    printf '%s\n' "$NATIVE_ROOT"
    return 0
  fi

  best_root=""
  best_score=-1
  for candidate in .codex .opencode .claude; do
    [ -d "$candidate" ] || continue
    score=0
    [ -f "$candidate/COMMANDS.md" ] && score=$((score + 8))
    [ -f "$candidate/workflow_state.json" ] && score=$((score + 8))
    [ -x "$candidate/git-hooks/pre-commit" ] && score=$((score + 6))
    [ -f "$candidate/git-hooks/evaluate-commit-state.cjs" ] && score=$((score + 6))
    if [ -d "$candidate/commands" ]; then
      score=$((score + 1))
      for required in resume workflow test-unit review commit; do
        [ -f "$candidate/commands/$required.md" ] && score=$((score + 1))
      done
    fi
    if [ "$score" -gt "$best_score" ]; then
      best_root="$candidate"
      best_score="$score"
    fi
  done
  if [ -n "$best_root" ]; then
    printf '%s\n' "$best_root"
    return 0
  fi

  first_existing_dir .codex .opencode .claude || printf '%s\n' ".codex"
}

detect_resident_rules() {
  if [ -n "${RESIDENT_RULES:-}" ]; then
    printf '%s\n' "$RESIDENT_RULES"
    return 0
  fi

  native_root="$(detect_native_root)"
  case "$native_root" in
    .claude) first_existing_file CLAUDE.md AGENTS.md .cursorrules .aider.conf.yml || printf '%s\n' "CLAUDE.md" ;;
    *) first_existing_file AGENTS.md CLAUDE.md .cursorrules .aider.conf.yml || printf '%s\n' "AGENTS.md" ;;
  esac
}

detect_procedure_dir() {
  if [ -n "${PROCEDURE_DIR:-}" ]; then
    printf '%s\n' "$PROCEDURE_DIR"
    return 0
  fi
  native_root="$(detect_native_root)"
  printf '%s\n' "$native_root/commands"
}

detect_procedure_manifest() {
  if [ -n "${PROCEDURE_MANIFEST:-}" ]; then
    printf '%s\n' "$PROCEDURE_MANIFEST"
    return 0
  fi
  native_root="$(detect_native_root)"
  printf '%s\n' "$native_root/COMMANDS.md"
}

detect_native_helper_dir() {
  if [ -n "${NATIVE_HELPER_DIR:-}" ]; then
    printf '%s\n' "$NATIVE_HELPER_DIR"
    return 0
  fi
  native_root="$(detect_native_root)"
  printf '%s\n' "$native_root/git-hooks"
}

detect_workflow_state_path() {
  if [ -n "${WORKFLOW_STATE_PATH:-}" ]; then
    printf '%s\n' "$WORKFLOW_STATE_PATH"
    return 0
  fi
  if [ -n "${STATE_PATH:-}" ]; then
    printf '%s\n' "$STATE_PATH"
    return 0
  fi
  native_root="$(detect_native_root)"
  printf '%s\n' "$native_root/workflow_state.json"
}
