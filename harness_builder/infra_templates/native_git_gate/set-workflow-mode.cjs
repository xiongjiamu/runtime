#!/usr/bin/env node
// Native Workflow Mode Setter
//
// User-facing procedures call this helper instead of hand-editing workflow
// state. It toggles workflow enforcement between active and paused while
// preserving existing test/review debt for later reactivation.
//
// Usage:
//   WORKFLOW_STATE_PATH=.codex/workflow_state.json node set-workflow-mode.cjs pause --reason "manual cleanup" --by "user"
//   WORKFLOW_STATE_PATH=.codex/workflow_state.json node set-workflow-mode.cjs activate --by "user"
//   WORKFLOW_STATE_PATH=.codex/workflow_state.json node set-workflow-mode.cjs status

const fs = require('fs');
const path = require('path');

if (!process.env.WORKFLOW_STATE_PATH) {
  console.error('[set-workflow-mode] WORKFLOW_STATE_PATH is required; run through the native workflow procedure or set the native state path explicitly.');
  process.exit(2);
}

const statePath = process.env.WORKFLOW_STATE_PATH;
const lockDir = `${statePath}.lock`;
const lockTimeoutMs = 5000;
const lockRetryMs = 25;
const lockStaleMs = 30000;

const actionAliases = new Map([
  ['pause', { mode: 'paused', canonical: 'pause' }],
  ['paused', { mode: 'paused', canonical: 'pause' }],
  ['stop', { mode: 'paused', canonical: 'pause' }],
  ['off', { mode: 'paused', canonical: 'pause' }],
  ['activate', { mode: 'active', canonical: 'activate' }],
  ['active', { mode: 'active', canonical: 'activate' }],
  ['start', { mode: 'active', canonical: 'activate' }],
  ['on', { mode: 'active', canonical: 'activate' }],
]);

function usage() {
  console.error('Usage: node set-workflow-mode.cjs <pause|activate|status> [--reason "<reason>"] [--by "<actor>"]');
  console.error('Aliases: stop/off -> pause; start/on/active -> activate.');
}

function sleepMs(ms) {
  Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
}

function parseArgs(argv) {
  const out = {
    action: String(argv[2] || '').trim().toLowerCase(),
    reason: '',
    by: 'user',
  };
  for (let i = 3; i < argv.length; i += 1) {
    const arg = argv[i];
    if (arg === '--reason' && i + 1 < argv.length) {
      out.reason = String(argv[++i] || '').trim();
    } else if (arg === '--by' && i + 1 < argv.length) {
      out.by = String(argv[++i] || '').trim() || 'user';
    } else {
      console.error(`[set-workflow-mode] unknown or incomplete argument: ${arg}`);
      usage();
      process.exit(2);
    }
  }
  return out;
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
if (args.action === 'status') {
  const state = readStateUnlocked();
  const mode = String(state.workflow_enforcement || 'active').trim() || 'active';
  console.log(`workflow-enforcement: ${mode}`);
  if (state.workflow_enforcement_reason) console.log(`reason: ${state.workflow_enforcement_reason}`);
  if (state.workflow_enforcement_changed_at) console.log(`changed_at: ${state.workflow_enforcement_changed_at}`);
  if (state.workflow_enforcement_changed_by) console.log(`changed_by: ${state.workflow_enforcement_changed_by}`);
  process.exit(0);
}

const normalized = actionAliases.get(args.action);
if (!normalized) {
  usage();
  process.exit(2);
}
const normalizedMode = normalized.mode;
const normalizedAction = normalized.canonical;

const now = new Date().toISOString();
const reason = args.reason || (normalizedMode === 'paused' ? 'user requested workflow pause' : 'user requested workflow activation');

try {
  updateState(state => {
    state.workflow_enforcement = normalizedMode;
    state.workflow_enforcement_reason = reason;
    state.workflow_enforcement_changed_at = now;
    state.workflow_enforcement_changed_by = args.by || 'user';
  });
} catch (err) {
  console.error(`[set-workflow-mode] ${err && err.message ? err.message : 'failed to update workflow state'}`);
  process.exit(1);
}

const saved = readStateUnlocked();
if (saved.workflow_enforcement !== normalizedMode || saved.workflow_enforcement_changed_at !== now) {
  console.error('[set-workflow-mode] failed to verify workflow state update.');
  process.exit(1);
}

if (args.action !== normalizedAction && args.action !== normalizedMode) {
  console.log(`set-workflow-mode: interpreting "${args.action}" as "${normalizedAction}"`);
}
console.log(`workflow-enforcement: ${normalizedMode}`);
if (normalizedMode === 'paused') {
  console.log('workflow-enforcement: advisory workflow-debt gates are paused; staged relevant files still require unit/review proof; memory integrity remains active.');
} else {
  console.log('workflow-enforcement: active; existing test/review debt was not cleared.');
}
