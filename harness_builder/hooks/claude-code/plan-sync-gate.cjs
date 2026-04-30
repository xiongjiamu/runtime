#!/usr/bin/env node
// Plan Sync Gate — enforce "plan file in sync with conversation before action"
// Platform: Claude Code (.claude/hooks/workflow/)
//
// PROBLEM THIS SOLVES:
// The user pivots a milestone mid-stream ("park the training, switch to
// cleanup"). New scope lands in a sidecar file (backlog notes, session log)
// but the canonical plan README stays stale ("Phase 5 RUNNING") for sessions
// after that referenced phase is dead. Source edits accumulate against an
// out-of-date plan. By the time anyone notices, the plan is fiction.
//
// HOW THIS GATE WORKS:
//   1. UserPromptSubmit — scan user message for pivot keywords. If detected,
//      set plan_pivot_pending = true with the phrase that triggered it.
//   2. PreToolUse Edit|Write on a guarded source path — if pivot debt is
//      pending, DENY with instructions to update the governing plan README
//      first. Test subtree is exempt.
//   3. PostToolUse Edit|Write on a plan README — clear pivot debt. Sidecar
//      files (notes, logs, backlogs) do NOT clear it.
//   4. Bash detection (snapshot-then-diff): pre-Bash snapshots guarded
//      filesystem paths, post-Bash diffs to detect actual file changes —
//      works for sed, tee, cp, python heredocs, git apply, etc. without any
//      regex parsing of the command line or child-process git dependency.
//
// FOR NON-CLAUDE-CODE PLATFORMS:
// Most platforms don't have UserPromptSubmit hooks. The closest equivalent
// is a CI lint that scans the latest user-message log for pivot phrases and
// fails the next push if a guarded source file changed without the plan
// README also changing in the same range. See hooks/docs/porting_guide.md
// §"Plan-sync gate" for the per-platform mapping.
//
// PORTING INSTRUCTIONS (this file, CC-specific):
// 1. Set SOURCE_PATH to the regex matching your project's invariant-bearing
//    source tree (e.g., /^src\//, or /^lib\//). Tests are exempt by default.
// 2. Set PLAN_PATH to the regex matching your project's plan README files.
//    The capture group should grab the plan identifier (e.g., M<N>, v<N>).
// 3. Set GUARDED_DIRS to the list of directories whose changes you want to
//    track for the snapshot-then-diff Bash detection (snapshot is bounded
//    to these — keep the list small for speed).
// 4. Tune PIVOT_PATTERNS for your project's vocabulary. The defaults err
//    toward TIGHT matches (multi-word phrases over single keywords) — false
//    positives force unnecessary plan edits, false negatives are recoverable
//    by the next pivot statement.
// 5. If your project doesn't use milestone numbering (M\d+, v\d+, etc.),
//    set PLAN_PATH so the capture group matches whatever scopes a plan
//    (subdirectory name, feature flag, etc.) and adjust extractPivotMilestone.
//
// DESIGN PRINCIPLE — filesystem snapshot-then-diff over regex:
// Earlier versions of this gate parsed Bash commands with regex to predict
// which writes would land. That's structurally fragile — every write method
// (sed, awk, python, tee, heredoc, git apply) needed its own pattern, and
// one missing pattern silently disabled the gate. The filesystem snapshot
// observes the EFFECT of the command, not the command itself, so it catches
// every write method with zero regex and without spawning git from a runtime
// hook.

const path = require('path');
const fs = require('fs');
const crypto = require('crypto');
const { readState, updateState, readInput, emit, deny, isWorkflowPaused } = require('./state.cjs');

// ─────────────────────────────────────────────────────────────────────────────
// PROJECT CONFIG — edit these for your project
// ─────────────────────────────────────────────────────────────────────────────

// Source tree whose edits are gated. Match invariant-bearing code, not docs.
// Prefix-anchored with (?:^|\/) so absolute paths (Claude Code's typical Edit
// file_path shape, e.g. /home/user/proj/src/foo.cc) match as well as
// relative ones. A bare /^src\// would silently no-op on Edit/Write against
// absolute paths — prefix-anchor is required for both shapes.
const SOURCE_PATH = /(?:^|\/)src\//;

// Source file extensions. Add/remove for your language(s).
const SOURCE_EXT = /\.(cc|cpp|c|h|hpp|cxx|py|ts|js|go|rs|java)$/;

// Tests are exempt from the gate (plan-sync is for invariant code).
const TEST_PATH = /(?:^|\/)test(s)?\//;

// Plan README. Capture group = the plan identifier (M1, v2, alpha, etc.).
// Same (?:^|\/) prefix anchor as SOURCE_PATH for absolute-path compatibility.
// Default: `plans/<id>/README.md`. This is a GENERIC placeholder — adopt it
// verbatim if your project uses that layout.
//
// PORTING: if your project stores plan READMEs elsewhere (e.g., under a
// different top-level directory, or nested inside a dev-notes tree), replace
// this regex and the matching entry in GUARDED_DIRS below with your actual
// layout. Do NOT extend the default regex here to cover every possible
// nesting — keep the hook generic, and let each project's PORTING step
// encode its own convention.
const PLAN_PATH = /(?:^|\/)plans\/([^/]+)\/README\.md$/;

// Directories the snapshot-then-diff Bash detection observes. Keep this
// SMALL — every guarded file gets read+hashed on each pre/post snapshot.
// PORTING: must mirror the plan directory used by PLAN_PATH above.
const GUARDED_DIRS = [
  'src/',
  'plans/',
];

// ─────────────────────────────────────────────────────────────────────────────
// PIVOT KEYWORD PATTERNS
// Each entry is [regex, label]. Case-insensitive.
//
// Tightening notes:
//   * Drop pronoun objects ("it", "this", "that") — too much casual speech.
//   * Drop vague nouns ("approach", "direction", "focus", "goal") — hit by
//     design exploration. A plan-scope pivot requires a plan-scoped noun.
//   * Replace `(?:the\s+)?` with `(?:\w+\s+){0,2}` so "park THIS milestone"
//     and "abandon OUR training" fire (0–2 intervening words).
//   * Past tense matters: "we pivoted M<N>", "abandoned the plan",
//     "dropped this milestone" all describe a scope change that already
//     happened — every verb alternation includes `ed`.
// ─────────────────────────────────────────────────────────────────────────────
const PIVOT_PATTERNS = [
  // Direct pivot verbs (always intentional)
  [/\blet'?s\s+pivot\b/i,                                                                   "let's pivot"],
  [/\bwe\s+(?:are\s+|have\s+|already\s+)?pivot(?:ed|ing)?\b/i,                              "we pivot(ed)"],
  [/\bpivot(?:ed|ing)?\s+(?:\w+\s+){0,2}M\d+\b/i,                                           "pivot(ed) M<N>"],
  [/\bpivot(?:ed|ing)?\s+(?:to|scope|plan|the\s+plan|the\s+milestone)\b/i,                  "pivot(ed) to/scope/plan"],
  // Parking/abandoning/shelving/dropping — require plan-scoped noun
  [/\bpark(?:ed|ing)?\s+(?:\w+\s+){0,2}(?:work|milestone|phase|task|run)\b/i,               "park(ed) <work>"],
  [/\babandon(?:ed|ing)?\s+(?:\w+\s+){0,2}(?:plan|milestone|phase|task)\b/i,                "abandon(ed) <plan>"],
  [/\bshelv(?:e|ed|ing)\s+(?:\w+\s+){0,2}(?:plan|milestone|phase|work|task)\b/i,            "shelve(d) <work>"],
  [/\bdrop(?:ped|ping)?\s+(?:\w+\s+){0,2}(?:plan|milestone|phase|task)\b/i,                 "drop(ped) <work>"],
  // Switching/changing — ONLY plan/milestone (scope/phase/track too generic)
  [/\bswitch(?:ed|ing)?\s+(?:\w+\s+){0,2}(?:plan|milestone)\b/i,                            "switch(ed) <plan>"],
  [/\b(?:changed|change)\s+(?:\w+\s+){0,2}(?:plan|milestone)\b/i,                           "change(d) <plan>"],
  [/\bnew\s+(?:M\d+\s+plan|master\s+plan|milestone\s+plan)\b/i,                             "new milestone plan"],
  // Explicit replan — require plan-scoped anchor
  [/\breplan\s+(?:\w+\s+){0,2}(?:M\d+|milestone|master\s+plan|scope)\b/i,                   "replan <plan>"],
  [/\binstead\s+of\s+(?:\w+\s+){0,2}(?:plan|milestone)\b/i,                                 "instead of <plan>"],
  // Retrospective — plan-update signal
  [/\bmilestone\s+plan\s+should\b/i,                                                        "milestone plan should"],
];

// ─────────────────────────────────────────────────────────────────────────────
// HELPERS
// ─────────────────────────────────────────────────────────────────────────────

function shouldSnapshotFile(rel) {
  if (!rel) return false;
  return GUARDED_DIRS.some(dir => rel === dir.replace(/\/$/, '') || rel.startsWith(dir));
}

function walkFiles(dir, out) {
  let entries;
  try {
    entries = fs.readdirSync(dir, { withFileTypes: true });
  } catch {
    return;
  }
  for (const entry of entries) {
    if (entry.name === '.git') continue;
    const full = path.join(dir, entry.name);
    if (entry.isDirectory()) {
      walkFiles(full, out);
    } else if (entry.isFile()) {
      out.push(full);
    }
  }
}

// Snapshot the filesystem state of guarded paths. Returns JSON-encoded map
// { "path": "sha1-of-content" | "unreadable" }.
//
// SHA-1 of file bytes catches content-preserving shape-changing edits (e.g.
// `sed -i 's/foo/bar/'` leaves line count equal — numstat would miss it).
// This intentionally does NOT spawn git from the runtime hook. Commit-time
// native git gates remain the local commit enforcement layer; this hook is a
// low-latency nudge and state tracker.
function snapshotGuardedPaths() {
  try {
    const map = {};
    const files = [];
    for (const guardedDir of GUARDED_DIRS) {
      walkFiles(path.join(process.cwd(), guardedDir), files);
    }
    for (const full of files) {
      const rel = path.relative(process.cwd(), full).split(path.sep).join('/');
      if (!shouldSnapshotFile(rel)) continue;
      try {
        const buf = fs.readFileSync(full);
        map[rel] = 'sha1:' + crypto.createHash('sha1').update(buf).digest('hex');
      } catch {
        map[rel] = 'unreadable';
      }
    }
    return JSON.stringify(map);
  } catch {
    return null;
  }
}

// Pivot-scoped milestone extraction. A generic prompt.match(/M\d+/) grabs
// the first milestone anywhere in the message, so "M<A> is done; let's pivot
// M<B> to cleanup" captures M<A> and blocks the wrong plan edit forever.
// Restrict the search to the matched pivot phrase or the 80-char window
// after it (up to next sentence boundary).
function extractPivotMilestone(prompt, pivotMatch) {
  const inside = pivotMatch.match(/\bM(\d+)\b/);
  if (inside) return `M${inside[1]}`;
  const idx = prompt.indexOf(pivotMatch);
  if (idx < 0) return null;
  const after = prompt.slice(idx + pivotMatch.length, idx + pivotMatch.length + 80);
  const bound = after.search(/[.;!?\n]/);
  const window = bound >= 0 ? after.slice(0, bound) : after;
  const m = window.match(/\bM(\d+)\b/);
  return m ? `M${m[1]}` : null;
}

function detectPivot(text) {
  if (!text || typeof text !== 'string') return null;
  for (const [re, label] of PIVOT_PATTERNS) {
    const m = text.match(re);
    if (m) return { label, match: m[0] };
  }
  return null;
}

// ─────────────────────────────────────────────────────────────────────────────
// EVENT HANDLERS
// ─────────────────────────────────────────────────────────────────────────────

function handleUserPromptSubmit(input) {
  const prompt = input.prompt || input.user_message || input.message || '';
  const hit = detectPivot(prompt);
  if (!hit) return;

  const milestone = extractPivotMilestone(prompt, hit.match);

  updateState(state => {
    state.plan_pivot_pending = true;
    state.plan_pivot_keyword = hit.match;
    state.plan_pivot_ts = new Date().toISOString();
    state.plan_pivot_milestone = milestone;
  });

  emit(
    `[Workflow] WARN Plan Sync Gate: pivot phrase detected — "${hit.match}".\n` +
      `Before any Edit/Write to guarded source, update the governing plan README\n` +
      `so it reflects the new scope (Context, Status, affected phases).\n` +
      `Debt clears automatically on PostToolUse Edit|Write to that README.\n` +
      `Sidecar files (notes, session log, backlog) do NOT clear it.`
  );
}

function handlePreToolUse(input) {
  const tool = input.tool_name || '';
  if (tool !== 'Edit' && tool !== 'Write' && tool !== 'MultiEdit') return;

  let toolInput = input.tool_input || {};
  if (typeof toolInput === 'string') {
    try { toolInput = JSON.parse(toolInput); } catch { toolInput = {}; }
  }
  const fp = toolInput.file_path || '';
  if (!fp) return;

  // Scope: block ONLY guarded source edits. Docs, tests, plan files, notes,
  // memory — all pass through. The point is to force plan-sync before the
  // canonical invariant-bearing code is changed, not to harass the agent
  // while it's writing the plan update itself.
  if (!SOURCE_EXT.test(fp)) return;
  if (!SOURCE_PATH.test(fp)) return;
  if (TEST_PATH.test(fp)) return;

  const state = readState();
  if (!state.plan_pivot_pending) return;
  if (isWorkflowPaused(state)) return;

  deny(
    `Plan Sync Gate: source Edit to ${path.basename(fp)} BLOCKED.\n\n` +
      `Pivot phrase detected in user message: "${state.plan_pivot_keyword}"\n` +
      `Detected at: ${state.plan_pivot_ts}\n\n` +
      `The conversation changed scope but the canonical plan file was not updated.\n` +
      `Before editing source: update the plan README so §Context, §Status, and\n` +
      `affected phases reflect the new scope. Surgical edit or rewrite —\n` +
      `whichever preserves info better. Sidecar files (backlog, session log,\n` +
      `captain's log) do NOT clear this gate. Only a plan README clears it.\n\n` +
      `Gate clears automatically on the next PostToolUse Edit|Write to a\n` +
      `plan README file.`
  );
}

function handlePreToolUseBash(input) {
  if (input.tool_name !== 'Bash') return;
  const state = readState();
  if (!state.plan_pivot_pending) return;
  if (isWorkflowPaused(state)) return;

  // Snapshot guarded paths BEFORE the command runs. PostToolUse will diff
  // against this to detect actual file changes — no regex parsing needed.
  const snapshot = snapshotGuardedPaths();
  if (snapshot !== null) {
    updateState(next => {
      if (!next.plan_pivot_pending) return;
      next.plan_pivot_git_snapshot = snapshot;
    });
  }
}

function handlePostToolUse(input) {
  const tool = input.tool_name || '';
  if (tool !== 'Edit' && tool !== 'Write' && tool !== 'MultiEdit') return;

  let toolInput = input.tool_input || {};
  if (typeof toolInput === 'string') {
    try { toolInput = JSON.parse(toolInput); } catch { toolInput = {}; }
  }
  const fp = toolInput.file_path || '';
  if (!fp) return;
  const planMatch = fp.match(PLAN_PATH);
  if (!planMatch) return;
  const editedMilestone = planMatch[1];

  let pendingMilestone = null;
  let clearedPhrase = null;
  let cleared = false;
  updateState(state => {
    if (!state.plan_pivot_pending) return;
    pendingMilestone = state.plan_pivot_milestone;

    // Milestone-scoped clear: if the pivot captured a milestone, require the
    // cleared README to match. Incidental edits to sibling milestones do NOT
    // drop the debt. If no milestone was captured, any plan README clears it
    // (best-effort fallback — ambiguous state, prefer progress).
    if (state.plan_pivot_milestone && editedMilestone !== state.plan_pivot_milestone) return;

    clearedPhrase = state.plan_pivot_keyword || '(unknown)';
    state.plan_pivot_pending = false;
    state.plan_pivot_keyword = null;
    state.plan_pivot_ts = null;
    state.plan_pivot_milestone = null;
    cleared = true;
  });
  if (pendingMilestone && editedMilestone !== pendingMilestone) {
    emit(
      `[Workflow] Plan Sync Gate: edit to ${editedMilestone} README noted, but ` +
        `pending pivot is for ${pendingMilestone}. Debt still active.`
    );
    return;
  }
  if (!cleared) return;

  emit(
    `[Workflow] OK Plan Sync Gate: plan file updated (${path.basename(fp)}). ` +
      `Pivot debt ("${clearedPhrase}") cleared. Source edits unblocked.`
  );
}

function handlePostToolUseBash(input) {
  if (input.tool_name !== 'Bash') return;
  let previousSnapshot = null;
  let pendingKeyword = null;
  let pendingMilestone = null;
  let hadPending = false;
  updateState(state => {
    if (!state.plan_pivot_pending) return;
    if (isWorkflowPaused(state)) return;
    hadPending = true;
    previousSnapshot = state.plan_pivot_git_snapshot;
    pendingKeyword = state.plan_pivot_keyword;
    pendingMilestone = state.plan_pivot_milestone;
    state.plan_pivot_git_snapshot = null;
  });
  if (!hadPending) return;

  const current = snapshotGuardedPaths();
  if (current === null) return;

  let prevMap = {};
  try { prevMap = JSON.parse(previousSnapshot || '{}'); } catch { prevMap = {}; }
  let currMap = {};
  try { currMap = JSON.parse(current); } catch { currMap = {}; }

  // Iterate the UNION of prev+curr keys. Iterating currMap alone misses
  // deletions; presence-in-prev / absence-in-curr still means the filesystem
  // changed and should be classified.
  const changedFiles = [];
  const unionKeys = new Set([...Object.keys(prevMap), ...Object.keys(currMap)]);
  for (const file of unionKeys) {
    if (prevMap[file] !== currMap[file]) changedFiles.push(file);
  }

  if (changedFiles.length === 0) {
    return;
  }

  const srcChanges = [];
  const readmeChanges = [];
  for (const file of changedFiles) {
    if (SOURCE_PATH.test(file) && SOURCE_EXT.test(file) && !TEST_PATH.test(file)) {
      srcChanges.push(file);
    }
    const planMatch = file.match(PLAN_PATH);
    if (planMatch) readmeChanges.push({ file, milestone: planMatch[1] });
  }

  if (srcChanges.length > 0) {
    emit(
      `[Workflow] WARN Plan Sync Gate: Bash command modified guarded source under pivot debt:\n` +
        srcChanges.map(f => `  ${f}`).join('\n') + '\n\n' +
        `Pivot phrase: "${pendingKeyword}"\n` +
        `The plan file is out of sync with the conversation scope.\n` +
        `Update the governing plan README BEFORE any further source edits.`
    );
    return;
  }

  if (readmeChanges.length > 0) {
    const { milestone: editedMilestone } = readmeChanges[0];
    if (pendingMilestone && editedMilestone !== pendingMilestone) {
      emit(
        `[Workflow] Plan Sync Gate: bash edit to ${editedMilestone} README noted, but ` +
          `pending pivot is for ${pendingMilestone}. Debt still active.`
      );
      return;
    }

    const clearedPhrase = pendingKeyword || '(unknown)';
    let cleared = false;
    updateState(state => {
      if (!state.plan_pivot_pending) return;
      if (state.plan_pivot_milestone && editedMilestone !== state.plan_pivot_milestone) return;
      state.plan_pivot_pending = false;
      state.plan_pivot_keyword = null;
      state.plan_pivot_ts = null;
      state.plan_pivot_milestone = null;
      cleared = true;
    });
    if (!cleared) return;

    emit(
      `[Workflow] OK Plan Sync Gate: plan file updated via bash (${editedMilestone}). ` +
        `Pivot debt ("${clearedPhrase}") cleared. Source edits unblocked.`
    );
    return;
  }
}

function main() {
  const input = readInput();
  const event = input.hook_event_name || '';
  const tool = input.tool_name || '';

  if (event === 'UserPromptSubmit') return handleUserPromptSubmit(input);
  if (event === 'PreToolUse') {
    if (tool === 'Bash') return handlePreToolUseBash(input);
    return handlePreToolUse(input);
  }
  if (event === 'PostToolUse') {
    if (tool === 'Bash') return handlePostToolUseBash(input);
    return handlePostToolUse(input);
  }
}

try {
  main();
} catch (e) {
  console.error('plan-sync-gate error:', e.message);
}
