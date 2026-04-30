import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';

const DEFAULT_SKIP_BASENAMES = ['README.md', 'feedback_README.md', 'feedback_template.md'];
const DEFAULT_SKIP_PREFIXES = ['lessons_learned'];

function stripTrailingSep(value) {
  if (!value) return value;
  return value.length > 1 && value.endsWith(path.sep) ? value.slice(0, -1) : value;
}

function claudeCodeAutoMemoryDir(cwd) {
  if (process.env.CLAUDECODE !== '1') return '';
  const slug = String(cwd || process.cwd()).replace(/[^a-zA-Z0-9]/g, '-');
  return path.join(os.homedir(), '.claude', 'projects', slug, 'memory');
}

function resolveAutoMemoryDir(options, cwd) {
  if (options.mode === 'repo-only' || options.auto_memory === false) return '';
  if (options.auto_memory_dir) return stripTrailingSep(path.resolve(cwd, options.auto_memory_dir));
  const envName = options.auto_memory_env || 'HARNESS_AUTO_MEMORY_DIR';
  if (process.env[envName]) return stripTrailingSep(path.resolve(cwd, process.env[envName]));
  if (process.env.CLAUDE_AUTO_MEMORY_DIR) {
    return stripTrailingSep(path.resolve(cwd, process.env.CLAUDE_AUTO_MEMORY_DIR));
  }
  return stripTrailingSep(claudeCodeAutoMemoryDir(cwd));
}

function canonicalSide(basename) {
  if (basename === 'MEMORY.md') return 'auto';
  if (basename === 'MEMORY_INDEX.md') return 'auto';
  if (basename.startsWith('feedback_') && basename.endsWith('.md')) return 'auto';
  return 'repo';
}

function isSkipped(basename, options) {
  const skipBasenames = new Set(options.skip_basenames || DEFAULT_SKIP_BASENAMES);
  const skipPrefixes = options.skip_prefixes || DEFAULT_SKIP_PREFIXES;
  if (skipBasenames.has(basename)) return true;
  return skipPrefixes.some(prefix => basename.startsWith(prefix));
}

function classifyPath(filePath, ctx, options) {
  if (!filePath) return null;
  const cwd = ctx.cwd || process.cwd();
  const autoDir = resolveAutoMemoryDir(options, cwd);
  if (!autoDir) return null;

  const repoDir = path.resolve(cwd, options.repo_memory_dir || 'memory');
  const abs = path.isAbsolute(filePath) ? filePath : path.resolve(cwd, filePath);
  let side = null;
  let rel = null;

  if (abs.startsWith(`${autoDir}${path.sep}`)) {
    side = 'auto';
    rel = abs.slice(autoDir.length + 1);
  } else if (abs.startsWith(`${repoDir}${path.sep}`)) {
    side = 'repo';
    rel = abs.slice(repoDir.length + 1);
  } else {
    return null;
  }

  if (rel.includes(path.sep) || !rel.endsWith('.md')) return null;
  if (isSkipped(rel, options)) return null;
  return { basename: rel, side, autoDir, repoDir };
}

function filesEqual(a, b) {
  try {
    return fs.existsSync(a) && fs.existsSync(b) && fs.readFileSync(a).equals(fs.readFileSync(b));
  } catch {
    return false;
  }
}

function syncCanonicalToMirror(info, canonSide) {
  const autoPath = path.join(info.autoDir, info.basename);
  const repoPath = path.join(info.repoDir, info.basename);
  const src = canonSide === 'auto' ? autoPath : repoPath;
  const dst = canonSide === 'auto' ? repoPath : autoPath;

  if (!fs.existsSync(src)) return { ok: false, reason: 'canonical missing' };
  if (filesEqual(src, dst)) return { ok: true, noop: true };

  try {
    fs.mkdirSync(path.dirname(dst), { recursive: true });
    fs.copyFileSync(src, dst);
    return { ok: true, noop: false };
  } catch (err) {
    return { ok: false, reason: err.message };
  }
}

function legacyScalarsFor(drifts) {
  const head = drifts[0];
  if (!head) {
    return {
      memory_drift_wrong_direction: false,
      memory_drift_file: null,
      memory_drift_side: null,
      memory_drift_ts: null,
    };
  }
  return {
    memory_drift_wrong_direction: true,
    memory_drift_file: head.file,
    memory_drift_side: head.side,
    memory_drift_ts: head.ts,
  };
}

function addPath(paths, value) {
  if (!value || typeof value !== 'string') return;
  paths.add(value);
}

function addPathArray(paths, value) {
  if (!Array.isArray(value)) return;
  for (const item of value) {
    if (typeof item === 'string') {
      addPath(paths, item);
    } else if (item && typeof item === 'object') {
      addPath(paths, item.file_path || item.filePath || item.path || item.new_path || item.old_path);
    }
  }
}

function addPatchPaths(paths, value) {
  if (!value || typeof value !== 'string') return;
  const linePatterns = [
    /^\*\*\* (?:Add|Update|Delete) File:\s+(.+)$/gm,
    /^\*\*\* Move to:\s+(.+)$/gm,
    /^diff --git a\/.+ b\/(.+)$/gm,
  ];
  for (const re of linePatterns) {
    for (const match of value.matchAll(re)) addPath(paths, match[1].trim());
  }
}

function filePathsFromEvent(event) {
  const args = event.args || {};
  const paths = new Set();
  addPath(paths, args.file_path || args.filePath || args.path);
  addPathArray(paths, args.file_paths || args.filePaths || args.paths);
  addPathArray(paths, args.files || args.edits || args.changes);
  addPatchPaths(paths, args.patch || args.diff || args.input || args.command || args.text);
  return [...paths];
}

function updateDriftState(ctx, mutator, fallbackState) {
  if (typeof ctx.updateState === 'function') return ctx.updateState(mutator);
  return mutator({ ...(fallbackState || {}) });
}

function processPath(filePath, event, ctx) {
  const options = ctx.options || {};
  const info = classifyPath(filePath, ctx, options);
  if (!info) return null;

  const canonSide = canonicalSide(info.basename);

  if (info.side === canonSide) {
    const result = syncCanonicalToMirror(info, canonSide);
    if (!result.ok) {
      return {
        action: 'warn',
        message: `[memory-sync] ${info.basename} sync failed: ${result.reason}. Run the memory sync/lint procedure.`,
      };
    }

    let beforeCount = 0;
    let drifts = [];
    const nextState = updateDriftState(ctx, state => {
      const existing = Array.isArray(state.memory_drift_files) ? state.memory_drift_files : [];
      beforeCount = existing.length;
      drifts = existing.filter(drift => drift.file !== info.basename);
      const stateDelta = {
        memory_drift_files: drifts,
        ...legacyScalarsFor(drifts),
      };
      if (!result.noop) stateDelta.memory_last_sync_ts = new Date().toISOString();
      return { ...state, ...stateDelta };
    }, ctx.state);

    if (typeof ctx.updateState !== 'function') {
      const stateDelta = {
        memory_drift_files: drifts,
        ...legacyScalarsFor(drifts),
      };
      if (!result.noop) stateDelta.memory_last_sync_ts = nextState.memory_last_sync_ts;
      return result.noop && beforeCount === drifts.length
        ? { action: 'allow', state_delta: stateDelta }
        : {
            action: 'warn',
            message: `[memory-sync] ${info.basename} (${canonSide}-canonical) synced to mirror.` +
              (drifts.length > 0
                ? ` Remaining drift: ${drifts.map(drift => drift.file).join(', ')}.`
                : ' Drift debt cleared.'),
            state_delta: stateDelta,
          };
    }

    if (beforeCount !== drifts.length || !result.noop) {
      const suffix = drifts.length > 0
        ? ` Remaining drift: ${drifts.map(drift => drift.file).join(', ')}.`
        : ' Drift debt cleared.';
      return {
        action: 'warn',
        message: `[memory-sync] ${info.basename} (${canonSide}-canonical) synced to mirror.${suffix}`,
      };
    }
    return { action: 'allow' };
  }

  const now = new Date().toISOString();
  let drifts = [];
  const nextState = updateDriftState(ctx, state => {
    const existing = Array.isArray(state.memory_drift_files) ? state.memory_drift_files : [];
    drifts = existing.filter(drift => drift.file !== info.basename);
    drifts.push({ file: info.basename, side: info.side, ts: now });
    return {
      ...state,
      memory_drift_files: drifts,
      ...legacyScalarsFor(drifts),
    };
  }, ctx.state);

  if (typeof ctx.updateState !== 'function') {
    drifts = Array.isArray(nextState.memory_drift_files) ? nextState.memory_drift_files : drifts;
  }

  const canonLocation = canonSide === 'auto'
    ? `<auto-memory>/${info.basename}`
    : `memory/${info.basename}`;
  const editedLocation = info.side === 'auto'
    ? `<auto-memory>/${info.basename}`
    : `memory/${info.basename}`;

  const response = {
    action: 'warn',
    message: [
      '[memory-sync] WRONG-DIRECTION memory edit detected.',
      `File: ${info.basename}`,
      `Edited: ${editedLocation} (${info.side} side)`,
      `Canonical: ${canonLocation} (${canonSide} side)`,
      'The edit was not auto-synced to avoid overwriting the new content.',
      `Re-apply the content to ${canonLocation}; the next canonical-side write will sync and clear drift.`,
    ].join('\n'),
  };
  if (typeof ctx.updateState !== 'function') {
    response.state_delta = {
      memory_drift_files: drifts,
      ...legacyScalarsFor(drifts),
    };
  }
  return response;
}

export function handle(event, ctx) {
  if (!event.kind.startsWith('tool.') || !event.kind.endsWith('.after')) {
    return { action: 'allow' };
  }
  if (!['edit', 'write', 'multiedit', 'apply_patch'].includes(String(event.tool || ''))) {
    return { action: 'allow' };
  }

  const responses = filePathsFromEvent(event)
    .map(filePath => processPath(filePath, event, ctx))
    .filter(Boolean);
  if (responses.length === 0) return { action: 'allow' };

  const warnings = responses.filter(response => response.action === 'warn');
  const stateDelta = responses.reduce((acc, response) => {
    if (response.state_delta) Object.assign(acc, response.state_delta);
    return acc;
  }, {});
  return {
    action: warnings.length > 0 ? 'warn' : 'allow',
    message: warnings.map(response => response.message).filter(Boolean).join('\n') || undefined,
    state_delta: Object.keys(stateDelta).length > 0 ? stateDelta : undefined,
  };
}
