#!/usr/bin/env node
// Reconcile State — conservative workflow-state cleanup for session resume.
// Platform: Claude Code (.claude/hooks/workflow/) or any Node-capable platform.
//
// This helper only reconciles edit-tracking state with the actual git working
// tree. It intentionally does NOT clear review/audit/perf/plan/memory debts:
// time passing is not evidence that those gates were satisfied.

const fs = require('fs');
const { updateState, reconcileWithGit, STATE_PATH } = require('./state.cjs');

let before = null;
let after = null;
let reconciled = false;

const ok = updateState(state => {
  before = {
    dirty: state.dirty,
    edit_count: state.edit_count,
    files_changed: Array.isArray(state.files_changed) ? [...state.files_changed] : [],
  };
  reconciled = reconcileWithGit(state);
  after = {
    dirty: state.dirty,
    edit_count: state.edit_count,
    files_changed: Array.isArray(state.files_changed) ? [...state.files_changed] : [],
    last_git_reconcile_ts: state.last_git_reconcile_ts,
  };
});
if (!ok) {
  console.error('[reconcile-state] failed to update workflow state.');
  process.exit(1);
}

let saved = null;
try {
  if (fs.statSync(STATE_PATH).isFile()) {
    saved = JSON.parse(fs.readFileSync(STATE_PATH, 'utf8'));
  }
} catch {
  saved = null;
}
const savedFiles = saved && Array.isArray(saved.files_changed) ? saved.files_changed : [];
const verified = !!saved &&
  saved.dirty === after.dirty &&
  saved.edit_count === after.edit_count &&
  saved.last_git_reconcile_ts === after.last_git_reconcile_ts &&
  savedFiles.length === after.files_changed.length &&
  savedFiles.every((fp, i) => fp === after.files_changed[i]);
if (!verified) {
  console.error('[reconcile-state] failed to verify workflow state update.');
  process.exit(1);
}

if (reconciled) {
  console.log('[reconcile-state] edit tracking reconciled with git working tree.');
} else {
  console.log('[reconcile-state] no edit-tracking changes.');
}

console.log(JSON.stringify({ before, after }, null, 2));
