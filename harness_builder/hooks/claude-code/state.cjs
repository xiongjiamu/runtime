// State helper for workflow hooks
// Platform: Claude Code (.claude/hooks/workflow/)
//
// Use updateState(mutator) for new read-modify-write paths. It holds the
// checkout-local lock across read + mutation + atomic rename. writeState()
// preserves the legacy API and writes atomically, but callers that read first
// and write later can still lose concurrent updates.
//
// FOR NON-CLAUDE-CODE PLATFORMS:
// State persistence here exists because PreToolUse hooks need to remember
// across tool calls within a session. On platforms without PreToolUse-style
// hooks, the equivalent state lives in CI artifacts or per-checkout files
// the git pre-commit hook reads. See hooks/docs/porting_guide.md.
//
// PORTING INSTRUCTIONS (this file, CC-specific):
// 1. Adjust STATE_PATH if your project uses a different location. This is
//    necessary but not sufficient when porting away from Claude Code: also
//    audit every copied helper/skill/gate for proof, bypass-token, snapshot,
//    settings, and command paths that still point at the reference platform.
// 2. Add project-specific state fields to DEFAULT_STATE
// 3. The helper functions at the bottom (reconcileWithGit, isDiagnosticRead,
//    readToolOutput, bypass-token system) are reference implementations
//    of patterns described in design_notes/. Drop the ones you don't need.

const fs = require('fs');
const path = require('path');
const { execFileSync } = require('child_process');

const STATE_PATH = path.join(process.cwd(), '.claude', 'workflow_state.json');
const STATE_LOCK_DIR = `${STATE_PATH}.lock`;
const LOCK_STALE_MS = 30000;
const LOCK_RETRY_MS = 25;
const LOCK_TIMEOUT_MS = 5000;

// DEFAULT_STATE: minimal portable schema. Add fields as gates are added.
//
// Naming convention:
//   last_<thing>          — ISO-8601 timestamp of most recent occurrence (or null)
//   <thing>_pending       — boolean debt flag (true = blocked at commit gate)
//   <thing>_dirty         — boolean "needs re-verification" flag
//
// Optional fields (only needed if the corresponding feature is adopted):
//   last_proof_tree       — see design_notes/content_addressed_proofs.md
//                           sentinel set by commit-gate when a proof clears the
//                           review check; observability only, not authoritative.
//   review_in_progress    — true while /review is running; gates use this to
//                           exempt proof-mint Writes from commit-blocking logic.
//   skill_in_progress     — true while a skill is mid-execution; used by hooks
//                           that need to distinguish "agent ad-hoc" from "skill".
//   last_skill_name       — name of most-recent skill, used with a TTL window
//                           to suppress redundant nudges inside that skill.
//   plan_pivot_*          — see design_notes/plan_sync_gate.md (if adopted)
const DEFAULT_STATE = {
  dirty: false,
  edit_count: 0,
  last_edit: null,
  files_changed: [],            // repo-relative edited paths; legacy basenames tolerated by reconcileWithGit
  last_unit_test: null,
  last_unit_test_command: null,  // command string that produced last_unit_test
  last_unit_test_evidence: null, // log path, transcript pointer, or concise evidence summary
  last_unit_test_evidence_sha256: null, // optional/native git-gate binding for local evidence logs
  last_smoke_test: null,
  last_smoke_test_kind: null,    // smoke|integration|system|perf|stress
  last_smoke_test_command: null,
  last_smoke_test_evidence: null,
  last_review: null,
  // Optional — native +1/+2 review provenance for platform-neutral commit gates
  last_self_review: null,
  last_self_review_by: null,
  last_self_review_evidence: null,
  last_external_review: null,
  last_external_review_by: null,
  last_external_review_evidence: null,
  last_external_review_source: null,
  last_external_review_verdict: null,
  last_external_review_tree: null,
  review_pending: false,
  review_nudge_count: 0,        // sparse warning counter (review-gate)
  last_harness_edit: null,      // observability: timestamp of last CLAUDE.md/skills/hooks edit (written by review-gate, not read in baseline)
  last_git_reconcile_ts: null,  // cache marker for reconcileWithGit (5s TTL)
  failure_count: 0,             // cross-gate counter — reset by review-gate on clean /review; incremented by the canonical edit-test-gate's test-failure path (NOT present in baseline — adopters who port that path activate the escalation).
  workflow_enforcement: 'active',
  workflow_enforcement_reason: null,
  workflow_enforcement_changed_at: null,
  workflow_enforcement_changed_by: null,
  perf_source_dirty: false,
  last_perf_run: null,
  remote_test_pending_audit: false,
  test_code_pending_audit: false,
  // Optional — content-addressed proofs (see design_notes/content_addressed_proofs.md)
  last_proof_tree: null,
  review_in_progress: false,
  // Optional — skill-first enforcement
  skill_in_progress: false,
  last_skill_name: '',
  last_skill_ts: null,
  // Optional — plan-sync gate (snapshot-then-diff, not regex)
  plan_pivot_pending: false,
  plan_pivot_keyword: null,
  plan_pivot_ts: null,
  plan_pivot_milestone: null,
  plan_pivot_git_snapshot: null, // legacy field name; stores filesystem snapshot for plan-sync Bash detection
  // Optional — extension fields used by some canonical hooks but NOT by the
  // builder baseline (pre-compact-save/skill-presence-block/review-gate). Declared here
  // so adopters who port additional canonical hooks (e.g. an edit-test-gate
  // that tracks deliverable freshness, a research-gate that throttles reads,
  // or a per-skill bypass-mint budget) can read/write these fields without
  // their state schema diverging.
  //   deliverable_dirty         — bool, set true when significant .md edits land
  //                               without a /review (canonical edit-test-gate).
  //   deliverable_files         — array, basenames of dirty deliverables.
  //   bypass_minted_this_skill  — bool, one-shot per /bypass-gate invocation;
  //                               canonical edit-test-gate uses this to enforce
  //                               "one mint per user authorization".
  //   research_reads_count      — int, incremented by canonical research-gate on
  //                               each truth-file read, consulted by recall-gate
  //                               to throttle further reads.
  deliverable_dirty: false,
  deliverable_files: [],
  bypass_minted_this_skill: false,
  research_reads_count: 0,
  // Memory system fields (used by memory-sync-gate.cjs, recall-inject.cjs,
  // and the /consolidate-memory skill). Safe to leave at defaults if those
  // primitives are not adopted.
  //
  // memory-sync-gate.cjs:
  //   memory_drift_files          — array of {file, side, ts} drift entries
  //                                  (wrong-direction edits awaiting fix-up).
  //   memory_drift_wrong_direction — bool mirror of memory_drift_files[0]
  //                                  (legacy scalar — kept in sync by the
  //                                  hook so consumers reading the scalar
  //                                  keep working).
  //   memory_drift_file/side/ts   — basename/'auto'|'repo'/ISO of head entry
  //                                  (legacy scalar mirrors).
  //   memory_last_sync_ts         — ISO timestamp of last successful sync.
  // recall-inject.cjs:
  //   recall_topics_hinted        — string[] of MEMORY_INDEX topic names
  //                                  hinted in this session (per-topic dedupe).
  //                                  Reset by /resume Step 0 + PostCompact.
  //   last_recall_hint_ts         — ISO timestamp of most-recent hint emission
  //                                  (interval-gate suppression).
  // /consolidate-memory:
  //   last_consolidate_memory_compile_feedback — ISO timestamp set ONLY when
  //                                  a `/consolidate-memory compile feedback`
  //                                  run completed; consumed by /optimize-
  //                                  harness Q6 prompt to display recency.
  // /optimize-harness:
  //   last_optimize_harness       — ISO timestamp after quick or full mode completes.
  //   last_optimize_harness_full  — ISO timestamp after full mode completes.
  memory_drift_files: [],
  memory_drift_wrong_direction: false,
  memory_drift_file: null,
  memory_drift_side: null,
  memory_drift_ts: null,
  memory_last_sync_ts: null,
  recall_topics_hinted: [],
  last_recall_hint_ts: null,
  last_consolidate_memory_compile_feedback: null,
  last_optimize_harness: null,
  last_optimize_harness_full: null,
  state_read_error: false,      // true when existing workflow_state.json could not be parsed/read
  state_read_error_msg: null,   // short diagnostic; commit-gate fails closed on this
};

function normalizeState(saved) {
  return {
    ...DEFAULT_STATE,
    ...saved,
    state_read_error: false,
    state_read_error_msg: null,
  };
}

function readStateUnlocked() {
  try {
    if (!fs.existsSync(STATE_PATH)) return { ...DEFAULT_STATE };
    const saved = JSON.parse(fs.readFileSync(STATE_PATH, 'utf8'));
    // Merge with defaults so schema additions don't break older state files.
    return normalizeState(saved);
  } catch (err) {
    return {
      ...DEFAULT_STATE,
      state_read_error: true,
      state_read_error_msg: err && err.message ? String(err.message).slice(0, 300) : 'unknown state read error',
    };
  }
}

function sleepMs(ms) {
  Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
}

function acquireStateLock() {
  try { fs.mkdirSync(path.dirname(STATE_PATH), { recursive: true }); } catch {}
  const start = Date.now();
  while (true) {
    try {
      fs.mkdirSync(STATE_LOCK_DIR);
      try {
        fs.writeFileSync(path.join(STATE_LOCK_DIR, 'owner'), JSON.stringify({
          pid: process.pid,
          created_at: new Date().toISOString(),
        }) + '\n');
      } catch {
        // The directory itself is the lock. Owner metadata is diagnostic only.
      }
      return () => {
        try { fs.rmSync(STATE_LOCK_DIR, { recursive: true, force: true }); } catch {}
      };
    } catch (err) {
      if (!err || err.code !== 'EEXIST') throw err;

      try {
        const stat = fs.statSync(STATE_LOCK_DIR);
        if (Date.now() - stat.mtimeMs > LOCK_STALE_MS) {
          fs.rmSync(STATE_LOCK_DIR, { recursive: true, force: true });
          continue;
        }
      } catch {
        // Lock disappeared between mkdir attempts; retry immediately.
        continue;
      }

      if (Date.now() - start > LOCK_TIMEOUT_MS) {
        throw new Error(`timed out waiting for workflow state lock: ${STATE_LOCK_DIR}`);
      }
      sleepMs(LOCK_RETRY_MS);
    }
  }
}

function atomicWriteJson(file, state) {
  const dir = path.dirname(file);
  fs.mkdirSync(dir, { recursive: true });
  const tmp = path.join(dir, `.${path.basename(file)}.${process.pid}.${Date.now()}.tmp`);
  const data = JSON.stringify(state, null, 2) + '\n';
  const fd = fs.openSync(tmp, 'w');
  try {
    fs.writeFileSync(fd, data);
    fs.fsyncSync(fd);
  } finally {
    fs.closeSync(fd);
  }
  fs.renameSync(tmp, file);
  try {
    const dirFd = fs.openSync(dir, 'r');
    try { fs.fsyncSync(dirFd); } finally { fs.closeSync(dirFd); }
  } catch {
    // Directory fsync is not supported everywhere. Rename is still atomic.
  }
}

function writeStateUnlocked(state) {
  if (state && state.state_read_error) return false;
  try {
    atomicWriteJson(STATE_PATH, state);
    return true;
  } catch {
    return false;
  }
}

function readState() {
  return readStateUnlocked();
}

function writeState(state) {
  let release;
  try {
    release = acquireStateLock();
    return writeStateUnlocked(state);
  } catch {
    return false;
  } finally {
    if (release) release();
  }
}

function updateState(mutator) {
  let release;
  try {
    release = acquireStateLock();
    const state = readStateUnlocked();
    if (state.state_read_error) return false;
    const next = mutator(state);
    const out = next && typeof next === 'object' ? next : state;
    return writeStateUnlocked(out);
  } catch {
    return false;
  } finally {
    if (release) release();
  }
}

function readInput() {
  try { return JSON.parse(fs.readFileSync(0, 'utf-8')); } catch { return {}; }
}

function emit(message) {
  // Claude Code hooks communicate via stdout
  // BLOCK: prefix prevents the action
  // Other prefixes are informational
  process.stdout.write(message + '\n');
}

function deny(reason) {
  // Claude Code: emitting "BLOCK:" on stdout from a PreToolUse hook denies
  // the tool call. Other platforms have different protocols — adapt this
  // function to your platform's denial mechanism.
  process.stdout.write('BLOCK: ' + reason + '\n');
}

function workflowEnforcementMode(state) {
  const mode = String(state && state.workflow_enforcement || 'active').trim() || 'active';
  return mode === 'paused' ? 'paused' : 'active';
}

function isWorkflowPaused(state) {
  return workflowEnforcementMode(state) === 'paused';
}

// ─────────────────────────────────────────────────────────────────────────────
// readToolOutput — extract a searchable string from a Bash PostToolUse event.
//
// Claude Code delivers Bash tool_response as an OBJECT shaped like
// {stdout, stderr, interrupted, ...}, not a plain string. The naïve
// `String(input.tool_response)` pattern yields "[object Object]" and every
// gate that parses test output against it silently matches nothing.
//
// Prefer stdout, then stderr (some test harnesses emit PASS/FAIL on stderr —
// gtest deaths, ASAN, ssh wrappers). Falls back through legacy envelope
// fields for forward/backward compat.
// ─────────────────────────────────────────────────────────────────────────────
function readToolOutput(input) {
  const candidates = [input.tool_response, input.tool_output, input.tool_result];
  const parts = [];
  for (const c of candidates) {
    if (c == null) continue;
    if (typeof c === 'string') { parts.push(c); continue; }
    if (typeof c === 'object') {
      if (typeof c.stdout === 'string') parts.push(c.stdout);
      if (typeof c.stderr === 'string') parts.push(c.stderr);
      if (typeof c.output === 'string') parts.push(c.output);
      if (typeof c.content === 'string') parts.push(c.content);
    }
  }
  return parts.join('\n');
}

// ─────────────────────────────────────────────────────────────────────────────
// reconcileWithGit — make dirty-file trackers self-heal on git checkout/stash.
//
// Without this, a `git stash` or `git checkout HEAD -- file` reverts the file
// but the workflow state still thinks it's dirty, so commit-gate keeps asking
// for tests/review of changes that no longer exist.
//
// Cached for 5s via last_git_reconcile_ts so hot paths don't spawn git per call.
// Returns true if state was modified.
// ─────────────────────────────────────────────────────────────────────────────
function reconcileWithGit(state) {
  const now = Date.now();
  const lastTs = state.last_git_reconcile_ts ? Date.parse(state.last_git_reconcile_ts) : 0;
  if (now - lastTs < 5000) return false;

  let dirtyPaths;
  let dirtyBasenames;
  try {
    const diffOut = execFileSync('git', ['diff', '--name-only', 'HEAD'], {
      cwd: process.cwd(), encoding: 'utf-8', stdio: ['ignore', 'pipe', 'ignore'],
      timeout: 2000,
    });
    const untrackedOut = execFileSync('git', ['ls-files', '--others', '--exclude-standard'], {
      cwd: process.cwd(), encoding: 'utf-8', stdio: ['ignore', 'pipe', 'ignore'],
      timeout: 2000,
    });
    const stateRelPath = path.relative(process.cwd(), STATE_PATH);
    dirtyPaths = [...diffOut.split('\n'), ...untrackedOut.split('\n')]
      .filter(Boolean)
      .filter(fp => fp !== stateRelPath);
    dirtyBasenames = new Set(dirtyPaths.map(fp => path.basename(fp)));
  } catch {
    return false; // not a git repo, git broken, or timeout
  }

  let changed = false;
  if (dirtyPaths.length === 0 && (state.dirty || state.edit_count || (Array.isArray(state.files_changed) && state.files_changed.length > 0))) {
    state.files_changed = [];
    state.edit_count = 0;
    state.dirty = false;
    changed = true;
  }
  if (Array.isArray(state.files_changed) && state.files_changed.length > 0) {
    const dirtyPathSet = new Set(dirtyPaths);
    const byBasename = new Map();
    for (const dirtyPath of dirtyPaths) {
      const bn = path.basename(dirtyPath);
      if (!byBasename.has(bn)) byBasename.set(bn, []);
      byBasename.get(bn).push(dirtyPath);
    }

    const filtered = [];
    const seen = new Set();
    for (const fp of state.files_changed) {
      let keep = null;
      if (dirtyPathSet.has(fp)) {
        keep = fp;
      } else {
        const matches = byBasename.get(path.basename(fp)) || [];
        if (matches.length === 1) keep = matches[0];
        else if (matches.length > 1 && dirtyBasenames.has(path.basename(fp))) keep = fp;
      }
      if (keep && !seen.has(keep)) {
        seen.add(keep);
        filtered.push(keep);
      }
    }
    const sameFiles = filtered.length === state.files_changed.length &&
      filtered.every((fp, i) => fp === state.files_changed[i]);
    if (!sameFiles) {
      state.files_changed = filtered;
      state.edit_count = Math.min(state.edit_count || 0, filtered.length);
      if (filtered.length === 0) state.dirty = false;
      changed = true;
    }
  }
  state.last_git_reconcile_ts = new Date().toISOString();
  return changed || true; // always update timestamp
}

// ─────────────────────────────────────────────────────────────────────────────
// isDiagnosticRead — classify a Bash command as a pure side-effect-free read.
//
// Use this in any PreToolUse hook that's about to BLOCK based on a substring
// match (e.g. "Bash command contains <test_binary_name> → must invoke /test").
// A `cat /var/log/<test_binary_name>.log` is NOT running the test — it's
// reading the log a previous run wrote. Without this check, every log path
// containing a test name forces an unnecessary skill invocation.
//
// Returns true ONLY if every segment (split on && || ;) and pipe stage starts
// with a known-read tool. Output redirects (>, >>) and destructive pipes
// (| rm, | tee file, | sed -i) abort the classification.
//
// If the project has a remote-execution wrapper (ssh, kubectl exec, a custom
// script), adapt unwrapRemoteCommand so a remote `cat <log>` is recognized as
// a diagnostic read. Default: no-op (the inner quoted command is NOT unwrapped),
// which is the safe/generic choice — projects without a wrapper aren't affected,
// and projects with one get stricter-than-needed behavior until they adapt.
// ─────────────────────────────────────────────────────────────────────────────
const READ_TOOLS = /^(cat|tac|tail|head|grep|egrep|fgrep|rg|ripgrep|ls|ll|dir|wc|file|stat|readelf|nm|ldd|objdump|strings|ps|pgrep|pidof|sha256sum|sha1sum|md5sum|du|df|date|echo|printf|uname|hostname|whoami|pwd|which|type|test|\[|env|id|readlink|basename|dirname|cut|sort|uniq|tr|column|true|false|hexdump|xxd|od)$/;

function unwrapRemoteCommand(cmd) {
  // PORTING: replace the body of this function with a matcher for YOUR project's
  // remote-execution wrapper. Examples:
  //   // Plain ssh:            /\bssh\s+\S+\s+(["'])([\s\S]*)\1\s*$/
  //   // kubectl exec:         /\bkubectl\s+exec\s+\S+\s+--\s+(.*)$/
  //   // Python wrapper with sub-cmd:
  //   //   /\bremote_wrapper\.py(?:\s+--\w+(?:=\S+|\s+\S+))*\s+\w+\s+(["'])([\s\S]*)\1\s*$/
  // Default (no wrapper known): return cmd unchanged.
  return cmd;
}

function isDiagnosticRead(cmd) {
  if (!cmd || typeof cmd !== 'string') return false;
  let inner = unwrapRemoteCommand(cmd).trim();
  inner = inner.replace(/^(?:\w+=\S*\s+)+/, ''); // strip env assignments
  while (/^cd\s+\S+\s*(?:&&|;)\s*/.test(inner)) {
    inner = inner.replace(/^cd\s+\S+\s*(?:&&|;)\s*/, '');
  }
  // Reject output redirects to real files (allow >/dev/null, fd dup like 2>&1).
  if (/(^|[^&>])>(?!\s*\/dev\/null)(?!&\d)\s*\S/.test(inner)) return false;
  if (/>>\s*\S/.test(inner)) return false;
  if (/&>\s*(?!\/dev\/null)\S/.test(inner)) return false;
  // Reject destructive pipes
  if (/\|\s*(?:xargs\s+(?:-\S+\s+)*)?(?:rm|mv|cp|dd|rsync|scp|sudo|sh|bash|python|tee\s+(?!\/dev\/null))/.test(inner)) return false;
  if (/\bsed\s+-i\b/.test(inner)) return false;

  const segments = inner.split(/(?:&&|\|\||;)/).map(s => s.trim()).filter(Boolean);
  if (segments.length === 0) return false;
  for (const seg of segments) {
    const stages = seg.split(/\|(?!\|)/).map(s => s.trim()).filter(Boolean);
    for (const stage of stages) {
      const cleaned = stage.replace(/^(?:\w+=\S*\s+)+/, '');
      const first = (cleaned.split(/\s+/)[0] || '').replace(/^\\/, '');
      if (!READ_TOOLS.test(first)) return false;
    }
  }
  return true;
}

module.exports = {
  readState, writeState, updateState, readInput, emit, deny, STATE_PATH, DEFAULT_STATE,
  // Helpers (drop the ones you don't need on your platform)
  readToolOutput, reconcileWithGit, isDiagnosticRead, unwrapRemoteCommand,
  workflowEnforcementMode, isWorkflowPaused,
};
