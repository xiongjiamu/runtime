/**
 * Auto-memory directory resolver — platform-agnostic.
 *
 * Returns the platform's per-project agent-memory directory, or null if
 * the platform has no persistent agent-side memory (REPO-ONLY MODE).
 *
 * Consumers (some shipped in subsequent commits — sequencing libs-first):
 *   - hooks/claude-code/memory-sync-gate.cjs (PostToolUse: skip sync if null)
 *   - skill_templates/consolidate-memory/SKILL.md (skip op if null)
 *   - skill_templates/optimize-harness/SKILL.md Q1, Q6 (skip $AUTO scan if null)
 *   - skill_templates/lint-memory/SKILL.md Check 7 (trivially clean if null)
 *   - workflow/memory_sync_rule.md sync_memory function (no-op if null)
 *
 * Detection priority:
 *   1. CLAUDE_AUTO_MEMORY_DIR env var (explicit override; respects whatever
 *      the operator configured)
 *   2. Claude Code detection: CLAUDECODE=1 env var set by Claude Code at
 *      session start. This is the canonical signal — the agent IS running
 *      under Claude Code right now, not just "Claude Code is installed
 *      somewhere on this machine". Returns `~/.claude/projects/<slug>/memory`.
 *   3. (Future: other platform detections — OpenCode, Cursor, etc., when
 *      per-project agent memory conventions are documented)
 *   4. Default: return null (REPO-ONLY MODE; consumer treats all memory
 *      as repo-canonical, skips sync mechanism)
 *
 * Why env var over directory existence: `~/.claude/projects/` is a
 * machine-level install artifact. A workstation with Claude Code installed
 * but currently running a different agent (Cursor, plain prompt, OpenCode)
 * would have the directory present but should still be REPO-ONLY for that
 * session. CLAUDECODE=1 is set per-session by Claude Code itself, so it
 * accurately reflects the runtime context.
 *
 * Slug formula (Claude Code): process.cwd().replace(/[^a-zA-Z0-9]/g, '-')
 * — URL-safe convention. Matches what Claude Code creates as the per-
 * project directory name. Empirical verification recommended for paths
 * containing dots or dashes; the default is the URL-safe choice
 * consistent with all sibling slug callers in this harness.
 *
 * PORTING:
 *  - On Claude Code: works out of the box.
 *  - On Cursor / Aider / OpenCode / plain-prompt: returns null (REPO-ONLY
 *    MODE). All consumers handle null gracefully.
 *  - To override: set `CLAUDE_AUTO_MEMORY_DIR` env var to your platform's
 *    per-project memory path.
 *  - To add a new platform detection: insert a new branch BEFORE the
 *    "Default: REPO-ONLY MODE" return — detect platform via env signature
 *    or directory existence, then return the platform-specific path.
 */

'use strict';

const path = require('path');
const fs = require('fs');
const os = require('os');

/** Compute Claude Code's slug from a working directory path. */
function _claudeCodeSlug(cwd) {
  return cwd.replace(/[^a-zA-Z0-9]/g, '-');
}

/** Path to Claude Code's projects root (~/.claude/projects). */
function _claudeCodeProjectsRoot() {
  return path.join(os.homedir(), '.claude', 'projects');
}

/**
 * Resolve the platform's auto-memory directory for the current project.
 * @returns {string|null} absolute path, or null if no platform memory
 */
function getAutoMemoryDir() {
  // 1. Explicit env var override
  const envOverride = process.env.CLAUDE_AUTO_MEMORY_DIR;
  if (envOverride) return envOverride;

  // 2. Claude Code detection via CLAUDECODE env var (set per-session by
  //    Claude Code itself — distinguishes "running under Claude Code now"
  //    from "Claude Code merely installed on this machine")
  if (process.env.CLAUDECODE === '1') {
    const slug = _claudeCodeSlug(process.cwd());
    return path.join(_claudeCodeProjectsRoot(), slug, 'memory');
  }

  // 3. (Future platform detection branches go here)

  // 4. Default: REPO-ONLY MODE
  return null;
}

// ── CLI entry (for shell consumers to set $AUTO_MEM env var) ──
// Usage:
//   node auto-memory-path.cjs print
//     → prints absolute path on stdout (or empty + exit 0 if REPO-ONLY)
//
// Shell idiom:
//   AUTO_MEM=$(node hooks/lib/auto-memory-path.cjs print)
//   if [ -z "$AUTO_MEM" ]; then echo "REPO-ONLY mode"; fi
if (require.main === module) {
  const arg = process.argv[2];
  if (arg === 'print') {
    const dir = getAutoMemoryDir();
    if (dir) console.log(dir);
    process.exit(0);
  } else {
    console.error('Usage: node auto-memory-path.cjs print');
    process.exit(2);
  }
}

module.exports = { getAutoMemoryDir };
