// Commit gate hook — blocks git commit if prerequisites unmet
// Platform: Claude Code (.claude/hooks/workflow/)
//
// FOR NON-CLAUDE-CODE PLATFORMS:
// Do not port this PreToolUse hook as authoritative enforcement. Install the
// platform-neutral native git gate at `{native_harness_root}/git-hooks` and
// wire it with `git config core.hooksPath {native_harness_root}/git-hooks`.
// That layer works on every platform that uses git. This CC-specific
// PreToolUse hook is an early-warning convenience: it produces an actionable
// error before the user types the commit message. See hooks/docs/porting_guide.md
// for the per-platform mapping.
//
// PORTING INSTRUCTIONS (this file, CC-specific):
// 1. Adjust the prerequisite checks for your project
// 2. Remove checks that don't apply (e.g., perf if not perf-critical)
// 3. Add project-specific commit hygiene checks
//
// OPTIONAL UPGRADE: content-addressed proofs
// If your harness has adopted the proof pattern (see
// design_notes/content_addressed_proofs.md), replace the timestamp-based
// review check below with the checkProof() helper. The proof check is
// content-addressed — staging more changes after /review automatically
// invalidates the clearance without timestamp reasoning. The legacy
// timestamp branch should be removed once proofs are live (any path that
// bumps last_review without minting a proof becomes a leak otherwise).

const { execFileSync } = require('child_process');
const fs = require('fs');
const path = require('path');
const { readState, readInput, emit, deny, isWorkflowPaused } = require('./state.cjs');

// --- Optional proof helpers (no-op if proofs not adopted) ---
//
// Prefer the shared SSOT `../lib/proofs.cjs` when the project has adopted it —
// one place to change if the proof schema ever evolves (key format, TTL,
// bypass-scope pairing). Matches the same optional-lib-or-fallback pattern
// used by the sibling `review-gate.cjs`. The inline fallback below keeps
// this template usable in a fresh project that hasn't adopted the lib yet.

let proofs = null;
try { proofs = require('../lib/proofs.cjs'); } catch { /* lib not adopted — fall back */ }

function getStagedTree() {
  if (proofs) return proofs.getStagedTree();
  try {
    return execFileSync('git', ['write-tree'], { encoding: 'utf8' }).trim();
  } catch {
    return null;
  }
}

// Returns true if a proof file exists for (stagedTree, kind).
// Returns false if proofs not in use, no staged tree, or no matching file.
function checkProof(kind) {
  const tree = getStagedTree();
  if (!tree) return false;
  // SSOT path: lib owns key derivation + TTL + malformed-input handling.
  if (proofs) return !!proofs.findProof(kind, tree);
  // Fallback: inline existence check. Key format MUST track proofs.cjs's
  // `proofPath()` — `<tree>-<kind>.json` under `.claude/proofs/`. If the
  // SSOT ever changes the layout, update this fallback in lockstep (or drop
  // the fallback once every adopter has the lib).
  const fp = path.join(process.cwd(), '.claude', 'proofs', `${tree}-${kind}.json`);
  return fs.existsSync(fp);
}

// --- Bypass-token support (companion to /bypass-gate skill) ---
//
// Tokens are minted under .claude/bypass/active/ by the /bypass-gate skill (see
// skill_templates/bypass-gate/SKILL.md). Each token authorizes ONE specific
// gate to be skipped on ONE specific staged tree. This gate consumes a matching
// token by moving it to .claude/bypass/consumed/ with a `consumed_at` stamp.
//
// SIMPLIFICATION vs canonical 2-phase pattern: this template consumes tokens
// immediately when the gate clears (PreToolUse only). If the actual `git
// commit` then fails (e.g., commit-msg hook rejects), the token is still gone.
// For stricter accounting, upgrade to the canonical 2-phase pattern: mark
// `pending_bypass_consume` in state here, then move to consumed/ from a
// PostToolUse hook after observing a successful commit. The 2-phase version
// also rejects tokens whose `scope.head_sha` differs from current HEAD, which
// this simpler version skips. See the project's reference commit-gate.cjs.

function readActiveBypasses() {
  const dir = path.join(process.cwd(), '.claude', 'bypass', 'active');
  let names;
  try { names = fs.readdirSync(dir); } catch { return []; }
  const now = Date.now();
  const out = [];
  for (const name of names) {
    if (!name.endsWith('.json')) continue;
    const full = path.join(dir, name);
    let token;
    try { token = JSON.parse(fs.readFileSync(full, 'utf8')); } catch { continue; }
    // Drop expired tokens.
    const exp = Date.parse(token.expires_at || '');
    if (!exp || exp < now) continue;
    out.push({ name, path: full, token });
  }
  return out;
}

function consumeBypass(entry) {
  const consumedDir = path.join(process.cwd(), '.claude', 'bypass', 'consumed');
  try { fs.mkdirSync(consumedDir, { recursive: true }); } catch {}
  const dest = path.join(consumedDir, entry.name);
  const token = { ...entry.token, consumed_at: new Date().toISOString() };
  try {
    fs.writeFileSync(dest, JSON.stringify(token, null, 2));
    fs.unlinkSync(entry.path);
  } catch { /* best-effort; preserve source on failure */ }
}

// --- Gate logic ---
function hasText(value) {
  return typeof value === 'string' && value.trim().length > 0;
}

// Only fire on git commit commands
const input = readInput();
const tool = input.tool_name || '';
const toolInput = input.tool_input || {};

if (tool !== 'Bash') process.exit(0);
const cmd = (toolInput.command || '').trim();
if (!cmd.match(/\bgit\s+commit\b/)) process.exit(0);

const state = readState();
const stagedTree = getStagedTree();
const workflowPaused = isWorkflowPaused(state);

// Each process block is tagged with the gate name that authorizes bypass. Those
// names MUST match the list documented in the /bypass-gate skill's §Arguments
// section — a mismatch means a valid-looking token silently fails to match and
// the gate stays blocked. Repair-only blocks set bypassable:false and must NOT
// be listed in /bypass-gate.
const blocks = [];

if (state.state_read_error) {
  blocks.push({
    gate: 'state',
    bypassable: false,
    msg: `Workflow state unreadable (${state.state_read_error_msg || 'unknown error'}). Repair or move .claude/workflow_state.json before committing.`,
  });
}

// Check: tests must have been run AND be newer than latest edit
// (To upgrade to proofs: replace with `if (!checkProof('unit')) blocks.push(...)`)
if (!state.last_unit_test) {
  blocks.push({ gate: 'unit', msg: 'Unit tests not run this session. Run /test-unit first.' });
} else if (!hasText(state.last_unit_test_command) || !hasText(state.last_unit_test_evidence)) {
  blocks.push({ gate: 'unit', msg: 'Unit-test timestamp is missing command/evidence provenance. Re-run /test-unit.' });
} else if (state.last_edit && state.last_unit_test < state.last_edit) {
  blocks.push({ gate: 'unit', msg: 'Source edited after last test run. Re-run /test-unit.' });
}

// Check: review must be complete
// Default: timestamp-based (review_pending flag).
// Proof-based upgrade: replace this block with content-addressed check.
//   if (!checkProof('review')) {
//     blocks.push({ gate: 'review', msg: 'No review proof for current staged tree. Run /review recent.' });
//   }
// IMPORTANT: when switching to proofs, remove `state.review_pending` consultation
// entirely — any path that clears that flag without minting a proof becomes a
// bypass leak. See design_notes/content_addressed_proofs.md §Layered enforcement.
if (state.review_pending) {
  blocks.push({ gate: 'review', msg: 'Review pending. Run /review recent first.' });
}

// Check: perf must be confirmed (if perf-critical source changed)
if (!workflowPaused && state.perf_source_dirty) {
  blocks.push({ gate: 'perf', msg: 'Performance-critical source changed without benchmark. Run /test-perf.' });
}

// Check: test audit must be complete (Gate 6)
if (!workflowPaused && state.remote_test_pending_audit) {
  blocks.push({ gate: 'audit-logs', msg: 'Test audit pending. Run /test-audit logs first.' });
}
if (!workflowPaused && state.test_code_pending_audit) {
  blocks.push({ gate: 'audit-review', msg: 'Test audit pending. Run /test-audit review first.' });
}

// Check: memory canonical/mirror drift must be resolved. memory-sync-gate sets
// this when an edit lands on the mirror side instead of the canonical side.
// Without a commit-time block, the warning is easy to miss and the repo can
// persist a memory state that the next sync overwrites or contradicts.
const memoryDriftEntries = Array.isArray(state.memory_drift_files)
  ? state.memory_drift_files
  : [];
const memoryDriftFiles = memoryDriftEntries.map(d => d && d.file).filter(Boolean);
if (memoryDriftEntries.length > 0 || state.memory_drift_wrong_direction) {
  const files = memoryDriftFiles.length > 0
    ? memoryDriftFiles.join(', ')
    : (state.memory_drift_file || 'unknown');
  blocks.push({
    gate: 'memory-drift',
    msg: `Memory sync drift pending (${files}). Re-apply the edit to the canonical side before committing.`,
  });
}

// Check: plan pivot debt must be cleared. plan-sync-gate blocks Edit/Write to
// guarded source on PreToolUse, but Bash write paths (`python -c 'open(...)'`,
// `sed -i`, redirection) only emit a post-hoc warning. Blocking at commit
// closes the loop — a pivot cannot be committed until the plan README is
// updated, regardless of how the source change reached disk.
if (!workflowPaused && state.plan_pivot_pending) {
  const phrase = state.plan_pivot_keyword || '(unknown)';
  blocks.push({ gate: 'plan-pivot', msg: `Plan pivot pending ("${phrase}") — update the governing plan README before committing.` });
}

// Apply bypass tokens. A token matches a block when:
//   (a) token.gate === block.gate
//   (b) token.scope.staged_tree === current staged tree  (scope binding)
// One token clears one block. Tokens are only consumed when ALL blocks clear —
// otherwise the token stays live for the user's next attempt after they fix
// the remaining blocks. See /bypass-gate skill §Consumption.
const tokensByGate = new Map();
const scopeMismatched = [];
for (const entry of readActiveBypasses()) {
  if (entry.token.scope && entry.token.scope.staged_tree && stagedTree &&
      entry.token.scope.staged_tree !== stagedTree) {
    scopeMismatched.push(entry);
    continue;
  }
  const g = entry.token.gate;
  if (!tokensByGate.has(g)) tokensByGate.set(g, []);
  tokensByGate.get(g).push(entry);
}

const unbypassed = [];
const toConsume = [];
const bypassed = [];
for (const block of blocks) {
  if (block.bypassable === false) {
    unbypassed.push(block);
    continue;
  }
  const toks = tokensByGate.get(block.gate);
  if (toks && toks.length > 0) {
    const entry = toks.shift();
    toConsume.push(entry);
    const reason = String(entry.token.reason || '').slice(0, 100);
    bypassed.push(`${block.gate}: "${reason}"`);
  } else {
    unbypassed.push(block);
  }
}

if (unbypassed.length > 0) {
  // Blocked: do NOT consume bypass tokens. The user must fix the remaining
  // blocks; tokens stay live for the next attempt.
  const hasBypassableBlock = unbypassed.some(b => b.bypassable !== false);
  const hasRepairOnlyBlock = unbypassed.some(b => b.bypassable === false);
  const lines = [
    'Commit gate — prerequisites unmet:',
    ...unbypassed.map(b => `  - ${b.msg}`),
  ];
  if (hasBypassableBlock) {
    lines.push('');
    lines.push('To bypass a process gate with explicit user authorization, use /bypass-gate <gate> "<verbatim user quote>".');
    lines.push('Agent self-authorization is a protocol violation.');
  }
  if (hasRepairOnlyBlock) {
    lines.push('');
    lines.push('Repair-only gate(s) above are not bypassable; fix the underlying state before committing.');
  }
  if (bypassed.length > 0) {
    lines.push('');
    lines.push(`Note: ${bypassed.length} bypass token(s) would have been consumed if not for the remaining blocks — tokens are preserved until the commit actually proceeds.`);
  }
  if (scopeMismatched.length > 0) {
    lines.push('');
    lines.push(`Note: ${scopeMismatched.length} bypass token(s) rejected for scope mismatch (authorized for a different staged tree). Re-run /bypass-gate if the authorization still applies.`);
  }
  deny(lines.join('\n'));
  process.exit(0);
}

// All checks passed (or all blocks bypassed). Consume the tokens now. See the
// SIMPLIFICATION note at the top of this file for the 2-phase upgrade path.
for (const entry of toConsume) consumeBypass(entry);
if (bypassed.length > 0) {
  emit(`[Workflow] Commit proceeding with ${bypassed.length} user-authorized bypass(es):\n- ${bypassed.join('\n- ')}`);
} else if (workflowPaused) {
  emit('[Workflow] Commit gate note: workflow enforcement is paused; advisory workflow-debt checks were skipped. Unit evidence, state readability, and memory drift checks still apply.');
}
process.exit(0);
