function normalizeToolName(value) {
  const tool = String(value || '').toLowerCase();
  if (tool === 'applypatch') return 'apply_patch';
  if (tool === 'multi_edit') return 'multiedit';
  return tool;
}

export function normalizeKind(eventName, toolName) {
  if (eventName === 'session.compacted') return 'session.compact.after';
  if (eventName === 'tool.execute.before') return `tool.${normalizeToolName(toolName)}.before`;
  if (eventName === 'tool.execute.after') return `tool.${normalizeToolName(toolName)}.after`;
  return eventName ? `opencode:${eventName}` : '';
}

export function normalizeEvent(eventName, input = {}, output = {}, cwd = process.cwd()) {
  const toolName = input.tool || output.tool || '';
  const kind = normalizeKind(eventName, toolName);
  const tool = kind.startsWith('tool.') ? kind.split('.')[1] : null;
  let args = output.args || input.args || {};

  if (args.filePath && !args.file_path) {
    const normalized = String(args.filePath).replace(/\\/g, '/');
    const root = String(cwd).replace(/\\/g, '/');
    args.file_path = normalized.startsWith(root)
      ? normalized.slice(root.length).replace(/^\/+/, '')
      : normalized;
  }

  return {
    kind,
    tool,
    args,
    result: output.result || input.result || undefined,
    cwd,
    platform: 'opencode',
    raw: { eventName, input, output },
  };
}
