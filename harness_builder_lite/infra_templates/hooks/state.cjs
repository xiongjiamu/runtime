// State helper for workflow hooks
// Platform: Claude Code (.claude/hooks/workflow/)
//
// PORTING INSTRUCTIONS:
// 1. Adjust STATE_PATH if your project uses a different location
// 2. Add project-specific state fields to DEFAULT_STATE
// 3. This file is platform-specific (Claude Code) — for other platforms,
//    use git hooks or CI/CD (see hooks/porting_guide.md)

const fs = require('fs');
const path = require('path');

const STATE_PATH = path.join(process.cwd(), '.claude', 'workflow_state.json');

const DEFAULT_STATE = {
  dirty: false,
  edit_count: 0,
  last_edit: null,
  last_unit_test: null,
  last_smoke_test: null,
  last_review: null,
  review_pending: false,
  failure_count: 0,
  research_reads_count: 0,
  perf_source_dirty: false,
  last_perf_run: null,
  remote_test_pending_audit: false,
  remote_test_category: null,
  test_code_pending_audit: false
};

function readState() {
  try {
    return JSON.parse(fs.readFileSync(STATE_PATH, 'utf8'));
  } catch {
    return { ...DEFAULT_STATE };
  }
}

function writeState(state) {
  fs.writeFileSync(STATE_PATH, JSON.stringify(state, null, 2) + '\n');
}

function emit(message) {
  // Claude Code hooks communicate via stdout
  // BLOCK: prefix prevents the action
  // Other prefixes are informational
  process.stdout.write(message + '\n');
}

module.exports = { readState, writeState, emit, STATE_PATH, DEFAULT_STATE };
