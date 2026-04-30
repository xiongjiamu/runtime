#!/usr/bin/env node
// Skill Gate — skill-first nudge + skill_in_progress tracking
// Platform: Claude Code (.claude/hooks/workflow/)
//
// PROBLEM THIS SOLVES:
// After context compaction, the agent often forgets which skill owns a
// workload and reconstructs the steps ad-hoc — missing required setup
// (env vars, log capture, verification). The skill is the canonical scope
// (e.g., /test-perf confirm runs ALL workloads, not just one). This gate
// catches the "about to run a skill-owned action without invoking the
// skill" mistake at the action site, not after.
//
// HOW IT WORKS:
//   1. PreToolUse Bash — match the command against SKILL_MAP. If it matches
//      and no relevant skill is currently in progress (or recently invoked
//      within the in-skill window), DENY with a pointer to the right skill.
//      Pure diagnostic reads (cat/tail/grep/ls/etc.) bypass the gate via
//      isDiagnosticRead — skills don't own pokes at log files.
//   2. PreToolUse Skill — stamp last_skill_name + last_skill_ts so the next
//      Bash within the in-skill window is NOT blocked.
//   3. PostToolUse Skill — clear skill_in_progress flag (last_skill_ts
//      persists for the window).
//
// FOR NON-CLAUDE-CODE PLATFORMS:
// Most platforms don't have Skill events. The equivalent is a wrapper script
// (e.g., `bin/test-perf`) that records its own invocation, paired with a
// pre-commit lint that flags ad-hoc commands matching SKILL_MAP. See
// hooks/docs/porting_guide.md §"Skill-first guard" for per-platform mapping.
//
// PORTING INSTRUCTIONS (this file):
// 1. Edit SKILL_MAP for your project. Each entry binds a command pattern to
//    the skill that should own it. Examples below cover the universal cases
//    (git commit, generic test runners) — add project-specific patterns:
//    deploy commands, perf benchmarks, system-test launchers, etc.
// 2. Adjust IN_SKILL_WINDOW_MS if 30 min doesn't fit your workflow. Too
//    short and the agent gets blocked between skill steps; too long and a
//    stale skill-window suppresses legitimate gates.
// 3. The `remote: true` flag scopes a pattern to commands that go through
//    your remote-execution wrapper (see REMOTE_WRAPPER_RE below).
//    If your project doesn't have remote execution, drop the flag and
//    simplify the matcher.

const { readState, updateState, readInput, deny, isDiagnosticRead, isWorkflowPaused } = require('./state.cjs');

// ─────────────────────────────────────────────────────────────────────────────
// SKILL_MAP — pattern → skill binding
// `pattern` matches the Bash command. `skill` is the user-facing skill name
// (with leading slash). `remote: true` means the pattern only fires when the
// command also matches the remote-execution wrapper.
//
// Order matters — first match wins. Put more specific patterns before more
// general ones.
// ─────────────────────────────────────────────────────────────────────────────
const SKILL_MAP = [
  // Universal — applies to almost every project
  { pattern: /^\s*git\s+commit(\s|$)/, skill: '/commit', remote: false },

  // Generic test runners — adapt the regex to your test command
  { pattern: /\b(pytest|jest|cargo\s+test|go\s+test|npm\s+test|ctest)\b/, skill: '/test-unit', remote: false },

  // Project-specific examples (REPLACE — these are placeholders):
  // { pattern: /\b(?:cmake|make|build)\b.*\b(?:package|install)\b/, skill: '/deploy-remote build', remote: true },
  // { pattern: /\bintegration_test\b|\bsmoke_test\b/,               skill: '/test integration smoke', remote: true },
  // { pattern: /_bench\b|--profile|PERF_BASELINE/,                  skill: '/test-perf confirm', remote: true },
];

// Remote-execution wrapper detection. MUST be adapted to your project's
// remote command. Common forms:
//   - Plain ssh:         /\bssh\s+\S+/
//   - kubectl exec:      /\bkubectl\s+exec\b/
//   - docker exec:       /\bdocker\s+exec\b/
//   - Project wrapper:   /\bbin\/remote\b/  or  /python3\s+scripts\/remote\.py/
// Default: no-match pattern (no command is classified as remote), which is the
// safe/generic choice — projects without a remote tier aren't affected, and
// projects with one must adapt this regex before the `remote: true` branch
// in SKILL_MAP fires. Delete REMOTE_WRAPPER_RE + the `remote: true` branch
// entirely if your project has no remote-execution tier.
const REMOTE_WRAPPER_RE = /(?!)/; // matches nothing — adapt per project

// In-skill window: a Skill invocation marks the next N minutes as "in-skill"
// because the skill's actual WORK (Bash/Edit) happens AFTER the Skill tool
// returns. Without a window, every Bash inside a skill body would be blocked.
const IN_SKILL_WINDOW_MS = 30 * 60 * 1000; // 30 minutes

function main() {
  const input = readInput();
  const event = input.hook_event_name || '';
  const tool = input.tool_name || '';
  let toolInput = input.tool_input || {};
  if (typeof toolInput === 'string') {
    try { toolInput = JSON.parse(toolInput); } catch { toolInput = {}; }
  }
  const state = readState();

  const now = Date.now();
  const lastSkillTs = state.last_skill_ts ? Date.parse(state.last_skill_ts) : 0;
  const withinWindow = lastSkillTs && (now - lastSkillTs) < IN_SKILL_WINDOW_MS;
  const lastSkillName = state.last_skill_name || '';

  // ── PreToolUse Bash: skill-first hard block ──
  if (event === 'PreToolUse' && tool === 'Bash') {
    if (isWorkflowPaused(state)) return;

    const cmd = toolInput.command || '';

    // Diagnostic reads (cat/tail/grep/ls/ps) bypass skill enforcement entirely.
    // Skills own WORKLOADS (deploy, test runs, perf sweeps); they do NOT own
    // pokes like "cat the log the prior run wrote" or "ps aux | grep ...".
    // Without this check, any log path containing a binary name from SKILL_MAP
    // would force a skill invocation to do something skills don't actually cover.
    if (isDiagnosticRead(cmd)) return;

    const isRemote = REMOTE_WRAPPER_RE.test(cmd);
    const match = SKILL_MAP.find(s => s.pattern.test(cmd) && (s.remote ? isRemote : !isRemote));
    if (!match) return;

    // Check whether the active/recent skill is RELEVANT to the matched command.
    // A /resume or /deploy-remote window should NOT suppress /test-perf blocks.
    // Normalize both sides: lowercase + collapse hyphens/spaces so
    // "test-integration smoke" matches "test integration smoke".
    const matchCategory = match.skill.replace(/^\//, '');
    const normalize = s => s.toLowerCase().replace(/[-\s]+/g, ' ').trim();
    const normMatch = normalize(matchCategory);
    const normLast = normalize(lastSkillName);
    const isRelevantSkill = withinWindow && normLast &&
      (normLast === normMatch || normMatch.startsWith(normLast) || normLast.startsWith(normMatch));
    const activeSkillRelevant = state.skill_in_progress && normLast &&
      (normLast === normMatch || normMatch.startsWith(normLast) || normLast.startsWith(normMatch));
    // review_in_progress exempts ONLY /review-matched commands, not every
    // mapped command. Scoping this is critical: review_in_progress can stay
    // true if a review was abandoned before proof-mint (review-gate.cjs is
    // the sole clearer). Using it as a blanket exemption would let an
    // abandoned review disable skill-first enforcement for unrelated
    // operations like `git commit` and `pytest`.
    const reviewCovers = state.review_in_progress && normMatch === 'review';
    const skillCoversThis = reviewCovers || activeSkillRelevant || isRelevantSkill;

    if (!skillCoversThis) {
      deny(
        `[Skill-first HARD BLOCK] This is a ${match.skill} operation. ` +
        `Invoke the skill via the Skill tool — skills own full scope (all workloads, ` +
        `all validation, log capture, verification). Running ad-hoc misses required ` +
        `steps (e.g. perf confirm = all workloads, not just one). ` +
        `If you genuinely need to reproduce ONE specific command for debugging, ` +
        `tell the user why — they can approve the bypass.`
      );
    }
    return;
  }

  // ── PreToolUse Skill: stamp timestamp (persists in window after Skill returns) ──
  if (event === 'PreToolUse' && tool === 'Skill') {
    // Store skill + first arg for scoped window checks (e.g. "test smoke" not just "test")
    const skillName = String(toolInput.skill || '');
    const skillArgs = String(toolInput.args || '');
    const lastSkillName = skillArgs ? `${skillName} ${skillArgs.split(' ')[0]}` : skillName;
    updateState(next => {
      next.skill_in_progress = true;
      next.last_skill_ts = new Date().toISOString();
      next.last_skill_name = lastSkillName;
      if (/review/.test(skillName)) next.review_in_progress = true;
    });
    return;
  }

  // ── PostToolUse Skill/Agent: clear skill_in_progress (last_skill_ts persists) ──
  //
  // NOTE on review_in_progress: do NOT clear it here. The Skill tool returns
  // as soon as the skill's instructions are loaded; the actual review work
  // (Bash `codex review`, the proof-mint command, Edit/Write for fixes) runs
  // in the main conversation AFTER the Skill tool returns. review-gate.cjs
  // uses `state.review_in_progress` to recognize the proof-mint command as
  // part of an active review — clearing it here would make the review's own
  // proof-mint fail the `isProofMint` check and block on the review gate.
  // review-gate.cjs is the sole owner of the review_in_progress lifecycle:
  // it clears when a proof is found or a clean verdict lands. If the user
  // abandons a review mid-way, re-invoking /review re-sets the flag and the
  // state converges — the flag being "stale" for a skipped review only
  // affects the skill-first advisory warning, not commit-gate enforcement.
  if (event === 'PostToolUse' && (tool === 'Skill' || tool === 'Agent')) {
    updateState(next => {
      next.skill_in_progress = false;
    });
    return;
  }
}

try { main(); } catch (e) { console.error('skill-presence-block error:', e.message); }
