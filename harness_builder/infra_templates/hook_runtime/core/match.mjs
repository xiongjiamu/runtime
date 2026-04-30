export function matches(spec, event, depth = 0) {
  if (!spec || depth > 10) return true;
  if (spec.all) return spec.all.every(item => matches(item, event, depth + 1));
  if (spec.any) return spec.any.some(item => matches(item, event, depth + 1));
  if (spec.not) return !matches(spec.not, event, depth + 1);

  if (spec.tool !== undefined) {
    const expected = Array.isArray(spec.tool) ? spec.tool : [spec.tool];
    const actual = String(event.tool || '').toLowerCase();
    if (!expected.some(tool => String(tool).toLowerCase() === actual)) return false;
  }

  if (spec.command_regex !== undefined) {
    const command = String(event.args?.command || '');
    try {
      if (!new RegExp(spec.command_regex).test(command)) return false;
    } catch {
      return false;
    }
  }

  if (spec.file_path_regex !== undefined) {
    const filePath = String(event.args?.file_path || event.args?.filePath || '');
    try {
      if (!new RegExp(spec.file_path_regex).test(filePath)) return false;
    } catch {
      return false;
    }
  }

  return true;
}
