// Edit-test gate hook — tracks edits, nudges testing
// Platform: Claude Code (.claude/hooks/workflow/)
//
// PORTING INSTRUCTIONS:
// 1. Adjust source file patterns for your project
// 2. Adjust test detection patterns
// 3. Adjust escalation thresholds
// 4. For non-Claude-Code: convert to git pre-commit + post-commit hooks

const { readState, writeState, emit } = require('./state.cjs');

const input = JSON.parse(process.argv[2] || '{}');
const tool = input.tool_name || '';
const toolInput = input.tool_input || {};
const hookEvent = input.hook_event || '';

const state = readState();

// --- PostToolUse: track edits ---
if (hookEvent === 'PostToolUse' && (tool === 'Edit' || tool === 'Write')) {
  const filePath = toolInput.file_path || '';
  // Adjust these patterns for your project's source files
  const isSource = /\.(cc|cpp|c|h|hpp|py|ts|js|go|rs)$/.test(filePath);
  const isTest = /test/i.test(filePath);

  if (isSource && !isTest) {
    state.dirty = true;
    state.edit_count = (state.edit_count || 0) + 1;
    state.last_edit = new Date().toISOString();
    state.review_pending = true;
    writeState(state);

    // Escalating nudges
    const count = state.edit_count;
    if (count === 2) emit('Reminder: 2 edits without testing. Run /test unit soon.');
    else if (count === 4) emit('Warning: 4 edits without testing. Run /test unit NOW.');
    // NOTE: This is a strong nudge, not a hard block. BLOCK: prefix only
    // prevents actions in PreToolUse hooks. In PostToolUse it's informational.
    else if (count >= 6) emit('BLOCK: 6+ edits without testing. Run /test unit before continuing.');
  }

  if (isTest) {
    state.test_code_pending_audit = true;
    writeState(state);
  }
}

// --- PostToolUse: detect review skill invocation ---
// Skill tool passes skill name (e.g., "review") and args (e.g., "recent").
// Match any invocation whose skill name starts with "review".
if (hookEvent === 'PostToolUse' && tool === 'Skill') {
  const skill = (toolInput.skill || '').toLowerCase();
  if (/^review/.test(skill)) {
    state.review_pending = false;
    state.last_review = new Date().toISOString();
    writeState(state);
  }
  // Detect test runs via /test skill (exclude /test-audit which audits, not runs).
  // PORTING: Add custom test skill names to this allowlist when creating new test categories.
  // Only /test-unit and /test (router) satisfy the commit gate's unit test requirement.
  // Other categories (integration, system, perf, stress) track separately and don't
  // substitute for the fast local gate. PORTING: adjust if your commit gate accepts
  // broader test categories.
  if (/^test(-unit)?$/.test(skill)) {
    state.last_unit_test = new Date().toISOString();
    state.dirty = false;
    state.edit_count = 0;
    writeState(state);
  }
  if (/^test-(integration|system|perf|stress)$/.test(skill)) {
    state.last_smoke_test = new Date().toISOString();
    writeState(state);
  }
}

// --- PostToolUse: detect test runs (only if they passed) ---
if (hookEvent === 'PostToolUse' && tool === 'Bash') {
  const cmd = (toolInput.command || '');
  const exitCode = input.tool_result?.exit_code ?? input.exit_code ?? null;
  // Adjust test detection pattern for your project — use word boundaries to
  // avoid matching unrelated commands like "cat test.log"
  const isTestCmd = /\b(make\s+.*test|pytest|jest|cargo\s+test|go\s+test|npm\s+test|ctest|utest)\b/i.test(cmd);
  if (isTestCmd && (exitCode === 0 || exitCode === null)) {
    state.last_unit_test = new Date().toISOString();
    state.dirty = false;
    state.edit_count = 0;
    writeState(state);
  }
}

process.exit(0);
