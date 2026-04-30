#!/usr/bin/env node
// Native Workflow State Recalculator
//
// Recompute pending test/review debt from the current git worktree and index.
// This is advisory state for /resume and procedures; the commit gate remains
// authoritative at commit time.
//
// Usage:
//   WORKFLOW_STATE_PATH=.codex/workflow_state.json node recalculate-state.cjs

const fs = require('fs');
const path = require('path');
const { execFileSync } = require('child_process');

const cwd = process.cwd();
if (!process.env.WORKFLOW_STATE_PATH) {
  console.error('[recalculate-state] WORKFLOW_STATE_PATH is required; run through the native resume procedure or set the native state path explicitly.');
  process.exit(2);
}

const statePath = process.env.WORKFLOW_STATE_PATH;
const normalizedStatePath = normalizeRel(
  path.isAbsolute(statePath) ? path.relative(cwd, statePath) : statePath
);
const lockDir = `${statePath}.lock`;
const lockTimeoutMs = 5000;
const lockRetryMs = 25;
const lockStaleMs = 30000;
const relevantPathRe = new RegExp(
  process.env.GATE_RELEVANT_PATH_RE ||
  '^(src|lib|app|pkg|source|test|tests|spec|__tests__|docs|design|memory|agents|\\.claude/(commands|hooks|git-hooks|gates|workflow)|\\.codex/(commands|hooks|git-hooks|gates|workflow)|\\.opencode/(commands|hooks|git-hooks|gates|workflow))/|^(\\.claude|\\.codex|\\.opencode)/COMMANDS\\.md$|(^|/)(AGENTS\\.md|CLAUDE\\.md|WORKFLOW\\.md|PROJECT\\.md|README\\.md|memory_system\\.md|opencode\\.json|settings\\.json|settings\\.json\\.template|package(-lock)?\\.json|pnpm-lock\\.yaml|yarn\\.lock|Cargo\\.(toml|lock)|go\\.(mod|sum)|pyproject\\.toml|requirements.*\\.txt|pom\\.xml|build\\.gradle|CMakeLists\\.txt)$'
);
const evidencePathRe = new RegExp(
  process.env.GATE_EVIDENCE_PATH_RE ||
  '^dev_notes/(test_runs|review_evidence|gate_evidence|proofs)/|^(\\.claude|\\.codex|\\.opencode)/(test_runs|review_evidence|gate_evidence|proofs)/'
);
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

function sleepMs(ms) {
  Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
}

function git(args) {
  return execFileSync('git', args, {
    cwd,
    encoding: 'utf8',
    stdio: ['ignore', 'pipe', 'ignore'],
    timeout: 5000,
  }).trim();
}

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

function gitPaths(args) {
  const out = git(args);
  return out ? out.split('\n').filter(Boolean) : [];
}

function changedPaths() {
  return [
    ...gitPaths(['diff', '--name-only', '--diff-filter=ACMRD']),
    ...gitPaths(['diff', '--cached', '--name-only', '--diff-filter=ACMRD']),
    ...gitPaths(['ls-files', '--others', '--exclude-standard']),
  ].filter((value, index, array) => array.indexOf(value) === index);
}

function newestMtime(paths) {
  let newest = 0;
  let indexMtime = 0;
  for (const rel of paths) {
    try {
      newest = Math.max(newest, fs.statSync(path.join(cwd, rel)).mtimeMs);
    } catch {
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

function hasText(value) {
  return typeof value === 'string' && value.trim().length > 0;
}

function looksLikePath(value) {
  if (!value || /^https?:\/\//i.test(value)) return false;
  if (value.includes('/') || value.includes('\\')) return true;
  return /\.(log|txt|json|xml|tap|out|err|md)$/i.test(value);
}

function evidenceText(value) {
  if (!looksLikePath(value)) return '';
  const file = path.resolve(cwd, value);
  if (!fs.existsSync(file)) return '';
  try {
    return fs.readFileSync(file, 'utf8');
  } catch {
    return 'external review evidence unavailable';
  }
}

function stripMarkdownCode(value) {
  return String(value || '')
    .replace(/```[\s\S]*?```/g, '')
    .replace(/~~~[\s\S]*?~~~/g, '')
    .replace(/`[^`\n]*`/g, '');
}

function hasValidExternalReviewProof(state) {
  if (!hasText(state.last_external_review_by)) return false;
  if (!hasText(state.last_external_review_evidence)) return false;
  if (!hasText(state.last_external_review_source)) return false;
  if (!hasText(state.last_external_review_tree)) return false;
  if (!allowedExternalSources.has(String(state.last_external_review_source).trim())) return false;
  if (String(state.last_external_review_verdict || '').trim() !== 'clean') return false;
  const weakValues = [
    state.last_external_review_by,
    stripMarkdownCode(state.last_external_review_evidence),
    state.last_external_review_source,
    stripMarkdownCode(evidenceText(state.last_external_review_evidence)),
  ];
  return !weakValues.some(value => weakExternalReviewRe.test(String(value)));
}

function readStateUnlocked() {
  try {
    return JSON.parse(fs.readFileSync(statePath, 'utf8'));
  } catch (err) {
    if (err && err.code === 'ENOENT') return {};
    throw err;
  }
}

function acquireLock() {
  fs.mkdirSync(path.dirname(statePath), { recursive: true });
  const start = Date.now();
  while (true) {
    try {
      fs.mkdirSync(lockDir);
      return () => {
        try { fs.rmSync(lockDir, { recursive: true, force: true }); } catch {}
      };
    } catch (err) {
      if (!err || err.code !== 'EEXIST') throw err;
      try {
        const stat = fs.statSync(lockDir);
        if (Date.now() - stat.mtimeMs > lockStaleMs) {
          fs.rmSync(lockDir, { recursive: true, force: true });
          continue;
        }
      } catch {
        continue;
      }
      if (Date.now() - start > lockTimeoutMs) {
        throw new Error(`timed out waiting for workflow state lock: ${lockDir}`);
      }
      sleepMs(lockRetryMs);
    }
  }
}

function atomicWriteJson(file, state) {
  const dir = path.dirname(file);
  fs.mkdirSync(dir, { recursive: true });
  const tmp = path.join(dir, `.${path.basename(file)}.${process.pid}.${Date.now()}.tmp`);
  const fd = fs.openSync(tmp, 'w');
  try {
    fs.writeFileSync(fd, JSON.stringify(state, null, 2) + '\n');
    fs.fsyncSync(fd);
  } finally {
    fs.closeSync(fd);
  }
  fs.renameSync(tmp, file);
}

function updateState(mutator) {
  let release;
  try {
    release = acquireLock();
    const state = readStateUnlocked();
    const changed = mutator(state) !== false;
    if (changed) {
      atomicWriteJson(statePath, state);
    }
    return changed;
  } finally {
    if (release) release();
  }
}

const relevant = changedPaths().filter(file => relevantPathRe.test(file) && !isEvidenceOrStatePath(file));
const newestRelevantMtime = newestMtime(relevant);
const now = new Date().toISOString();
let result = null;

function sameStringArray(left, right) {
  if (!Array.isArray(left) || left.length !== right.length) return false;
  return left.every((value, index) => value === right[index]);
}

const wrote = updateState(state => {
  const lastUnit = parseTime(state.last_unit_test);
  const lastSelfReview = parseTime(state.last_self_review);
  const lastExternalReview = parseTime(state.last_external_review);
  const hasSelfReview = lastSelfReview && hasText(state.last_self_review_by) && hasText(state.last_self_review_evidence);
  const hasExternalReviewProof = lastExternalReview && hasValidExternalReviewProof(state);
  const reviewersDistinct = hasText(state.last_self_review_by) &&
    hasText(state.last_external_review_by) &&
    state.last_self_review_by.trim() !== state.last_external_review_by.trim();

  const nextTestPending = relevant.length > 0 && (!lastUnit || lastUnit < newestRelevantMtime);
  let nextReviewPending = Boolean(state.review_pending);
  if (relevant.length > 0) {
    nextReviewPending = !hasSelfReview ||
      !hasExternalReviewProof ||
      !reviewersDistinct ||
      lastSelfReview < newestRelevantMtime ||
      lastExternalReview < newestRelevantMtime;
  } else if (state.review_pending && hasSelfReview && hasExternalReviewProof && reviewersDistinct) {
    nextReviewPending = false;
  }

  result = {
    relevant,
    test_pending: nextTestPending,
    review_pending: nextReviewPending,
    workflow_enforcement: state.workflow_enforcement || 'active',
  };

  const hasPreviousRelevantArray = Array.isArray(state.last_recalculate_relevant_paths);
  const previousRelevant = hasPreviousRelevantArray ? state.last_recalculate_relevant_paths : [];
  const changed = Boolean(state.test_pending) !== nextTestPending ||
    Boolean(state.review_pending) !== nextReviewPending;

  if (!changed) return false;

  state.last_recalculate = now;
  state.last_recalculate_relevant_paths = relevant;
  state.test_pending = nextTestPending;
  state.review_pending = nextReviewPending;
});

const saved = readStateUnlocked();
if (wrote && (saved.last_recalculate !== now || !Array.isArray(saved.last_recalculate_relevant_paths))) {
  console.error('[recalculate-state] failed to verify workflow state update.');
  process.exit(1);
}

const report = result || {
  relevant: Array.isArray(saved.last_recalculate_relevant_paths) ? saved.last_recalculate_relevant_paths : [],
  test_pending: Boolean(saved.test_pending),
  review_pending: Boolean(saved.review_pending),
  workflow_enforcement: saved.workflow_enforcement || 'active',
};
console.log(`recalculate-state: relevant=${report.relevant.length} test_pending=${Boolean(report.test_pending)} review_pending=${Boolean(report.review_pending)} workflow_enforcement=${report.workflow_enforcement}${wrote ? '' : ' no_change=true'}`);
