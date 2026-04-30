#!/usr/bin/env node
/**
 * Memory Sync Gate — PostToolUse auto-sync of the canonical-memory mirror
 * so the user never has to hand-run sync_memory.
 *
 * Rule (per workflow/memory_sync_rule.md, classifier in
 * hooks/lib/memory-canonical.cjs):
 *   MEMORY.md, MEMORY_INDEX.md       → auto-canonical (auto-save writes here)
 *   feedback_*.md                    → auto-canonical
 *   lessons_learned*.md              → repo-canonical, sync-skipped
 *                                      (whole family — see SKIP_PREFIXES)
 *   everything else                  → repo-canonical (harness/human curated)
 *
 * On PostToolUse Edit|Write to a flat *.md under either memory directory:
 *   1. Classify edited side (auto or repo).
 *   2. Compute canonical side for that basename via memory-canonical.cjs.
 *   3. If edited side == canonical: cp canonical → mirror. Silent on success.
 *   4. If edited side != canonical: WRONG DIRECTION. Do NOT sync (would
 *      destroy the just-written content). Set state flag + warn. The agent
 *      must re-apply the edit to the canonical side. commit-gate HARD DENYs
 *      on the flag (if commit-gate is wired to consume the field).
 *
 * REPO-ONLY MODE: when the platform has no per-project agent memory
 * (auto-memory-path.cjs returns null), this hook no-ops on every call —
 * there is no AUTO side to sync to or from.
 *
 * Out of scope:
 *   - README.md (repo-only doc about memory/ — never synced)
 *   - Non-.md files
 *   - Files under subdirectories of memory/ (canonical set is flat;
 *     subdirs like memory_clusters/ are out of scope by design)
 *
 * State owned (declared in state.cjs DEFAULTS):
 *   memory_drift_files                  — array of {file, side, ts} drift entries
 *   memory_drift_wrong_direction        — bool mirror of head entry (legacy)
 *   memory_drift_file                   — basename of head entry (legacy)
 *   memory_drift_side                   — 'auto'|'repo' of head entry (legacy)
 *   memory_drift_ts                     — ISO timestamp of head entry (legacy)
 *   memory_last_sync_ts                 — ISO timestamp of last successful sync
 *
 * PORTING:
 *  - Claude Code: hooks register on PostToolUse with matcher Edit|Write|MultiEdit.
 *  - Other platforms: convert to your platform's post-write equivalent OR
 *    rely on the manual /sync-memory skill.
 *  - REPO-ONLY platforms: hook no-ops; safe to register or skip.
 */
const fs = require('fs');
const path = require('path');
const { updateState, readInput, emit } = require('./state.cjs');
const { canonicalSide } = require('../lib/memory-canonical.cjs');
const { getAutoMemoryDir } = require('../lib/auto-memory-path.cjs');

// Strip a single trailing path-separator if present — without this, an
// AUTO_DIR set via CLAUDE_AUTO_MEMORY_DIR with a trailing slash would
// produce a `path1//path2` prefix in classifyPath() that no real path
// matches, silently disabling the hook for the entire auto side.
function stripTrailingSep(p) {
  if (!p) return p;
  return p.length > 1 && p.endsWith(path.sep) ? p.slice(0, -1) : p;
}
const AUTO_DIR = stripTrailingSep(getAutoMemoryDir()); // null in REPO-ONLY MODE
const REPO_DIR = path.join(process.cwd(), 'memory');

// Files that live under memory/ but are NOT synced:
//   README.md          — repo-only explainer about the memory/ mirror
//   lessons_learned*   — repo-canonical AND mirror-NEVER-created
//                        (covers lessons_learned.md, lessons_learned_promoted.md,
//                        lessons_learned_archive.md, future variants)
//
// lessons_learned*.md returns 'repo' from canonicalSide() — that's the right
// answer to the canonical-side question — but the rule (memory_system.md
// §Canonical-Ownership Rule, table row "Repo | Not synced") says the mirror
// must never exist for the whole family. Skipping at classifyPath() makes
// the hook ignore these files entirely, matching the table.
const SKIP_BASENAMES = new Set(['README.md']);
const SKIP_PREFIXES = ['lessons_learned'];

function isSkipped(basename) {
  if (SKIP_BASENAMES.has(basename)) return true;
  for (const p of SKIP_PREFIXES) {
    if (basename.startsWith(p)) return true;
  }
  return false;
}

// Classify an edited file_path. Returns {basename, side} or null if the
// path is not a flat memory file we care about.
function classifyPath(fp) {
  if (!fp) return null;
  // Normalize: tool_input.file_path may be absolute or relative to cwd.
  const abs = path.isAbsolute(fp) ? fp : path.resolve(process.cwd(), fp);

  let side = null;
  let rel = null;
  if (AUTO_DIR && abs.startsWith(AUTO_DIR + path.sep)) {
    side = 'auto';
    rel = abs.slice(AUTO_DIR.length + 1);
  } else if (abs.startsWith(REPO_DIR + path.sep)) {
    side = 'repo';
    rel = abs.slice(REPO_DIR.length + 1);
  } else {
    return null;
  }

  // Must be a flat *.md file — no subdirectories. The canonical set is flat.
  if (rel.includes(path.sep)) return null;
  if (!rel.endsWith('.md')) return null;
  if (isSkipped(rel)) return null;

  return { basename: rel, side };
}

function syncCanonicalToMirror(basename, canonSide) {
  // AUTO_DIR null-safety: handlePostToolUse early-exits when AUTO_DIR is null
  // (REPO-ONLY MODE), so this function is only reached when AUTO_DIR is set.
  // The defensive `if (!src || !dst)` guard below is belt-and-suspenders for
  // any future caller path that bypasses that early-exit.
  const autoPath = AUTO_DIR ? path.join(AUTO_DIR, basename) : null;
  const repoPath = path.join(REPO_DIR, basename);
  const src = canonSide === 'auto' ? autoPath : repoPath;
  const dst = canonSide === 'auto' ? repoPath : autoPath;

  if (!src || !dst) return { ok: false, reason: 'AUTO_DIR unavailable (REPO-ONLY mode)' };
  if (!fs.existsSync(src)) return { ok: false, reason: 'canonical missing' };

  // Fast path: if mirror already byte-identical, skip write entirely.
  try {
    if (fs.existsSync(dst)) {
      const a = fs.readFileSync(src);
      const b = fs.readFileSync(dst);
      if (a.equals(b)) return { ok: true, noop: true };
    }
    const data = fs.readFileSync(src);
    fs.mkdirSync(path.dirname(dst), { recursive: true });
    fs.writeFileSync(dst, data);
    return { ok: true, noop: false };
  } catch (e) {
    return { ok: false, reason: e.message };
  }
}

// Keep the legacy scalar mirrors (_wrong_direction/_file/_side/_ts) in sync
// with the list-of-drifts. Scalars mirror memory_drift_files[0] so existing
// readers (commit-gate, telemetry) keep working while the list is the truth.
function syncLegacyScalars(state) {
  const head = (state.memory_drift_files || [])[0];
  if (head) {
    state.memory_drift_wrong_direction = true;
    state.memory_drift_file = head.file;
    state.memory_drift_side = head.side;
    state.memory_drift_ts = head.ts;
  } else {
    state.memory_drift_wrong_direction = false;
    state.memory_drift_file = null;
    state.memory_drift_side = null;
    state.memory_drift_ts = null;
  }
}

function handlePostToolUse(input) {
  // REPO-ONLY MODE: no auto-memory dir → no sync direction → nothing to do.
  // Without this guard, classifyPath would still match repo-side edits but
  // there is no canonical-vs-mirror distinction to enforce.
  if (!AUTO_DIR) return;

  // MultiEdit produces the same final file content as a series of Edits, and
  // PostToolUse fires once with file_path in tool_input — handle it the same
  // way. NotebookEdit and other write-shaped tools are intentionally NOT
  // covered (they don't target memory/*.md).
  const tool = input.tool_name || '';
  if (tool !== 'Edit' && tool !== 'Write' && tool !== 'MultiEdit') return;

  let toolInput = input.tool_input || {};
  if (typeof toolInput === 'string') {
    try { toolInput = JSON.parse(toolInput); } catch { toolInput = {}; }
  }
  const fp = toolInput.file_path || '';
  const info = classifyPath(fp);
  if (!info) return;

  const canonSide = canonicalSide(info.basename);
  if (info.side === canonSide) {
    // Safe edit: canonical side was written. Push to mirror.
    const result = syncCanonicalToMirror(info.basename, canonSide);
    if (result.ok) {
      // Self-heal: remove the drift entry for THIS file from the list, even
      // if the mirror was already byte-identical (noop). The documented
      // recovery path — "re-apply the edit to the canonical side" — often
      // lands identical content because the agent already copied it. Gating
      // debt-clearing on !noop would leave commit-gate blocking forever.
      // Other outstanding drifts on OTHER files remain in the list.
      let clearedOne = false;
      let remainingDrifts = [];
      updateState(state => {
        // Normalize: older state files may predate the list field.
        if (!Array.isArray(state.memory_drift_files)) state.memory_drift_files = [];
        const before = state.memory_drift_files.length;
        state.memory_drift_files = state.memory_drift_files.filter(
          d => d.file !== info.basename
        );
        clearedOne = state.memory_drift_files.length < before;
        syncLegacyScalars(state);
        if (!result.noop) {
          state.memory_last_sync_ts = new Date().toISOString();
        }
        remainingDrifts = [...state.memory_drift_files];
      });
      if (!result.noop) {
        let msg = `[Workflow] OK Memory Sync: ${info.basename} (${canonSide}-canonical) -> mirror.`;
        if (remainingDrifts.length > 0) {
          msg += `\n  Drift debt still active for: ` +
            remainingDrifts.map(d => d.file).join(', ');
        } else if (clearedOne) {
          msg += `\n  All drift debt cleared.`;
        }
        emit(msg);
      } else if (clearedOne && remainingDrifts.length === 0) {
        emit(
          `[Workflow] OK Memory Sync: drift debt cleared for ${info.basename} ` +
            `(mirror already identical).`
        );
      }
    } else {
      emit(
        `[Workflow] WARN Memory Sync: ${info.basename} sync FAILED -- ${result.reason}. ` +
          `Run /lint-memory mirror to diagnose.`
      );
    }
    return;
  }

  // Wrong direction: edit landed on the non-canonical side. Do NOT overwrite
  // the just-written content (data loss). Append (or refresh) the drift
  // entry for this file; prior drifts on other files stay in the list.
  const now = new Date().toISOString();
  let driftFiles = [];
  updateState(state => {
    if (!Array.isArray(state.memory_drift_files)) state.memory_drift_files = [];
    state.memory_drift_files = state.memory_drift_files.filter(
      d => d.file !== info.basename
    );
    state.memory_drift_files.push({ file: info.basename, side: info.side, ts: now });
    syncLegacyScalars(state);
    driftFiles = [...state.memory_drift_files];
  });

  const canonLocation =
    canonSide === 'auto'
      ? `<auto-memory>/${info.basename}`
      : `memory/${info.basename}`;
  const editedLocation =
    info.side === 'auto'
      ? `<auto-memory>/${info.basename}`
      : `memory/${info.basename}`;

  const othersLine = driftFiles.length > 1
    ? `\n  Outstanding drifts on other files: ` +
        driftFiles
          .filter(d => d.file !== info.basename)
          .map(d => d.file)
          .join(', ')
    : '';

  emit(
    `[Workflow] WARN Memory Sync Gate: WRONG-DIRECTION edit detected.\n` +
      `  File: ${info.basename}\n` +
      `  Edited: ${editedLocation} (${info.side} side)\n` +
      `  Canonical: ${canonLocation} (${canonSide} side)` + othersLine + `\n` +
      `Per workflow/memory_sync_rule.md, ${info.basename} is ${canonSide}-canonical. ` +
      `The edit landed on the mirror side and was NOT auto-synced\n` +
      `(silent sync would overwrite your change).\n` +
      `Fix: copy the new content to the canonical side, then delete this debt:\n` +
      `  1. Re-apply the edit to ${canonLocation}\n` +
      `  2. PostToolUse on the canonical side will auto-sync and clear the debt.\n` +
      `commit-gate (if wired) will HARD DENY git commit until this is resolved.`
  );
}

function main() {
  const input = readInput();
  const event = input.hook_event_name || '';
  if (event !== 'PostToolUse') return;
  handlePostToolUse(input);
}

try {
  main();
} catch (e) {
  console.error('memory-sync-gate error:', e.message);
}
