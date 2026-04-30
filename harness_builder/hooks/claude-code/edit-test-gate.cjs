// Edit-test gate hook — tracks edits, nudges testing
// Platform: Claude Code (.claude/hooks/workflow/)
//
// PORTING INSTRUCTIONS:
// 1. Adjust source file patterns for your project
// 2. Adjust test detection patterns
// 3. Adjust escalation thresholds
// 4. For non-Claude-Code: convert to git pre-commit + post-commit hooks

const path = require('path');
const { updateState, readInput, emit, readState, isWorkflowPaused } = require('./state.cjs');

const input = readInput();
const tool = input.tool_name || '';
const toolInput = input.tool_input || {};
const hookEvent = input.hook_event_name || '';

function normalizeChangedPath(filePath) {
  if (!filePath) return null;
  const abs = path.isAbsolute(filePath) ? filePath : path.resolve(process.cwd(), filePath);
  const rel = path.relative(process.cwd(), abs);
  if (!rel || rel.startsWith('..') || path.isAbsolute(rel)) return path.basename(filePath);
  return rel;
}

// --- PostToolUse: track edits ---
if (hookEvent === 'PostToolUse' && (tool === 'Edit' || tool === 'Write' || tool === 'MultiEdit')) {
  const filePath = toolInput.file_path || '';
  // Adjust these patterns for your project's source files
  const isSource = /\.(cc|cpp|c|h|hpp|py|ts|js|go|rs)$/.test(filePath);
  const isTest = /test/i.test(filePath);

  if (isSource && !isTest) {
    let count = 0;
    let changedFileCount = 0;
    updateState(state => {
      state.dirty = true;
      state.edit_count = (state.edit_count || 0) + 1;
      count = state.edit_count;
      state.last_edit = new Date().toISOString();
      state.review_pending = true;
      if (!Array.isArray(state.files_changed)) state.files_changed = [];
      const changedPath = normalizeChangedPath(filePath);
      if (changedPath && !state.files_changed.includes(changedPath)) {
        state.files_changed.push(changedPath);
      }
      changedFileCount = state.files_changed.length;
    });

    // Escalating nudges. Paused workflow mode still tracks dirty/test state,
    // but suppresses advisory pressure while the user is in manual control.
    if (!isWorkflowPaused(readState())) {
      if (count === 4) emit('Reminder: 4 source edits without testing. Run /test-unit soon.');
      else if (count === 8) emit('Warning: 8 source edits without testing. Run /test-unit before this grows further.');
      else if (count === 10 || changedFileCount >= 5) {
        emit(`[Workflow] LARGE EDIT WARNING: ${count} source edits across ${changedFileCount} file(s) without testing. Run /test-unit soon; commit gate will require fresh evidence before delivery.`);
      }
    }
  }

  if (isTest) {
    updateState(state => {
      state.test_code_pending_audit = true;
    });
  }
}

// --- PostToolUse: detect audit skill invocation ---
// Skill tool passes skill name (e.g., "test-audit") and args (e.g., "review").
//
// NOTE on /review: review-gate.cjs owns the review_pending/last_review state
// transitions. Do NOT clear those fields here on a /review PostToolUse — the
// skill fires PostToolUse whether the review converged clean, aborted, or hit
// the circuit breaker with outstanding findings, and unconditionally clearing
// would let failed reviews satisfy commit-gate. See review-gate.cjs §PostToolUse
// Skill /review for the proof-based clearance logic.
if (hookEvent === 'PostToolUse' && tool === 'Skill') {
  const skill = (toolInput.skill || '').toLowerCase();
  // Detect /test-audit invocations — clears the audit debt flags that
  // edit-test-gate (test-code edits) and a ported audit-gate (remote test
  // output) set. Without this, commit-gate blocks forever on a one-way flag.
  // Skill args: "review" → test_code_pending_audit, "logs" → remote_test_pending_audit.
  // PORTING: if your harness uses a different skill name for audit, adjust the regex.
  if (/^test-audit$/.test(skill)) {
    const args = (toolInput.args || '').toLowerCase();
    updateState(state => {
      if (/\breview\b/.test(args) || /\bfull\b/.test(args)) {
        state.test_code_pending_audit = false;
      }
      if (/\blogs\b/.test(args) || /\bfull\b/.test(args)) {
        state.remote_test_pending_audit = false;
      }
    });
  }
}

// --- PostToolUse: detect test runs (only if they passed) ---
if (hookEvent === 'PostToolUse' && tool === 'Bash') {
  const cmd = (toolInput.command || '');
  const exitCode = input.tool_result?.exit_code ?? input.tool_response?.exit_code ?? input.exit_code ?? null;
  // Adjust test detection pattern for your project — use word boundaries to
  // avoid matching unrelated commands like "cat test.log"
  // This is a fallback only. The primary path is for test skills to invoke
  // mark-test-pass.cjs after their project-specific test command exits 0.
  const isTestCmd = /\b(make\s+.*test|pytest|jest|cargo\s+test|go\s+test|npm\s+test|ctest|utest)\b/i.test(cmd);
  if (isTestCmd && exitCode === 0) {
    updateState(state => {
      state.last_unit_test = new Date().toISOString();
      state.last_unit_test_command = cmd;
      state.last_unit_test_evidence = 'Claude Code PostToolUse Bash fallback: command matched project test pattern and exited with code 0.';
      state.dirty = false;
      state.edit_count = 0;
      state.files_changed = [];
    });
  }
}

process.exit(0);
