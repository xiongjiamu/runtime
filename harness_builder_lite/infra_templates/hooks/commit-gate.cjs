// Commit gate hook — blocks git commit if prerequisites unmet
// Platform: Claude Code (.claude/hooks/workflow/)
//
// PORTING INSTRUCTIONS:
// 1. Adjust the prerequisite checks for your project
// 2. Remove checks that don't apply (e.g., perf if not perf-critical)
// 3. Add project-specific commit hygiene checks
// 4. For non-Claude-Code: convert logic to git pre-commit hook

const { readState, emit } = require('./state.cjs');

// Only fire on git commit commands
const input = JSON.parse(process.argv[2] || '{}');
const tool = input.tool_name || '';
const toolInput = input.tool_input || {};

if (tool !== 'Bash') process.exit(0);
const cmd = (toolInput.command || '').trim();
if (!cmd.match(/\bgit\s+commit\b/)) process.exit(0);

const state = readState();
const blocks = [];

// Check: tests must have been run AND be newer than latest edit
if (!state.last_unit_test) {
  blocks.push('Unit tests not run this session. Run /test unit first.');
} else if (state.last_edit && state.last_unit_test < state.last_edit) {
  blocks.push('Source edited after last test run. Re-run /test unit.');
}

// Check: review must be complete (if pending)
if (state.review_pending) {
  blocks.push('Review pending. Run /review recent first.');
}

// Check: perf must be confirmed (if perf-critical source changed)
if (state.perf_source_dirty) {
  blocks.push('Performance-critical source changed without benchmark. Run /test-perf.');
}

// Check: test audit must be complete (Gate 6)
if (state.remote_test_pending_audit || state.test_code_pending_audit) {
  const auditType = state.test_code_pending_audit ? 'review' : 'logs';
  blocks.push(`Test audit pending. Run /test-audit ${auditType} first.`);
}

if (blocks.length > 0) {
  emit('BLOCK: Commit gate (Gate 8) — prerequisites unmet:');
  blocks.forEach(b => emit(`  - ${b}`));
  process.exit(0);
}

// All checks passed
process.exit(0);
