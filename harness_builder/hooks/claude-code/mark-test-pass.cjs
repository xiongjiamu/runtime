#!/usr/bin/env node
// Mark Test Pass — explicit state update after a test skill verifies success.
// Platform: Claude Code (.claude/hooks/workflow/) or any Node-capable platform.
//
// Why this exists:
// - Skill invocation is not proof that tests ran; it only means the procedure
//   was loaded.
// - Bash command-shape detection is useful as a fallback, but project test
//   commands are too varied for regex to be the primary truth source.
//
// Usage from a ported test skill, after the test command exits 0:
//   node .claude/hooks/workflow/mark-test-pass.cjs unit --command "npm test" --evidence "dev_notes/test_runs/unit-20260425T120000Z.log"
//   node .claude/hooks/workflow/mark-test-pass.cjs smoke --command "npm run smoke" --evidence "dev_notes/test_runs/smoke-20260425T120000Z.log"

const fs = require('fs');
const path = require('path');
const { updateState, STATE_PATH } = require('./state.cjs');

const VALID_KINDS = new Set(['unit', 'smoke', 'integration', 'system', 'perf', 'stress']);

function usage() {
  console.error('Usage: node .claude/hooks/workflow/mark-test-pass.cjs <unit|smoke|integration|system|perf|stress> --command "<test command>" --evidence "<log path or evidence summary>"');
}

function parseArgs(argv) {
  const out = {
    kind: String(argv[2] || 'unit').toLowerCase(),
    command: '',
    evidence: '',
  };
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

function requireEvidence(args) {
  if (!VALID_KINDS.has(args.kind)) {
    usage();
    process.exit(2);
  }
  if (!args.command || !args.evidence) {
    console.error('[mark-test-pass] refusing to stamp test success without --command and --evidence');
    usage();
    process.exit(2);
  }
  if (looksLikePath(args.evidence) && !fs.existsSync(path.resolve(process.cwd(), args.evidence))) {
    console.error(`[mark-test-pass] evidence path does not exist: ${args.evidence}`);
    process.exit(2);
  }
}

function looksLikePath(value) {
  if (/^https?:\/\//i.test(value)) return false;
  if (value.includes('/') || value.includes('\\')) return true;
  return /\.(log|txt|json|xml|tap|out|err|md)$/i.test(value);
}

function verifyWrite(label, predicate) {
  let saved = null;
  try {
    if (fs.statSync(STATE_PATH).isFile()) {
      saved = JSON.parse(fs.readFileSync(STATE_PATH, 'utf8'));
    }
  } catch {
    saved = null;
  }
  if (saved && predicate(saved)) return;
  console.error(`[mark-test-pass] failed to verify workflow state update for ${label}`);
  process.exit(1);
}

const args = parseArgs(process.argv);
requireEvidence(args);
const kind = args.kind;
const now = new Date().toISOString();

if (kind === 'unit') {
  const ok = updateState(state => {
    state.last_unit_test = now;
    state.last_unit_test_command = args.command;
    state.last_unit_test_evidence = args.evidence;
    state.dirty = false;
    state.edit_count = 0;
    state.files_changed = [];
  });
  if (!ok) {
    console.error('[mark-test-pass] failed to update workflow state for unit');
    process.exit(1);
  }
  verifyWrite('unit', saved =>
    saved.last_unit_test === now &&
    saved.last_unit_test_command === args.command &&
    saved.last_unit_test_evidence === args.evidence &&
    saved.dirty === false &&
    saved.edit_count === 0 &&
    Array.isArray(saved.files_changed) &&
    saved.files_changed.length === 0
  );
  process.exit(0);
}

if (['smoke', 'integration', 'system', 'perf', 'stress'].includes(kind)) {
  const ok = updateState(state => {
    state.last_smoke_test = now;
    state.last_smoke_test_kind = kind;
    state.last_smoke_test_command = args.command;
    state.last_smoke_test_evidence = args.evidence;
  });
  if (!ok) {
    console.error(`[mark-test-pass] failed to update workflow state for ${kind}`);
    process.exit(1);
  }
  verifyWrite(kind, saved =>
    saved.last_smoke_test === now &&
    saved.last_smoke_test_kind === kind &&
    saved.last_smoke_test_command === args.command &&
    saved.last_smoke_test_evidence === args.evidence
  );
  process.exit(0);
}

usage();
process.exit(2);
