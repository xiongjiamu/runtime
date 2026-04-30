import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';

function safeGit(cwd, args) {
  try {
    return execFileSync('git', args, {
      cwd,
      encoding: 'utf8',
      timeout: 5000,
      stdio: ['ignore', 'pipe', 'ignore'],
    });
  } catch {
    return '';
  }
}

function compactIso() {
  return new Date().toISOString().replace(/[:.]/g, '-');
}

function snapshotRoot(ctx, options) {
  if (options.snapshot_dir) return path.resolve(ctx.cwd, options.snapshot_dir);
  return path.join(path.dirname(ctx.statePath), 'pre_compact_snapshot');
}

function debtSummary(state) {
  const debts = [];
  if (state.workflow_enforcement === 'paused') debts.push('workflow enforcement paused');
  if (state.test_pending) debts.push('test pending');
  if (state.review_pending) debts.push('review pending');
  if (state.memory_drift_wrong_direction || (state.memory_drift_files || []).length > 0) {
    const files = (state.memory_drift_files || []).map(drift => drift.file).filter(Boolean).join(', ') ||
      state.memory_drift_file ||
      'yes';
    debts.push(`memory drift pending: ${files}`);
  }
  if (state.plan_pivot_pending) debts.push(`plan pivot pending: ${state.plan_pivot_keyword || 'yes'}`);
  return debts;
}

export function handle(event, ctx) {
  if (event.kind !== 'session.compact.before') return { action: 'allow' };

  const options = ctx.options || {};
  const dir = path.join(snapshotRoot(ctx, options), compactIso());
  fs.mkdirSync(dir, { recursive: true });

  try {
    if (ctx.statePath && fs.existsSync(ctx.statePath)) {
      fs.copyFileSync(ctx.statePath, path.join(dir, 'workflow_state.json'));
    }
  } catch {}

  const status = safeGit(ctx.cwd, ['status', '--porcelain']);
  const diffStat = safeGit(ctx.cwd, ['diff', 'HEAD', '--stat']);
  fs.writeFileSync(path.join(dir, 'git_status.txt'), status);
  fs.writeFileSync(path.join(dir, 'git_diff_stat.txt'), diffStat);

  const dirtyMd = status
    .split('\n')
    .filter(line => line.trim() && /\.md$/.test(line))
    .map(line => line.slice(3))
    .join('\n');
  fs.writeFileSync(path.join(dir, 'dirty_md.txt'), dirtyMd);

  const relativeDir = path.relative(ctx.cwd, dir).replace(/\\/g, '/');
  const debts = debtSummary(ctx.state || {});
  const message = [
    '[pre-compact-save] Session state snapshot written.',
    `Snapshot: ${relativeDir}`,
    debts.length > 0 ? `Unpaid debts: ${debts.join('; ')}` : 'No unpaid debts.',
    'After compaction, read this snapshot before declaring completion; conversation summaries are prose, not the hook ledger.',
  ].join('\n');

  return {
    action: 'warn',
    inject: message,
    state_delta: {
      last_pre_compact_snapshot: relativeDir,
    },
  };
}
