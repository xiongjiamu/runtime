#!/usr/bin/env node
// Native Git Commit Gate
//
// Platform-neutral evaluator for git pre-commit hooks. Copy this file next to
// the target repo's native pre-commit wrapper and configure paths via env vars.
//
// Required env/config:
//   WORKFLOW_STATE_PATH      repo-local workflow state JSON
// Optional env/config:
//   GATE_RELEVANT_PATH_RE    JS regex for staged paths requiring fresh evidence
//   GATE_EVIDENCE_PATH_RE    JS regex for generated evidence artifacts excluded
//                            from test/review freshness comparisons
//   MEMORY_INTEGRITY_CMD     command to run when staged files touch memory surfaces
//   MEMORY_RELEVANT_PATH_RE  JS regex for staged paths requiring memory integrity
//   BYPASS_ACTIVE_DIR        active bypass-token directory
//   BYPASS_CONSUMED_DIR      consumed bypass-token directory
//   workflow_enforcement     state field: "active" (default) or "paused"
//
// This gate intentionally inspects both state and staged commit scope. State-only
// gates miss edits when edit hooks/helpers fail to run.

const fs = require('fs');
const path = require('path');
const crypto = require('crypto');
const { execFileSync } = require('child_process');

const cwd = process.cwd();
if (!process.env.WORKFLOW_STATE_PATH) {
  console.error('[commit-gate] WORKFLOW_STATE_PATH is required; run through the native pre-commit wrapper or set the native state path explicitly.');
  process.exit(2);
}

const statePath = process.env.WORKFLOW_STATE_PATH;
const normalizedStatePath = normalizeRel(
  path.isAbsolute(statePath) ? path.relative(cwd, statePath) : statePath
);
const relevantPathRe = new RegExp(
  process.env.GATE_RELEVANT_PATH_RE ||
  '^(src|lib|app|pkg|source|test|tests|spec|__tests__|docs|design|memory|agents|\\.claude/(commands|hooks|git-hooks|gates|workflow)|\\.codex/(commands|hooks|git-hooks|gates|workflow)|\\.opencode/(commands|hooks|git-hooks|gates|workflow))/|^(\\.claude|\\.codex|\\.opencode)/COMMANDS\\.md$|(^|/)(AGENTS\\.md|CLAUDE\\.md|WORKFLOW\\.md|PROJECT\\.md|README\\.md|memory_system\\.md|opencode\\.json|settings\\.json|settings\\.json\\.template|package(-lock)?\\.json|pnpm-lock\\.yaml|yarn\\.lock|Cargo\\.(toml|lock)|go\\.(mod|sum)|pyproject\\.toml|requirements.*\\.txt|pom\\.xml|build\\.gradle|CMakeLists\\.txt)$'
);
const evidencePathRe = new RegExp(
  process.env.GATE_EVIDENCE_PATH_RE ||
  '^dev_notes/(test_runs|review_evidence|gate_evidence|proofs)/|^(\\.claude|\\.codex|\\.opencode)/(test_runs|review_evidence|gate_evidence|proofs)/'
);
const memoryRelevantPathRe = new RegExp(
  process.env.MEMORY_RELEVANT_PATH_RE ||
  '^(memory|\\.codex/(commands|hooks|git-hooks|workflow)|\\.claude/(commands|hooks|git-hooks|workflow)|\\.opencode/(commands|hooks|git-hooks|workflow))/|^(\\.claude|\\.codex|\\.opencode)/COMMANDS\\.md$|(^|/)(MEMORY\\.md|MEMORY_INDEX\\.md|memory_system\\.md|AGENTS\\.md|CLAUDE\\.md|WORKFLOW\\.md|PROJECT\\.md)$'
);
const memoryIntegrityCmd = process.env.MEMORY_INTEGRITY_CMD || null;
const bypassActiveDir = process.env.BYPASS_ACTIVE_DIR || null;
const bypassConsumedDir = process.env.BYPASS_CONSUMED_DIR || null;
const weakExternalReviewRe = new RegExp(
  process.env.EXTERNAL_REVIEW_WEAK_RE ||
  '(same[-_ ]?context|only[-_ ]?self[-_ ]?review|self[-_ ]?review[-_ ]?(only|as[-_ ]?external)|my[-_ ]?self[-_ ]?review|author[-_ ]?self[-_ ]?review|\\blimited(?:[-_ ]+(?:external|independent|fresh|separate|\\+?2))*[-_ ]+(review|provenance|scope|context|pass|check|audit)\\b|\\b(review|provenance|scope|context)[-_ ]?limited\\b|\\bfallback\\b|\\bunavailable\\b|\\bnot[-_ ]+available\\b|\\bno[-_ ]+(separate|independent|fresh)\\b|codex[-_ ]?fresh[-_ ]?context[-_ ]?limited|setup[-_ ]?agent|post[-_ ]?init|benchmark[-_ ]?(confirmation|operator|default|placeholder)|operator[-_ ]?(default|confirmation)|helper[-_ ]?plumbing|workflow[-_ ]state[-_ ]helper)',
  'i'
);
const allowedExternalSources = new Set(
  (process.env.EXTERNAL_REVIEW_ALLOWED_SOURCES || 'human,external-tool,fresh-agent,ci-review')
    .split(',')
    .map(value => value.trim())
    .filter(Boolean)
);

function normalizeRel(file) {
  let rel = String(file || '').replace(/\\/g, '/').replace(/^\.\//, '');
  if (path.isAbsolute(rel)) {
    rel = path.relative(cwd, rel).replace(/\\/g, '/');
  }
  return rel.replace(/^\.\//, '');
}

function isEvidenceOrStatePath(file) {
  const rel = normalizeRel(file);
  return rel === normalizedStatePath || evidencePathRe.test(rel);
}

function readJson(file) {
  return JSON.parse(fs.readFileSync(file, 'utf8'));
}

function readIndexText(file) {
  const rel = normalizeRel(file);
  if (!rel || path.isAbsolute(rel) || rel === '..' || rel.startsWith('../')) return null;
  try {
    return execFileSync('git', ['show', `:${rel}`], {
      cwd,
      encoding: 'utf8',
      stdio: ['ignore', 'pipe', 'ignore'],
      timeout: 5000,
    });
  } catch {
    return null;
  }
}

function readIndexJson(file) {
  const body = readIndexText(file);
  if (body === null) {
    throw new Error(`not present in staged commit/index: ${file}`);
  }
  return JSON.parse(body);
}

function git(args) {
  return execFileSync('git', args, {
    cwd,
    encoding: 'utf8',
    stdio: ['ignore', 'pipe', 'ignore'],
    timeout: 5000,
  }).trim();
}

function stagedPaths() {
  const out = git(['diff', '--cached', '--name-only', '--diff-filter=ACMRD']);
  return out ? out.split('\n').filter(Boolean) : [];
}

function stagedBlobText(file) {
  const rel = normalizeRel(file);
  try {
    return execFileSync('git', ['show', `:${rel}`], {
      cwd,
      encoding: 'utf8',
      stdio: ['ignore', 'pipe', 'ignore'],
      timeout: 5000,
      maxBuffer: 20 * 1024 * 1024,
    });
  } catch {
    return null;
  }
}

function stagedReviewScopeDigest(paths) {
  const hash = crypto.createHash('sha256');
  hash.update('native-git-gate-review-scope-v1\0');
  for (const rel of [...paths].map(normalizeRel).sort()) {
    const body = stagedBlobText(rel);
    hash.update(rel);
    hash.update('\0');
    if (body === null) {
      hash.update('D');
      hash.update('\0');
    } else {
      hash.update('B');
      hash.update(String(Buffer.byteLength(body)));
      hash.update('\0');
      hash.update(body);
      hash.update('\0');
    }
  }
  return `scope:v1:${hash.digest('hex')}`;
}

function unstagedPaths() {
  const out = git(['diff', '--name-only', '--diff-filter=ACMRD']);
  return out ? out.split('\n').filter(Boolean) : [];
}

function stagedTree() {
  try {
    return git(['write-tree']);
  } catch {
    return null;
  }
}

function newestMtime(paths) {
  let newest = 0;
  let indexMtime = 0;
  for (const rel of paths) {
    try {
      const stat = fs.statSync(path.join(cwd, rel));
      newest = Math.max(newest, stat.mtimeMs);
    } catch {
      // Deleted staged paths have no worktree mtime. Use .git/index mtime as
      // a conservative proxy for "this staged deletion happened after prior
      // evidence." Evidence produced after staging the deletion will be newer.
      if (!indexMtime) {
        try {
          indexMtime = fs.statSync(path.join(cwd, '.git', 'index')).mtimeMs;
        } catch {
          indexMtime = Date.now();
        }
      }
      newest = Math.max(newest, indexMtime);
    }
  }
  return newest;
}

function parseTime(value) {
  if (!value) return 0;
  const t = Date.parse(value);
  return Number.isFinite(t) ? t : 0;
}

function compileRegexEnv(name, required) {
  const value = process.env[name];
  if (!value) {
    if (required) {
      return { ok: false, msg: `${name} is required for commit-time unit-test evidence validation.` };
    }
    return { ok: true, re: null };
  }
  try {
    return { ok: true, re: new RegExp(value, 'm') };
  } catch (err) {
    return { ok: false, msg: `invalid ${name}: ${err.message}` };
  }
}

function hasText(value) {
  return typeof value === 'string' && value.trim().length > 0;
}

function looksLikePath(value) {
  if (!value || /^https?:\/\//i.test(value)) return false;
  if (value.includes('/') || value.includes('\\')) return true;
  return /\.(log|txt|json|xml|tap|out|err|md)$/i.test(value);
}

function evidencePathPresentInIndex(value) {
  if (!looksLikePath(value)) return true;
  return readIndexText(value) !== null;
}

function evidenceTextFromIndex(value) {
  if (!looksLikePath(value)) return '';
  const body = readIndexText(value);
  return body === null ? null : body;
}

function evidenceTextFromWorktreeOrIndex(value) {
  if (!looksLikePath(value)) return '';
  const rel = normalizeRel(value);
  const file = path.resolve(cwd, rel);
  try {
    return fs.readFileSync(file, 'utf8');
  } catch {
    const body = readIndexText(rel);
    return body === null ? null : body;
  }
}

function validateUnitEvidence(state) {
  const commandRe = compileRegexEnv('UNIT_TEST_COMMAND_RE', true);
  if (!commandRe.ok) return commandRe.msg;
  const passRe = compileRegexEnv('UNIT_TEST_EVIDENCE_PASS_RE', true);
  if (!passRe.ok) return passRe.msg;
  const failRe = compileRegexEnv('UNIT_TEST_EVIDENCE_FAIL_RE', false);
  if (!failRe.ok) return failRe.msg;

  if (!commandRe.re.test(String(state.last_unit_test_command || ''))) {
    return 'Unit-test command does not match UNIT_TEST_COMMAND_RE.';
  }
  if (!looksLikePath(state.last_unit_test_evidence)) {
    return 'Unit-test evidence must be a repo-local log path for commit-time validation.';
  }
  if (!/^[a-f0-9]{64}$/i.test(String(state.last_unit_test_evidence_sha256 || ''))) {
    return 'Unit-test evidence is missing sha256 content binding from the native marker.';
  }

  const body = evidenceTextFromIndex(state.last_unit_test_evidence);
  if (body === null) {
    return `Unit-test evidence is not present in the staged commit/index: ${state.last_unit_test_evidence}`;
  }
  const actualSha = crypto.createHash('sha256').update(body).digest('hex');
  if (actualSha !== String(state.last_unit_test_evidence_sha256).toLowerCase()) {
    return 'Unit-test evidence body does not match last_unit_test_evidence_sha256.';
  }
  if (failRe.re && failRe.re.test(body)) {
    return 'Unit-test evidence matches UNIT_TEST_EVIDENCE_FAIL_RE.';
  }
  if (!passRe.re.test(body)) {
    return 'Unit-test evidence does not match UNIT_TEST_EVIDENCE_PASS_RE.';
  }
  return '';
}

function stripMarkdownCode(value) {
  return String(value || '')
    .replace(/```[\s\S]*?```/g, '')
    .replace(/~~~[\s\S]*?~~~/g, '')
    .replace(/`[^`\n]*`/g, '');
}

function isWeakExternalReview(state) {
  const values = [
    state.last_external_review_by,
    stripMarkdownCode(state.last_external_review_evidence),
    state.last_external_review_source,
  ].filter(hasText);
  values.push(stripMarkdownCode(evidenceTextFromIndex(state.last_external_review_evidence)));
  return values.some(value => weakExternalReviewRe.test(String(value)));
}

function hasValidExternalReviewProof(state) {
  if (!hasText(state.last_external_review_source)) return false;
  if (!allowedExternalSources.has(String(state.last_external_review_source).trim())) return false;
  if (String(state.last_external_review_verdict || '').trim() !== 'clean') return false;
  if (!evidencePathPresentInIndex(state.last_external_review_evidence)) return false;
  if (isWeakExternalReview(state)) return false;
  return true;
}

function activeBypasses() {
  if (!bypassActiveDir) return [];
  const dir = path.resolve(cwd, bypassActiveDir);
  let names;
  try {
    names = fs.readdirSync(dir);
  } catch {
    return [];
  }

  const now = Date.now();
  const tree = stagedTree();
  const entries = [];
  for (const name of names) {
    if (!name.endsWith('.json')) continue;
    const file = path.join(dir, name);
    let token;
    try {
      token = readJson(file);
    } catch {
      continue;
    }
    const exp = parseTime(token.expires_at);
    if (!exp || exp < now) continue;
    if (token.scope && token.scope.staged_tree && tree && token.scope.staged_tree !== tree) continue;
    entries.push({ name, file, token });
  }
  return entries;
}

function consume(entry) {
  if (!bypassConsumedDir) return true;
  const dir = path.resolve(cwd, bypassConsumedDir);
  try {
    fs.mkdirSync(dir, { recursive: true });
    const dest = path.join(dir, entry.name);
    const token = { ...entry.token, consumed_at: new Date().toISOString() };
    fs.writeFileSync(dest, JSON.stringify(token, null, 2) + '\n');
    fs.unlinkSync(entry.file);
    return true;
  } catch {
    return false;
  }
}

function applyBypasses(blocks) {
  const tokens = activeBypasses();
  const byGate = new Map();
  for (const entry of tokens) {
    const gate = String(entry.token.gate || '');
    if (!byGate.has(gate)) byGate.set(gate, []);
    byGate.get(gate).push(entry);
  }

  const remaining = [];
  const consumed = [];
  for (const block of blocks) {
    if (block.bypassable === false) {
      remaining.push(block);
      continue;
    }
    const matches = byGate.get(block.gate);
    if (matches && matches.length > 0) {
      consumed.push(matches.shift());
      continue;
    }
    remaining.push(block);
  }

  if (remaining.length === 0) {
    for (const entry of consumed) {
      if (!consume(entry)) {
        remaining.push({
          gate: 'bypass-token',
          bypassable: false,
          msg: `Matched bypass token ${entry.name} but failed to consume it.`,
        });
      }
    }
  }
  return remaining;
}

let state;
try {
  state = readIndexJson(statePath);
} catch (err) {
  console.error(`[commit-gate] workflow state unreadable from staged commit/index: ${statePath}`);
  console.error(`[commit-gate] ${err && err.message ? err.message : 'unknown read error'}`);
  process.exit(1);
}

const staged = stagedPaths();
const relevant = staged.filter(p => relevantPathRe.test(p) && !isEvidenceOrStatePath(p));
const memoryRelevant = staged.filter(p => memoryRelevantPathRe.test(p));
const unstagedRelevant = unstagedPaths().filter(p => relevantPathRe.test(p) && !isEvidenceOrStatePath(p));
const newestRelevantMtime = newestMtime(relevant);
const currentReviewScope = relevant.length > 0 ? stagedReviewScopeDigest(relevant) : '';
const blocks = [];

if (process.argv[2] === '--print-review-scope') {
  console.log(currentReviewScope || 'scope:v1:empty');
  process.exit(0);
}

const lastUnit = parseTime(state.last_unit_test);
const lastSelfReview = parseTime(state.last_self_review);
const lastExternalReview = parseTime(state.last_external_review);
const hasSelfReview = lastSelfReview && hasText(state.last_self_review_by) && hasText(state.last_self_review_evidence);
const hasExternalReview = lastExternalReview && hasText(state.last_external_review_by) && hasText(state.last_external_review_evidence);
const hasExternalReviewProof = hasExternalReview && hasValidExternalReviewProof(state);
const invalidExternalReviewProof = hasExternalReview && !hasExternalReviewProof;
const reviewersDistinct = hasText(state.last_self_review_by) &&
  hasText(state.last_external_review_by) &&
  state.last_self_review_by.trim() !== state.last_external_review_by.trim();
const workflowEnforcement = String(state.workflow_enforcement || 'active').trim() || 'active';
const workflowPaused = workflowEnforcement === 'paused';

if (!['active', 'paused'].includes(workflowEnforcement)) {
  blocks.push({
    gate: 'workflow-mode',
    bypassable: false,
    msg: `Unknown workflow_enforcement value: ${workflowEnforcement}. Expected "active" or "paused".`,
  });
}

if (relevant.length > 0) {
  if (!lastUnit) {
    blocks.push({ gate: 'unit', msg: 'No unit-test evidence for staged verification-relevant files.' });
  } else if (!hasText(state.last_unit_test_command) || !hasText(state.last_unit_test_evidence)) {
    blocks.push({ gate: 'unit', msg: 'Unit-test timestamp is missing command/evidence provenance.' });
  } else {
    const unitEvidenceProblem = validateUnitEvidence(state);
    if (unitEvidenceProblem) {
      blocks.push({ gate: 'unit', msg: unitEvidenceProblem });
    }
  }

  if (blocks.some(block => block.gate === 'unit')) {
    // Keep reporting review issues too, but do not skip unit evidence validation
    // just because freshness will also fail.
  } else if (newestRelevantMtime && lastUnit < newestRelevantMtime) {
    blocks.push({ gate: 'unit', msg: 'Staged verification-relevant files are newer than last unit-test evidence.' });
  }

  if (state.review_pending) {
    blocks.push({ gate: 'review', msg: 'Review is pending in workflow state.' });
  } else if (!hasSelfReview) {
    blocks.push({ gate: 'review', msg: 'Missing self-review (+1) provenance for staged verification-relevant files.' });
  } else if (!hasExternalReview) {
    blocks.push({ gate: 'review', msg: 'Missing external-review (+2) provenance for staged verification-relevant files.' });
  } else if (!evidencePathPresentInIndex(state.last_self_review_evidence)) {
    blocks.push({ gate: 'review', msg: 'Self-review evidence path is not present in the staged commit/index.' });
  } else if (!evidencePathPresentInIndex(state.last_external_review_evidence)) {
    blocks.push({ gate: 'review', msg: 'External-review evidence path is not present in the staged commit/index.' });
  } else if (invalidExternalReviewProof) {
    blocks.push({ gate: 'review', msg: 'External-review (+2) provenance is weak, limited, or missing allowed source/verdict metadata.' });
  } else if (!reviewersDistinct) {
    blocks.push({ gate: 'review', msg: 'Self-review and external-review identities must be distinct.' });
  } else if (!hasText(state.last_external_review_tree)) {
    blocks.push({ gate: 'review', msg: 'External-review (+2) is missing staged review-scope proof.' });
  } else if (state.last_external_review_tree !== currentReviewScope) {
    blocks.push({ gate: 'review', msg: 'External-review (+2) proof does not match the current staged verification-relevant scope.' });
  } else if (newestRelevantMtime && lastSelfReview < newestRelevantMtime) {
    blocks.push({ gate: 'review', msg: 'Staged verification-relevant files are newer than self-review evidence.' });
  } else if (newestRelevantMtime && lastExternalReview < newestRelevantMtime) {
    blocks.push({ gate: 'review', msg: 'Staged verification-relevant files are newer than external-review evidence.' });
  }
} else if (!workflowPaused && state.review_pending) {
  blocks.push({ gate: 'review', msg: 'Review is pending in workflow state.' });
} else if (!workflowPaused && invalidExternalReviewProof) {
  blocks.push({ gate: 'review', msg: 'External-review (+2) provenance is weak, limited, or missing allowed source/verdict metadata.' });
}

if (!workflowPaused && state.perf_source_dirty) {
  blocks.push({ gate: 'perf', msg: 'Performance-critical source changed without benchmark evidence.' });
}
if (!workflowPaused && state.remote_test_pending_audit) {
  blocks.push({ gate: 'audit-logs', msg: 'Remote/target test audit is pending.' });
}
if (!workflowPaused && state.test_code_pending_audit) {
  blocks.push({ gate: 'audit-review', msg: 'Test-code audit is pending.' });
}
if ((Array.isArray(state.memory_drift_files) && state.memory_drift_files.length > 0) || state.memory_drift_wrong_direction) {
  blocks.push({ gate: 'memory-drift', msg: 'Memory canonical/mirror drift is pending.' });
}
if (memoryRelevant.length > 0) {
  if (!memoryIntegrityCmd) {
    blocks.push({
      gate: 'memory-integrity',
      msg: 'Staged memory-relevant files changed but MEMORY_INTEGRITY_CMD is not configured.',
    });
  } else {
    try {
      execFileSync(memoryIntegrityCmd, {
        cwd,
        encoding: 'utf8',
        shell: true,
        stdio: ['ignore', 'pipe', 'pipe'],
        timeout: 10000,
      });
    } catch (err) {
      const detail = [err.stdout, err.stderr].filter(Boolean).join('\n').trim();
      blocks.push({
        gate: 'memory-integrity',
        msg: detail ? `Memory integrity check failed: ${detail}` : 'Memory integrity check failed.',
      });
    }
  }
}
if (!workflowPaused && state.plan_pivot_pending) {
  blocks.push({ gate: 'plan-pivot', msg: 'Plan pivot is pending; update the governing plan before commit.' });
}

const remaining = applyBypasses(blocks);
if (remaining.length > 0) {
  console.error('Commit gate blocked:');
  for (const block of remaining) {
    console.error(`- [${block.gate}] ${block.msg}`);
  }
  console.error('');
  console.error(`State: ${statePath}`);
  if (relevant.length > 0) {
    console.error('Verification-relevant staged paths:');
    for (const rel of relevant) console.error(`- ${rel}`);
  }
  process.exit(1);
}

if (relevant.length === 0 && unstagedRelevant.length > 0) {
  console.error('Commit gate note: no staged verification-relevant files are being evaluated, but unstaged verification-relevant changes exist.');
  console.error('Unstaged verification-relevant paths:');
  for (const rel of unstagedRelevant) console.error(`- ${rel}`);
  console.error('Stage intended commit contents before using this gate as a readiness check.');
}

if (workflowPaused) {
  console.log('commit-gate warning: workflow enforcement is paused by user request; advisory workflow-debt gates were skipped where applicable.');
  console.log('commit-gate warning: staged verification-relevant files still require fresh unit-test and review proof.');
  console.log('commit-gate warning: memory integrity, memory drift, state readability, and hook wiring remain enforced.');
}

console.log('commit-gate: ok');
