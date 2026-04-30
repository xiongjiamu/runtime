import fs from 'node:fs';
import path from 'node:path';

const DEFAULT_STATE = {
  recall_topics_hinted: [],
  last_recall_hint_ts: null,
  memory_drift_files: [],
  memory_drift_wrong_direction: false,
  memory_drift_file: null,
  memory_drift_side: null,
  memory_drift_ts: null,
  memory_last_sync_ts: null,
  last_pre_compact_snapshot: null,
};

function sleepMs(ms) {
  Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
}

export function createStateManager(statePath, cwd = process.cwd()) {
  if (!statePath || statePath.includes('{') || statePath.includes('}')) {
    throw new Error('runtime workflow state path is not configured');
  }
  const resolved = path.resolve(cwd, statePath);
  const lockDir = `${resolved}.lock`;

  function readState() {
    try {
      return { ...DEFAULT_STATE, ...JSON.parse(fs.readFileSync(resolved, 'utf8')) };
    } catch {
      return { ...DEFAULT_STATE };
    }
  }

  function acquireLock() {
    fs.mkdirSync(path.dirname(resolved), { recursive: true });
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
          if (Date.now() - stat.mtimeMs > 30000) {
            fs.rmSync(lockDir, { recursive: true, force: true });
            continue;
          }
        } catch {
          continue;
        }
        if (Date.now() - start > 5000) throw new Error(`state lock timeout: ${lockDir}`);
        sleepMs(25);
      }
    }
  }

  function writeState(state) {
    fs.mkdirSync(path.dirname(resolved), { recursive: true });
    const tmp = path.join(path.dirname(resolved), `.${path.basename(resolved)}.${process.pid}.${Date.now()}.tmp`);
    fs.writeFileSync(tmp, JSON.stringify(state, null, 2) + '\n');
    fs.renameSync(tmp, resolved);
  }

  function updateState(mutator) {
    let release;
    try {
      release = acquireLock();
      const state = readState();
      const next = mutator(state) || state;
      writeState(next);
      return next;
    } finally {
      if (release) release();
    }
  }

  return { readState, writeState, updateState, statePath: resolved };
}
