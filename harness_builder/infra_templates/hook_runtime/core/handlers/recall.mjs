import fs from 'node:fs';
import path from 'node:path';

const STOP_WORDS = new Set([
  'the', 'and', 'or', 'but', 'for', 'with', 'from', 'into', 'about', 'before',
  'after', 'this', 'that', 'these', 'those', 'what', 'when', 'where', 'why',
  'how', 'who', 'which', 'should', 'could', 'would', 'have', 'has', 'had',
  'you', 'your', 'our', 'their', 'tell', 'edit', 'editing', 'files', 'file',
  'repo', 'project', 'code', 'use', 'using', 'make', 'made', 'get', 'got',
]);

const PATH_NOISE = new Set([
  'src', 'lib', 'libs', 'test', 'tests', 'docs', 'doc', 'memory', 'dev_notes',
  'commands', 'workflow', 'hooks', 'git-hooks', 'claude', 'codex', 'opencode',
  'js', 'cjs', 'mjs', 'ts', 'md', 'json',
]);

function splitTokens(text) {
  return String(text || '').toLowerCase().split(/[^\p{L}\p{N}]+/u);
}

function tokenize(text) {
  const tokens = new Set();
  for (const token of splitTokens(text)) {
    if (token.length >= 3 && !STOP_WORDS.has(token)) tokens.add(token);
  }
  return tokens;
}

function tokenizePath(filePath) {
  const tokens = new Set();
  for (const token of String(filePath || '').toLowerCase().split(/[\/\\._-]+/)) {
    if (token.length >= 3 && !STOP_WORDS.has(token) && !PATH_NOISE.has(token)) {
      tokens.add(token);
    }
  }
  return tokens;
}

function addToken(set, value) {
  const token = String(value || '').toLowerCase().trim();
  if (token.length >= 3 && !STOP_WORDS.has(token)) set.add(token);
}

function addTokens(set, value) {
  for (const token of splitTokens(value)) addToken(set, token);
}

export function parseMemoryIndex(content) {
  const topics = [];
  let current = null;

  for (const line of String(content || '').split('\n')) {
    const heading = line.match(/^## (.+)$/);
    if (heading) {
      if (current) topics.push(current);
      const name = heading[1].trim();
      current = { name, keywords: new Set(), pointers: new Set() };
      addTokens(current.keywords, name);
      continue;
    }
    if (!current) continue;

    const grepRe = /grep [^:]*?:\s*`([^`]+)`/gi;
    let grepMatch;
    while ((grepMatch = grepRe.exec(line)) !== null) {
      for (const token of grepMatch[1].split(/[,\s=]+/)) addToken(current.keywords, token);
    }

    const tickRe = /`([^`]+)`/g;
    let tickMatch;
    while ((tickMatch = tickRe.exec(line)) !== null) {
      const value = tickMatch[1].trim();
      if (/\.(md|cjs|mjs|js|ts|tsx|jsx|py|go|rs|java|sh)(\s|$|#|§)/.test(`${value} `)) {
        const pointer = value.split(/[\s#§]/)[0];
        const base = path.basename(pointer);
        const stem = base.replace(/\.[^.]+$/, '');
        addTokens(current.keywords, stem);
        current.pointers.add(pointer);
      } else {
        addTokens(current.keywords, value);
      }
    }
  }

  if (current) topics.push(current);
  return topics;
}

function scoreTopics(topics, tokens, minOverlap, maxHints) {
  const scored = [];
  for (const topic of topics) {
    let score = 0;
    for (const keyword of topic.keywords) {
      if (matchesKeyword(tokens, keyword)) score += 1;
    }
    if (score >= minOverlap) scored.push({ ...topic, score });
  }
  scored.sort((a, b) => b.score - a.score || a.name.localeCompare(b.name));
  return scored.slice(0, maxHints);
}

function matchesKeyword(tokens, keyword) {
  if (tokens.has(keyword)) return true;
  if (!/[^\x00-\x7F]/.test(keyword)) return false;
  for (const token of tokens) {
    if (token.includes(keyword) || keyword.includes(token)) return true;
  }
  return false;
}

function formatHints(matches, source) {
  const lines = [
    source === 'edit'
      ? '[Recall hint: indexed memory topic overlaps this edit path]'
      : '[Recall hint: indexed memory topic overlaps this request]',
  ];
  matches.forEach((topic, index) => {
    const pointers = [...topic.pointers].slice(0, 4).join(', ') || 'memory/MEMORY_INDEX.md';
    lines.push(`${index + 1}. ${topic.name} -> ${pointers}`);
  });
  lines.push('Read relevant pointers before answering or editing.');
  return lines.join('\n');
}

function shouldSuppress(state, matches, intervalMs) {
  if (state.last_recall_hint_ts) {
    const last = Date.parse(state.last_recall_hint_ts);
    if (Number.isFinite(last) && Date.now() - last < intervalMs) return true;
  }
  const seen = new Set(state.recall_topics_hinted || []);
  return matches.every(match => seen.has(match.name));
}

export function handle(event, ctx) {
  if (event.kind === 'session.compact.after') {
    return {
      action: 'allow',
      state_delta: {
        recall_topics_hinted: [],
        last_recall_hint_ts: null,
      },
    };
  }

  const options = ctx.options || {};
  const indexPath = path.resolve(ctx.cwd, options.memory_index_path || 'memory/MEMORY_INDEX.md');
  if (!fs.existsSync(indexPath)) return { action: 'allow' };

  let tokens;
  let source = 'prompt';
  if (event.kind === 'user.prompt.submit') {
    const prompt = event.args?.prompt || event.args?.message || '';
    tokens = tokenize(prompt);
  } else if (event.kind.startsWith('tool.') && event.kind.endsWith('.before')) {
    const filePath = event.args?.file_path || event.args?.filePath || '';
    if (!filePath) return { action: 'allow' };
    tokens = tokenizePath(filePath);
    source = 'edit';
  } else {
    return { action: 'allow' };
  }

  if (tokens.size === 0) return { action: 'allow' };

  const topics = parseMemoryIndex(fs.readFileSync(indexPath, 'utf8'));
  const matches = scoreTopics(
    topics,
    tokens,
    Number(options.min_overlap || 2),
    Number(options.max_hints || 3)
  );
  if (matches.length === 0) return { action: 'allow' };

  const intervalMs = Number(options.interval_ms || 900000);
  if (shouldSuppress(ctx.state || {}, matches, intervalMs)) return { action: 'allow' };

  const seen = new Set(ctx.state?.recall_topics_hinted || []);
  for (const match of matches) seen.add(match.name);

  return {
    action: 'allow',
    inject: formatHints(matches, source),
    state_delta: {
      recall_topics_hinted: [...seen],
      last_recall_hint_ts: new Date().toISOString(),
    },
  };
}
