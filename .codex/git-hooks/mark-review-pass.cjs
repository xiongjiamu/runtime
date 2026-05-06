#!/usr/bin/env node
// Native Review Marker
//
// Platform-neutral helper for repo-native commit gates. Call this only after a
// real self-review or external review completes cleanly.
//
// Usage:
//   WORKFLOW_STATE_PATH=.codex/workflow_state.json node mark-review-pass.cjs self --reviewer "agent-main" --evidence "review self: no findings"
//   WORKFLOW_STATE_PATH=.codex/workflow_state.json node mark-review-pass.cjs external --reviewer "reviewer-2" --source "fresh-agent" --evidence "logs/external-review.log" --tree "scope:v1:..." --verdict clean

const fs = require('fs');
const path = require('path');

const cwd = process.cwd();
if (!process.env.WORKFLOW_STATE_PATH) {
  console.error('[mark-review-pass] WORKFLOW_STATE_PATH is required; run through the native review procedure or set the native state path explicitly.');
  process.exit(2);
}

const statePath = process.env.WORKFLOW_STATE_PATH;
const lockDir = `${statePath}.lock`;
const lockTimeoutMs = 5000;
const lockRetryMs = 25;
const lockStaleMs = 30000;

const weakExternalReviewRe = new RegExp(
  process.env.EXTERNAL_REVIEW_WEAK_RE ||
  '(same[-_ ]?context|only[-_ ]?self[-_ ]?review|self[-_ ]?review[-_ ]?(only|as[-_ ]?external)|my[-_ ]?self[-_ ]?review|author[-_ ]?self[-_ ]?review|\\blimited(?:[-_ ]+(?:external|independent|fresh|separate|\\+?2))*[-_ ]+(review|provenance|scope|context|pass|check|audit)\\b|\\b(review|provenance|scope|context)[-_ ]?limited\\b|\\bfallback\\b|\\bunavailable\\b|\\bnot[-_ ]+available\\b|\\bno[-_ ]+(separate|independent|fresh)\\b|codex[-_ ]?fresh[-_ ]?context[-_ ]?limited|set[-_ ]?up[-_ ]?agent|post[-_ ]?init|benchmark[-_ ]?(confirmation|operator|default|placeholder)|operator[-_ ]?(default|confirmation)|helper[-_ ]?plumbing|workflow[-_ ]state[-_ ]helper)',
  'i'
);
const allowedExternalSources = new Set(
  (process.env.EXTERNAL_REVIEW_ALLOWED_SOURCES || 'human,external-tool,fresh-agent,ci-review')
    .split(',')
    .map(value => value.trim())
    .filter(Boolean)
);

function usage() {
  console.error('Usage: node mark-review-pass.cjs <self|external> --reviewer "<identity>" --evidence "<log path or evidence summary>" [--source "<human|external-tool|fresh-agent|ci-review>"] [--tree "<staged tree sha>"] [--verdict clean]');
}

function sleepMs(ms) {
  Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
}

function parseArgs(argv) {
  const out = {
    kind: String(argv[2] || '').toLowerCase(),
    reviewer: '',
    evidence: '',
    source: '',
    tree: '',
    verdict: '',
  };
  for (let i = 3; i < argv.length; i += 1) {
    const arg = argv[i];
    if (arg === '--reviewer' && i + 1 < argv.length) {
      out.reviewer = String(argv[++i] || '').trim();
    } else if (arg === '--evidence' && i + 1 < argv.length) {
      out.evidence = String(argv[++i] || '').trim();
    } else if (arg === '--source' && i + 1 < argv.length) {
      out.source = String(argv[++i] || '').trim();
    } else if (arg === '--tree' && i + 1 < argv.length) {
      out.tree = String(argv[++i] || '').trim();
    } else if (arg === '--verdict' && i + 1 < argv.length) {
      out.verdict = String(argv[++i] || '').trim();
    } else {
      console.error(`[mark-review-pass] unknown or incomplete argument: ${arg}`);
      usage();
      process.exit(2);
    }
  }
  return out;
}

function looksLikePath(value) {
  if (/^https?:\/\//i.test(value)) return false;
  if (value.includes('/') || value.includes('\\')) return true;
  return /\.(log|txt|json|xml|tap|out|err|md)$/i.test(value);
}

function evidenceText(args) {
  if (!args.evidence || !looksLikePath(args.evidence)) return '';
  const file = path.resolve(cwd, args.evidence);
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

function hasExternalToolProof(args) {
  if (/^https?:\/\//i.test(args.evidence)) return true;
  const text = evidenceText(args);
  return /(^|\n)\s*(tool command|tool run|external tool|review tool|report url|job url|ci job)\s*:/i.test(text);
}

function requireEvidence(args) {
  if (args.kind !== 'self' && args.kind !== 'external') {
    usage();
    process.exit(2);
  }
  if (!args.reviewer || !args.evidence) {
    console.error('[mark-review-pass] refusing to stamp review success without --reviewer and --evidence');
    usage();
    process.exit(2);
  }
  if (looksLikePath(args.evidence) && !fs.existsSync(path.resolve(cwd, args.evidence))) {
    console.error(`[mark-review-pass] evidence path does not exist: ${args.evidence}`);
    process.exit(2);
  }
  if (args.kind === 'external') {
    if (!args.source) {
      console.error('[mark-review-pass] external review requires --source.');
      process.exit(2);
    }
    if (!allowedExternalSources.has(args.source)) {
      console.error(`[mark-review-pass] external review source is not allowed: ${args.source}`);
      process.exit(2);
    }
    if (!args.verdict) {
      console.error('[mark-review-pass] external review requires --verdict clean.');
      process.exit(2);
    }
    if (args.verdict !== 'clean') {
      console.error(`[mark-review-pass] external review verdict is not clean: ${args.verdict}`);
      process.exit(2);
    }
    if (!args.tree || !/^scope:v1:[a-f0-9]{64}$/i.test(args.tree)) {
      console.error('[mark-review-pass] external review requires --tree from the configured pre-commit --print-review-scope wrapper.');
      process.exit(2);
    }
    const weakValues = [
      args.reviewer,
      stripMarkdownCode(args.evidence),
      args.source,
      stripMarkdownCode(evidenceText(args)),
    ];
    if (weakValues.some(value => weakExternalReviewRe.test(String(value)))) {
      console.error('[mark-review-pass] refusing weak or limited external review provenance.');
      process.exit(2);
    }
    if (args.source === 'external-tool' && !hasExternalToolProof(args)) {
      console.error('[mark-review-pass] external-tool review requires a report URL or evidence file with tool command/run metadata.');
      process.exit(2);
    }
  }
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
    mutator(state);
    atomicWriteJson(statePath, state);
  } finally {
    if (release) release();
  }
}

const args = parseArgs(process.argv);
requireEvidence(args);
const now = new Date().toISOString();
const externalVerdict = args.kind === 'external' ? args.verdict : '';

try {
  updateState(state => {
    const other = args.kind === 'self' ? state.last_external_review_by : state.last_self_review_by;
    if (other && String(other).trim() === args.reviewer) {
      throw new Error('self-review and external-review identities must be distinct');
    }
    if (args.kind === 'self') {
      state.last_self_review = now;
      state.last_self_review_by = args.reviewer;
      state.last_self_review_evidence = args.evidence;
    } else {
      state.last_external_review = now;
      state.last_external_review_by = args.reviewer;
      state.last_external_review_evidence = args.evidence;
      state.last_external_review_source = args.source;
      state.last_external_review_tree = args.tree || '';
      state.last_external_review_verdict = externalVerdict;
    }
    const completePair = state.last_self_review &&
      state.last_external_review &&
      state.last_self_review_by &&
      state.last_external_review_by &&
      String(state.last_self_review_by).trim() !== String(state.last_external_review_by).trim() &&
      state.last_self_review_evidence &&
      state.last_external_review_evidence;
    if (completePair) state.review_pending = false;
  });
} catch (err) {
  console.error(`[mark-review-pass] ${err && err.message ? err.message : 'failed to update workflow state'}`);
  process.exit(1);
}

let saved;
try {
  saved = JSON.parse(fs.readFileSync(statePath, 'utf8'));
} catch {
  saved = null;
}
const prefix = args.kind === 'self' ? 'last_self_review' : 'last_external_review';
if (!saved || saved[prefix] !== now || saved[`${prefix}_by`] !== args.reviewer || saved[`${prefix}_evidence`] !== args.evidence) {
  console.error(`[mark-review-pass] failed to verify workflow state update for ${args.kind}`);
  process.exit(1);
}
if (args.kind === 'external') {
  if (
    saved.last_external_review_source !== args.source ||
    saved.last_external_review_tree !== (args.tree || '') ||
    saved.last_external_review_verdict !== externalVerdict
  ) {
    console.error('[mark-review-pass] failed to verify external review proof metadata.');
    process.exit(1);
  }
}
