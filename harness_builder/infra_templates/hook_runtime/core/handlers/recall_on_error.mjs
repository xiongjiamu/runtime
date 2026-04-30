import fs from 'node:fs';
import path from 'node:path';

const DEFAULT_SEARCH_ROOTS = ['memory', 'dev_notes', 'experimental/dev_notes'];
const DEFAULT_CODE_REGEXES = ['\\b[1-9][0-9]{4,7}\\b'];
const SKIP_DIRS = new Set(['.git', 'node_modules', '.cache', 'dist', 'build', 'coverage']);

function asObject(value) {
  if (!value || typeof value !== 'object') return null;
  return value;
}

function parseMaybeJson(value) {
  if (!value || typeof value !== 'string') return null;
  try {
    const parsed = JSON.parse(value);
    return asObject(parsed);
  } catch {
    return null;
  }
}

function metadataObjects(event) {
  return [
    asObject(event.result),
    parseMaybeJson(event.result),
    asObject(event.raw?.tool_result),
    parseMaybeJson(event.raw?.tool_result),
    asObject(event.raw?.tool_response),
    parseMaybeJson(event.raw?.tool_response),
    asObject(event.raw?.result),
    parseMaybeJson(event.raw?.result),
    asObject(event.raw),
  ].filter(Boolean);
}

function numericExitCode(value) {
  if (typeof value === 'number' && Number.isInteger(value)) return value;
  if (typeof value === 'string' && /^\d+$/.test(value.trim())) return Number(value);
  return null;
}

function commandFailed(event) {
  for (const obj of metadataObjects(event)) {
    for (const key of ['exit_code', 'exitCode', 'status', 'code']) {
      const code = numericExitCode(obj[key]);
      if (code !== null) return code !== 0;
    }
    if (obj.success === false || obj.ok === false || obj.failed === true || obj.error === true) {
      return true;
    }
  }
  return false;
}

function appendText(parts, value) {
  if (typeof value === 'string' && value) parts.push(value);
}

function outputText(event) {
  const parts = [];
  for (const obj of metadataObjects(event)) {
    appendText(parts, obj.stdout);
    appendText(parts, obj.stderr);
    appendText(parts, obj.output);
    appendText(parts, obj.message);
    appendText(parts, obj.text);
  }
  if (typeof event.result === 'string') parts.push(event.result);
  return parts.join('\n');
}

function compileRegexes(patterns) {
  return patterns.map(pattern => {
    try {
      return new RegExp(pattern, 'g');
    } catch {
      return null;
    }
  }).filter(Boolean);
}

function extractCodes(text, options) {
  const patterns = Array.isArray(options.code_regexes) && options.code_regexes.length > 0
    ? options.code_regexes
    : DEFAULT_CODE_REGEXES;
  const maxCodes = Number(options.max_codes || 3);
  const codes = [];
  const seen = new Set();
  for (const re of compileRegexes(patterns)) {
    let match;
    while ((match = re.exec(text)) !== null) {
      const code = String(match[1] || match[0] || '').trim();
      if (!code || seen.has(code)) continue;
      seen.add(code);
      codes.push(code);
      if (codes.length >= maxCodes) return codes;
    }
  }
  return codes;
}

function walkFiles(root, maxFiles) {
  const files = [];
  function walk(dir) {
    if (files.length >= maxFiles) return;
    let entries;
    try {
      entries = fs.readdirSync(dir, { withFileTypes: true });
    } catch {
      return;
    }
    for (const entry of entries) {
      if (files.length >= maxFiles) return;
      const full = path.join(dir, entry.name);
      if (entry.isDirectory()) {
        if (!SKIP_DIRS.has(entry.name)) walk(full);
      } else if (entry.isFile()) {
        files.push(full);
      }
    }
  }
  walk(root);
  return files;
}

function findMemoryHits(codes, ctx, options) {
  const roots = Array.isArray(options.search_roots) && options.search_roots.length > 0
    ? options.search_roots
    : DEFAULT_SEARCH_ROOTS;
  const maxFiles = Number(options.max_files || 500);
  const maxFileBytes = Number(options.max_file_bytes || 1024 * 1024);
  const hits = new Map();

  for (const root of roots) {
    const absRoot = path.resolve(ctx.cwd, root);
    if (!fs.existsSync(absRoot)) continue;
    for (const file of walkFiles(absRoot, maxFiles)) {
      let stat;
      try {
        stat = fs.statSync(file);
      } catch {
        continue;
      }
      if (stat.size > maxFileBytes) continue;
      let body = '';
      try {
        body = fs.readFileSync(file, 'utf8');
      } catch {
        continue;
      }
      for (const code of codes) {
        if (body.includes(code) && !hits.has(code)) {
          hits.set(code, path.relative(ctx.cwd, file).replace(/\\/g, '/'));
        }
      }
    }
  }

  return hits;
}

function escapeForGrep(code) {
  return code.replace(/[\\^$.*+?()[\]{}|]/g, '\\$&');
}

function formatNudge(hits, options) {
  const roots = Array.isArray(options.search_roots) && options.search_roots.length > 0
    ? options.search_roots
    : DEFAULT_SEARCH_ROOTS;
  const existingRoots = roots.join(' ');
  const codes = [...hits.keys()];
  const pattern = codes.map(escapeForGrep).join('|');
  const lines = [
    `[recall-on-error] Failed command output includes known code${codes.length === 1 ? '' : 's'}: ${codes.map(code => `\`${code}\``).join(', ')}.`,
    'Prior notes mention the same code; check memory/history before debugging from scratch.',
  ];
  for (const [code, file] of hits) {
    lines.push(`- ${code} -> ${file}`);
  }
  lines.push(`Suggested query: grep -rE '${pattern}' ${existingRoots}`);
  return lines.join('\n');
}

export function handle(event, ctx) {
  if (event.kind !== 'tool.bash.after') return { action: 'allow' };
  if (!commandFailed(event)) return { action: 'allow' };

  const options = ctx.options || {};
  const codes = extractCodes(outputText(event), options);
  if (codes.length === 0) return { action: 'allow' };

  const hits = findMemoryHits(codes, ctx, options);
  if (hits.size === 0) return { action: 'allow' };

  return {
    action: 'warn',
    inject: formatNudge(hits, options),
  };
}
