const { readState, writeState, emit } = require('./state.cjs');

const input = JSON.parse(process.argv[2] || '{}');
const tool = input.tool_name || '';
const toolInput = input.tool_input || {};
const hookEvent = input.hook_event || '';

const state = readState();

if (hookEvent === 'PostToolUse' && (tool === 'Edit' || tool === 'Write')) {
  const filePath = toolInput.file_path || '';
  const isSource = /^src\/runtime\/.*\.(cc|cpp|c|h|hpp)$/.test(filePath);
  const isTest = /^tests\/.*\.(cc|cpp|c|h|hpp)$/.test(filePath);

  if (isSource) {
    state.dirty = true;
    state.edit_count = (state.edit_count || 0) + 1;
    state.last_edit = new Date().toISOString();
    state.review_pending = true;
    writeState(state);

    if (state.edit_count === 2) emit('Reminder: runtime source changed twice without /test-unit.');
    else if (state.edit_count === 4) emit('Warning: runtime source changed four times without /test-unit.');
    else if (state.edit_count >= 6) emit('BLOCK: 6+ runtime edits without /test-unit. Validate before continuing.');
  }

  if (isTest) {
    state.review_pending = true;
    writeState(state);
  }
}

if (hookEvent === 'PostToolUse' && tool === 'Skill') {
  const skill = (toolInput.skill || '').toLowerCase();

  if (/^review/.test(skill)) {
    state.review_pending = false;
    state.last_review = new Date().toISOString();
    writeState(state);
  }

  if (/^test-unit$/.test(skill)) {
    state.last_unit_test = new Date().toISOString();
    state.dirty = false;
    state.edit_count = 0;
    writeState(state);
  }
}

if (hookEvent === 'PostToolUse' && tool === 'Bash') {
  const cmd = toolInput.command || '';
  const exitCode = input.tool_result?.exit_code ?? input.exit_code ?? null;
  const isTestCmd = /\btests\/build_ut\.sh\b/i.test(cmd);

  if (isTestCmd && (exitCode === 0 || exitCode === null)) {
    state.last_unit_test = new Date().toISOString();
    state.dirty = false;
    state.edit_count = 0;
    writeState(state);
  }
}

process.exit(0);
