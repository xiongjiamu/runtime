function parseJson(value) {
  if (!value || typeof value !== 'string') return value || {};
  try { return JSON.parse(value); } catch { return {}; }
}

function normalizeKind(eventName, toolName) {
  if (eventName === 'UserPromptSubmit') return 'user.prompt.submit';
  if (eventName === 'PreCompact') return 'session.compact.before';
  if (eventName === 'PostCompact') return 'session.compact.after';
  if (eventName === 'PreToolUse') {
    const tool = String(toolName || '').toLowerCase();
    if (tool === 'edit') return 'tool.edit.before';
    if (tool === 'write') return 'tool.write.before';
    if (tool === 'multiedit') return 'tool.multiedit.before';
    return `tool.${tool}.before`;
  }
  if (eventName === 'PostToolUse') {
    const tool = String(toolName || '').toLowerCase();
    return `tool.${tool}.after`;
  }
  return eventName ? `claude-code:${eventName}` : '';
}

export function normalizeEvent(raw, cwd = process.cwd()) {
  const eventName = raw.hook_event_name || raw.event || process.env.HARNESS_HOOK_EVENT || '';
  const toolName = raw.tool_name || raw.tool || '';
  const kind = normalizeKind(eventName, toolName);
  const tool = kind.startsWith('tool.') ? kind.split('.')[1] : null;
  let args = parseJson(raw.tool_input);

  if (kind === 'user.prompt.submit') {
    args = {
      ...args,
      prompt: raw.prompt || raw.user_message || raw.message || '',
    };
  }

  return {
    kind,
    tool,
    args,
    result: raw.tool_response || raw.tool_result || undefined,
    cwd: raw.cwd || cwd,
    platform: 'claude-code',
    raw,
  };
}
