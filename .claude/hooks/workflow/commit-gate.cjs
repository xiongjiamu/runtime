const { readState, emit } = require('./state.cjs');

const input = JSON.parse(process.argv[2] || '{}');
const tool = input.tool_name || '';
const toolInput = input.tool_input || {};

if (tool !== 'Bash') process.exit(0);

const cmd = (toolInput.command || '').trim();
if (!cmd.match(/\bgit\s+commit\b/)) process.exit(0);

const state = readState();
const blocks = [];

if (!state.last_unit_test) {
  blocks.push('Unit tests have not been run. Run /test-unit first.');
} else if (state.last_edit && state.last_unit_test < state.last_edit) {
  blocks.push('Source changed after the last unit-test run. Re-run /test-unit.');
}

if (state.review_pending) {
  blocks.push('Review is pending. Run /review recent.');
}

if (blocks.length > 0) {
  emit('BLOCK: Commit gate (Gate 8) — prerequisites unmet:');
  blocks.forEach(block => emit(`  - ${block}`));
}

process.exit(0);
