#!/usr/bin/env node
// Native Test Evidence Marker
//
// Platform-neutral helper for repo-native commit gates. Call this only after
// the configured test command exits 0 and the evidence log exists.
//
// Usage:
//   WORKFLOW_STATE_PATH=.codex/workflow_state.json \
//   UNIT_TEST_COMMAND_RE='^npm test$' \
//   UNIT_TEST_EVIDENCE_PASS_RE='(?=[\\s\\S]*# fail 0\\b)(?=[\\s\\S]*# pass [1-9][0-9]*\\b)[\\s\\S]*' \
//   node mark-test-pass.cjs unit --command "npm test" --evidence "dev_notes/test_runs/unit.log"

const fs = require('fs');
const path = require('path');
const crypto = require('crypto');

if (!process.env.WORKFLOW_STATE_PATH) {
  console.error('[mark-test-pass] WORKFLOW_STATE_PATH is required; run through the native test procedure or set the native state path explicitly.');
  process.exit(2);
}

const statePath = process.env.WORKFLOW_STATE_PATH;
const validKinds = new Set(['unit', 'smoke', 'integration', 'system', 'perf', 'stress']);

function usage() {
  console.error('Usage: node mark-test-pass.cjs <unit|smoke|integration|system|perf|stress> --command "<test command>" --evidence "<log path or evidence summary>"');
}

function parseArgs(argv) {
  const out = { kind: String(argv[2] || '').toLowerCase(), command: '', evidence: '' };
  for (let i = 3; i < argv.length; i += 1) {
    const arg = argv[i];
    if (arg === '--command' && i + 1 < argv.length) {
      out.command = String(argv[++i] || '').trim();
    } else if (arg === '--evidence' && i + 1 < argv.length) {
      out.evidence = String(argv[++i] || '').trim();
    } else {
      console.error(`[mark-test-pass] unknown or incomplete argument: ${arg}`);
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

function compileRegexEnv(name, required) {
  const value = process.env[name];
  if (!value) {
    if (required) {
      console.error(`[mark-test-pass] ${name} is required for authoritative unit-test evidence.`);
      process.exit(2);
    }
    return null;
  }
  try {
    return new RegExp(value, 'm');
  } catch (err) {
    console.error(`[mark-test-pass] invalid ${name}: ${err.message}`);
    process.exit(2);
  }
}

function evidenceFile(value) {
  return path.resolve(process.cwd(), value);
}

function validateUnitEvidence(args) {
  const commandRe = compileRegexEnv('UNIT_TEST_COMMAND_RE', true);
  const passRe = compileRegexEnv('UNIT_TEST_EVIDENCE_PASS_RE', true);
  const failRe = compileRegexEnv('UNIT_TEST_EVIDENCE_FAIL_RE', false);

  if (!commandRe.test(args.command)) {
    console.error(`[mark-test-pass] unit test command is not accepted for authoritative evidence: ${args.command}`);
    process.exit(2);
  }

  if (!looksLikePath(args.evidence)) {
    console.error('[mark-test-pass] unit test evidence must be a repo-local log file, not an inline summary.');
    process.exit(2);
  }

  const file = evidenceFile(args.evidence);
  if (!fs.existsSync(file)) {
    console.error(`[mark-test-pass] evidence path does not exist: ${args.evidence}`);
    process.exit(2);
  }

  let body = '';
  try {
    body = fs.readFileSync(file, 'utf8');
  } catch {
    console.error(`[mark-test-pass] evidence path is unreadable: ${args.evidence}`);
    process.exit(2);
  }

  if (failRe && failRe.test(body)) {
    console.error('[mark-test-pass] unit evidence matches configured failure regex.');
    process.exit(2);
  }

  if (!passRe.test(body)) {
    console.error('[mark-test-pass] unit evidence does not match configured passing-test regex.');
    process.exit(2);
  }

  return crypto.createHash('sha256').update(body).digest('hex');
}

function readState() {
  try {
    return JSON.parse(fs.readFileSync(statePath, 'utf8'));
  } catch (err) {
    if (err && err.code === 'ENOENT') return {};
    throw err;
  }
}

function writeState(state) {
  const dir = path.dirname(statePath);
  fs.mkdirSync(dir, { recursive: true });
  const tmp = path.join(dir, `.${path.basename(statePath)}.${process.pid}.${Date.now()}.tmp`);
  fs.writeFileSync(tmp, JSON.stringify(state, null, 2) + '\n');
  fs.renameSync(tmp, statePath);
}

const args = parseArgs(process.argv);
if (!validKinds.has(args.kind) || !args.command || !args.evidence) {
  usage();
  process.exit(2);
}

if (looksLikePath(args.evidence) && !fs.existsSync(evidenceFile(args.evidence))) {
  console.error(`[mark-test-pass] evidence path does not exist: ${args.evidence}`);
  process.exit(2);
}

const unitEvidenceSha256 = args.kind === 'unit' ? validateUnitEvidence(args) : '';

const now = new Date().toISOString();
const state = readState();

if (args.kind === 'unit') {
  state.last_unit_test = now;
  state.last_unit_test_command = args.command;
  state.last_unit_test_evidence = args.evidence;
  state.last_unit_test_evidence_sha256 = unitEvidenceSha256;
  state.test_pending = false;
  state.dirty = false;
  state.edit_count = 0;
  state.files_changed = [];
} else {
  state.last_smoke_test = now;
  state.last_smoke_test_kind = args.kind;
  state.last_smoke_test_command = args.command;
  state.last_smoke_test_evidence = args.evidence;
}

writeState(state);

const saved = readState();
if (args.kind === 'unit') {
  if (
    saved.last_unit_test !== now ||
    saved.last_unit_test_command !== args.command ||
    saved.last_unit_test_evidence !== args.evidence ||
    saved.last_unit_test_evidence_sha256 !== unitEvidenceSha256
  ) {
    console.error('[mark-test-pass] failed to verify unit-test state update.');
    process.exit(1);
  }
}

console.log(`mark-test-pass: ${args.kind} ok`);
