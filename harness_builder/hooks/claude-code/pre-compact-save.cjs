#!/usr/bin/env node
// Pre-Compact Save-State Snapshot
// Platform: Claude Code (.claude/hooks/workflow/) — uses PreCompact event
//
// PROBLEM THIS SOLVES:
// Claude Code compacts long conversations into a prose summary. The summary
// is optimized for narrative continuity, not for machine-precise state. The
// hook ledger (workflow_state.json — debts, dirty flags, audit pending,
// active bypass tokens) does NOT survive the summary in any structured form.
// After compaction, the agent commonly thinks "we're done" because the
// summary said so, while the ledger still shows unpaid commit-gate debts.
// This hook snapshots the ledger to disk before compaction so post-compact
// recovery can read the authoritative state, not just the prose.
//
// HOW IT WORKS:
//   PreCompact:
//     - Copies workflow_state.json to .claude/pre_compact_snapshot/<iso>/
//     - Captures git status --porcelain + diff --stat
//     - Lists dirty .md files (catches unsaved thinking docs)
//     - Composes a 1-line debt summary + active-bypass list
//     - Emits the summary as additionalContext for the post-compact agent
//
// FOR NON-CLAUDE-CODE PLATFORMS:
// Most platforms don't have compaction (no summary boundary). This hook is
// CC-specific — drop it on platforms that don't compact. Where compaction
// DOES exist (e.g., Cursor's auto-summarize), wire the equivalent event.
// See hooks/docs/porting_guide.md §"Compaction snapshot".

const fs = require('fs');
const path = require('path');
const { execFileSync } = require('child_process');
const { readInput, emit, readState, STATE_PATH } = require('./state.cjs');

const SNAPSHOT_ROOT = path.join(process.cwd(), '.claude', 'pre_compact_snapshot');

function safeGit(args) {
  try {
    return execFileSync('git', args, {
      encoding: 'utf-8',
      timeout: 5000,
      stdio: ['ignore', 'pipe', 'ignore'],
    });
  }
  catch { return ''; }
}

function main() {
  const input = readInput();
  const event = input.hook_event_name || '';
  if (event !== 'PreCompact') return;

  const iso = new Date().toISOString().replace(/[:.]/g, '-');
  const dir = path.join(SNAPSHOT_ROOT, iso);
  fs.mkdirSync(dir, { recursive: true });

  // 1. workflow_state.json copy — the authoritative hook ledger
  try {
    if (fs.existsSync(STATE_PATH)) {
      fs.copyFileSync(STATE_PATH, path.join(dir, 'workflow_state.json'));
    }
  } catch { /* best effort — never throw from a hook */ }

  // 2. git status + diff stat — context the prose summary will gloss over
  fs.writeFileSync(path.join(dir, 'git_status.txt'), safeGit(['status', '--porcelain']));
  fs.writeFileSync(path.join(dir, 'git_diff_stat.txt'), safeGit(['diff', 'HEAD', '--stat']));

  // 3. Dirty/untracked .md files — useful for spotting unsaved thinking docs
  //    that the agent might forget after compaction reframes the work.
  const porcelain = safeGit(['status', '--porcelain']);
  const dirtyMd = porcelain
    .split('\n')
    .filter(l => l.trim() && /\.md$/.test(l))
    .map(l => l.slice(3))
    .join('\n');
  fs.writeFileSync(path.join(dir, 'dirty_md.txt'), dirtyMd);

  // 4. Compose a post-compact-visible summary
  const state = readState();
  const debts = [];
  if (state.workflow_enforcement === 'paused') debts.push('workflow enforcement paused');
  if (state.dirty) debts.push(`source dirty: ${(state.files_changed || []).join(', ') || 'yes'}`);
  if (state.remote_test_pending_audit) debts.push('audit-logs pending');
  if (state.test_code_pending_audit) debts.push('audit-review pending');
  if (state.perf_source_dirty && !state.last_perf_run) debts.push('perf confirm pending');
  if (state.review_pending) debts.push('review pending');
  if (state.plan_pivot_pending) debts.push(`plan pivot pending: ${state.plan_pivot_keyword || 'yes'}`);
  if ((state.memory_drift_files || []).length > 0 || state.memory_drift_wrong_direction) {
    const files = (state.memory_drift_files || []).map(d => d.file).filter(Boolean).join(', ') ||
      state.memory_drift_file || 'yes';
    debts.push(`memory drift pending: ${files}`);
  }

  // Bypass tokens in flight — easy to lose track of across compaction
  let activeBypass = '';
  try {
    const bdir = path.join(process.cwd(), '.claude', 'bypass', 'active');
    const toks = fs.readdirSync(bdir).filter(f => f.endsWith('.json'));
    if (toks.length > 0) activeBypass = `active bypass tokens: ${toks.join(', ')}`;
  } catch { /* dir may not exist — fine */ }

  const lines = [
    '[Pre-Compact] Session state snapshot written.',
    `Snapshot: ${path.relative(process.cwd(), dir)}`,
    `Last edit: ${state.last_edit || 'none'}`,
    debts.length > 0 ? `Unpaid debts: ${debts.join('; ')}` : 'No unpaid debts.',
  ];
  if (activeBypass) lines.push(activeBypass);
  lines.push(
    'After compaction, read this snapshot before declaring completion. ' +
    'Do NOT trust the conversation summary alone — it is prose, not the hook ledger.'
  );

  emit(lines.join('\n'));
}

try { main(); } catch (e) { console.error('pre-compact-save error:', e.message); }
