function parseJson(value) {
  if (!value || typeof value !== 'string') return value || {};
  try { return JSON.parse(value); } catch { return {}; }
}

function normalizeToolName(value) {
  const tool = String(value || '').toLowerCase();
  if (tool === 'applypatch') return 'apply_patch';
  if (tool === 'multi_edit') return 'multiedit';
  return tool;
}

function normalizeKind(eventName, toolName) {
  if (eventName === 'UserPromptSubmit') return 'user.prompt.submit';
  if (eventName === 'PreCompact') return 'session.compact.before';
  if (eventName === 'PostCompact') return 'session.compact.after';
  if (eventName === 'PreToolUse') return `tool.${normalizeToolName(toolName)}.before`;
  if (eventName === 'PostToolUse') return `tool.${normalizeToolName(toolName)}.after`;
  if (eventName === 'Stop') return 'agent.stop';
  if (eventName === 'SessionStart') return 'session.start';
  return eventName ? `codex:${eventName}` : '';
}

export function normalizeEvent(raw, cwd = process.cwd()) {
  const eventName = raw.hook_event_name ||
    raw.event_name ||
    raw.event ||
    process.env.HARNESS_HOOK_EVENT ||
    '';
  const toolName = raw.tool_name || raw.tool || raw.toolName || '';
  const kind = normalizeKind(eventName, toolName);
  const tool = kind.startsWith('tool.') ? kind.split('.')[1] : null;

  let args = parseJson(raw.tool_input || raw.toolInput || raw.args);
  if (kind === 'user.prompt.submit') {
    args = {
      ...args,
      prompt: raw.prompt || raw.user_message || raw.message || raw.input || '',
    };
  }

  return {
    kind,
    tool,
    args,
    result: raw.tool_response || raw.tool_result || raw.result || undefined,
    cwd: raw.cwd || cwd,
    platform: 'codex',
    raw,
  };
}
