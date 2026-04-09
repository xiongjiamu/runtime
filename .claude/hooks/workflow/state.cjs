const fs = require('fs');
const path = require('path');

const STATE_PATH = path.join(process.cwd(), '.claude', 'workflow_state.json');

const DEFAULT_STATE = {
  dirty: false,
  edit_count: 0,
  last_edit: null,
  last_unit_test: null,
  last_review: null,
  review_pending: false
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
  process.stdout.write(message + '\n');
}

module.exports = { STATE_PATH, DEFAULT_STATE, readState, writeState, emit };
