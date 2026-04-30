#!/usr/bin/env node
/**
 * Recall Inject — multi-event hook (UserPromptSubmit + PreToolUse
 * Edit|Write|MultiEdit + PostCompact reset).
 *
 * Always-on cheap recall via MEMORY_INDEX.md keyword match. Inverts the
 * metacognitive trigger detection in CLAUDE.md (recall-on-signal directive)
 * — which fails because the agent can't reliably detect when it needs to
 * recall — into an ambient mechanism: recall hints just appear when the
 * prompt OR the file the agent is about to edit overlaps with an indexed
 * topic.
 *
 * Three event surfaces, same parser:
 *
 *   UserPromptSubmit — match against user's prompt tokens. Catches
 *   beginning-of-turn recall opportunities (user introduces a topic).
 *
 *   PreToolUse Edit|Write|MultiEdit — match against the target file's
 *   PATH tokens. Catches mid-processing recall opportunities (agent
 *   enters a domain without a fresh user prompt).
 *
 *   PostCompact — clears the per-topic dedupe set + interval timer so the
 *   next UserPromptSubmit re-hints freshly. Compaction discards prior
 *   recall context; the agent needs to re-encounter the topics that matter.
 *
 * For every UserPromptSubmit / PreToolUse Edit|Write|MultiEdit event:
 *   1. Tokenize input (prompt text OR file path)
 *   2. Parse memory/MEMORY_INDEX.md topics + extract per-topic keywords
 *      (topic name + grep directives + backticked file basenames + backticked
 *      tech identifiers)
 *   3. Score topics by token-overlap count, take top MAX_HINTS (prompt) or
 *      top 1 (edit) above MIN_OVERLAP
 *   4. Apply three-layer rate limiting via dedupeAndMark:
 *      a. Interval gate — suppress if last_recall_hint_ts within
 *         RECALL_INTERVAL_MS (15 min default), even for fresh topics
 *      b. Per-topic dedupe — drop topics already in recall_topics_hinted
 *      c. Mark + record timestamp for survivors
 *   5. Emit hint block via additionalContext if any survivors
 *
 * Conservative-by-design: design principle is "infrequent, like a human" —
 * humans don't constantly remind themselves of context, just once in a while.
 * The interval gate enforces frequency cap; per-topic dedupe prevents same-
 * topic spam; PostCompact reset ensures freshly-compacted context still
 * receives recall guidance. Empty match or rate-limited → silent (zero
 * context cost on irrelevant or rapid-fire prompts).
 *
 * Hint shape is pointers ONLY, never file content — preserves "cheap" without
 * context bloat. Agent reads pointed files iff topic is actually relevant.
 *
 * State (declared in state.cjs DEFAULTS):
 *   recall_topics_hinted: Set<string> — topic names hinted this session.
 *     Reset by /resume Step 0 + PostCompact event. Applies to BOTH event
 *     surfaces (prompt and edit) — once a topic is hinted, subsequent
 *     prompts/edits matching it stay silent until reset.
 *   last_recall_hint_ts: ISO timestamp of most-recent hint emission.
 *     Interval gate: dedupeAndMark suppresses all output if (now - ts) <
 *     RECALL_INTERVAL_MS. Reset by PostCompact (and naturally cleared by
 *     /resume's full-state reset path).
 *
 * Failure modes:
 *   - Missing MEMORY_INDEX.md: graceful no-op (returns silent — fresh project
 *     before bootstrap fills it in)
 *   - Empty prompt/path: skip
 *   - Zero matches: skip (no injection)
 *   - Recent hint within interval: skip (rate limit)
 *
 * PORTING:
 *  - Claude Code: register on UserPromptSubmit, PreToolUse (matcher
 *    Edit|Write|MultiEdit), and PostCompact in .claude/settings.json.
 *    The hook resolves memory/MEMORY_INDEX.md against process.cwd()
 *    (claude-code spawns hooks from the repo root by convention — same
 *    assumption every other hook in this directory makes).
 *  - Other platforms: convert each event surface to the platform's
 *    equivalent. UserPromptSubmit is the most valuable; PreToolUse and
 *    PostCompact are progressive-enhancement.
 *  - PATH_NOISE list is harness-vocabulary; add YOUR project's noise
 *    tokens (build dirs, vendor SDK names, etc.) to suppress false-positive
 *    matches on every edit.
 *  - MEMORY_INDEX pointer convention: backticked file refs in the index
 *    are extracted VERBATIM as pointers in the emitted hint. Write your
 *    index with repo-root-relative paths (e.g. `memory/gotchas.md`,
 *    `spec/foo.md`) so the hint points at a real path the agent can
 *    open directly. Shorthand basenames (e.g. `gotchas.md` expecting
 *    an implicit `memory/` prefix) will surface as-is and the agent
 *    will have to resolve the prefix before reading.
 */

const fs = require('fs');
const path = require('path');
const { readInput, emit, updateState } = require('./state.cjs');

const MEMORY_INDEX_PATH = 'memory/MEMORY_INDEX.md';

// Sections in MEMORY_INDEX.md that aren't topical knowledge — skip during
// parse so they don't compete for hint slots.
const META_SECTIONS = new Set([
  'tier legend',
  'page types',
  'memory system architecture',
  'historical design docs (not indexed by topic)',
]);

// Stop-words to suppress noise. Restricted to common English glue + auxiliary
// verbs — domain vocabulary (test, file, build, kernel, ...) is preserved
// because it's meaningful in most codebases.
const STOP_WORDS = new Set([
  'the', 'a', 'an', 'is', 'are', 'was', 'were', 'be', 'been', 'being',
  'have', 'has', 'had', 'do', 'does', 'did', 'will', 'would', 'should',
  'could', 'can', 'may', 'might', 'must', 'shall',
  'you', 'we', 'they', 'he', 'she', 'it', 'me', 'us', 'them',
  'my', 'your', 'our', 'their', 'his', 'her', 'its',
  'this', 'that', 'these', 'those',
  'and', 'or', 'but', 'not', 'no', 'if', 'then', 'else',
  'in', 'on', 'at', 'to', 'from', 'for', 'with', 'of', 'by', 'as',
  'so', 'too', 'very', 'just', 'only', 'also',
  'what', 'when', 'where', 'why', 'how', 'who', 'which',
  'all', 'any', 'each', 'some', 'most',
  'one', 'two', 'three', 'first', 'last', 'next', 'now',
  'about', 'into', 'over', 'under', 'before', 'after', 'between',
  'out', 'off', 'again',
  'use', 'used', 'using', 'make', 'made', 'making', 'get', 'got',
  'see', 'saw', 'seen', 'know', 'knew', 'known',
  'let', 'lets', 'need', 'needs', 'needed',
]);

const MIN_TOKEN_LEN = 3;
const MIN_OVERLAP = 2;
const MAX_HINTS = 3;
const MAX_POINTERS_PER_HINT = 3;
// Interval gate: even for a fresh topic, suppress hint if any hint was
// emitted within this window. "Conservative, like a human" — don't remind
// constantly. PostCompact resets the timer so post-compaction context still
// gets hints. 15 min is short enough to feel responsive on long sessions
// (multiple distinct topics / hour) and long enough to prevent rapid-fire
// hint floods (e.g., during planning-style turns).
const RECALL_INTERVAL_MS = 15 * 60 * 1000;

function splitTokens(text) {
  return String(text || '').toLowerCase().split(/[^\p{L}\p{N}_]+/u);
}

function addToken(set, value, options = {}) {
  const token = String(value || '').toLowerCase().trim();
  const noise = options.noise || null;
  const minLen = /[^\x00-\x7F]/.test(token) ? 2 : MIN_TOKEN_LEN;
  if (token.length >= minLen && !STOP_WORDS.has(token) && !(noise && noise.has(token))) {
    set.add(token);
  }
}

function addTokens(set, value, options = {}) {
  for (const token of splitTokens(value)) addToken(set, token, options);
}

function addPathTokens(set, value, options = {}) {
  for (const token of String(value || '').toLowerCase().split(/[\/\\._\-\s]+/u)) {
    addToken(set, token, options);
  }
}

function tokenize(text) {
  const out = new Set();
  addTokens(out, text);
  return out;
}

// File-path tokenization: split on path separators, underscores, dots.
// Drop generic infrastructure tokens that match many topics spuriously
// ("src", "lib", "include", harness dir names, ...) — those would create
// false positives on every edit. Domain tokens (e.g., model names, API
// prefixes, subsystem names) survive.
//
// PORTING NOTE: extend PATH_NOISE with project-specific noise tokens
// (your build dir name, vendor SDK paths, local conventions) so they
// don't generate false-positive hints on every edit. Keeping the set
// generic here — "src/lib/include" plus the standard harness directory
// names — covers the cross-project baseline. Project-specific noise
// (e.g., a vendor SDK directory) belongs in your harness's PATH_NOISE
// extension, not in the cross-project default.
const PATH_NOISE = new Set([
  'src', 'inc', 'include', 'lib', 'libs', 'bin', 'obj',
  'build',  // generic build-output dir name
  'claude', 'commands', 'workflow', 'hooks',  // harness infrastructure tokens
  'master_plan', 'dev_notes',  // standard harness layout
  'cc', 'cpp', 'hpp', 'cxx', 'cjs', 'js',  // file extensions
  'test', 'tests',  // generic test tokens — too noisy
  'md',  // markdown extension as token
]);

function tokenizePath(filePath) {
  const out = new Set();
  addPathTokens(out, filePath, { noise: PATH_NOISE });
  return out;
}

function parseMemoryIndex(content) {
  const topics = [];
  let current = null;

  for (const line of content.split('\n')) {
    const headingMatch = line.match(/^## (.+)$/);
    if (headingMatch) {
      if (current) topics.push(current);
      const name = headingMatch[1].trim();
      if (META_SECTIONS.has(name.toLowerCase())) {
        current = null;
        continue;
      }
      const keywords = new Set();
      addTokens(keywords, name);
      current = { name, keywords, pointers: new Set() };
      continue;
    }
    if (!current) continue;

    // Extract grep directives: `grep <anything>: keyword1, keyword2`
    // The pre-colon part may contain backticked file refs (e.g.
    // "grep hardware-spec.md + `04_memory.md`:") — match liberally up to
    // the FIRST colon followed by a backticked payload. A stricter regex
    // that disallowed backticks before `:` would silently drop keywords
    // on many index rows that name multiple files in their grep
    // directive.
    const grepRe = /grep [^:]*?:\s*`([^`]+)`/g;
    let gm;
    while ((gm = grepRe.exec(line)) !== null) {
      // Split on commas/whitespace, AND on `=` so `ns=1` yields `ns` (not
      // `ns=1` which the prompt-tokenizer can never produce — `=` is not
      // in the prompt-token alphabet).
      for (const kw of gm[1].split(/[,\s=]+/)) {
        addToken(current.keywords, kw);
      }
    }

    // Extract backticked file references + tech identifiers.
    const tickRe = /`([^`]+)`/g;
    let tm;
    while ((tm = tickRe.exec(line)) !== null) {
      const tok = tm[1];
      // File ref?
      if (/\.(md|cjs|mjs|js|ts|tsx|jsx|py|go|rs|java|sh|cc|h|cpp|hpp)(\s|$|#|§)/.test(tok + ' ')) {
        // Strip trailing anchor / whitespace marker, keep full path so the
        // pointer is unambiguous when multiple indexed files share a
        // basename (ARCHITECTURE.md, TEST_PLAN.md, hardware.md, ...).
        const fullRef = tok.split(/[\s#§]/)[0];
        const base = path.basename(fullRef);
        const stem = base.replace(/\.[^.]+$/, '');
        // Tokenize the stem with the SAME rules as tokenizePath() so a
        // file basename like `resource_management.md` produces keywords
        // `{resource, management}` — matching prompts/paths that split on
        // `_` and `-`. Storing only the un-split stem would silently fail
        // to match those query-side tokens.
        addPathTokens(current.keywords, stem, { noise: PATH_NOISE });
        // Also keep the un-split stem as a fallback keyword for prompts
        // that paste the full filename verbatim.
        addToken(current.keywords, stem);
        current.pointers.add(fullRef);
        continue;
      }
      addTokens(current.keywords, tok);
    }
  }
  if (current) topics.push(current);
  return topics;
}

function scoreTopics(topics, promptTokens, maxN = MAX_HINTS) {
  const scored = [];
  for (const t of topics) {
    let overlap = 0;
    for (const kw of t.keywords) {
      if (matchesKeyword(promptTokens, kw)) overlap++;
    }
    if (overlap >= MIN_OVERLAP) {
      scored.push({ name: t.name, pointers: t.pointers, score: overlap });
    }
  }
  scored.sort((a, b) => b.score - a.score);
  return scored.slice(0, maxN);
}

function matchesKeyword(tokens, keyword) {
  if (tokens.has(keyword)) return true;
  if (!/[^\x00-\x7F]/.test(keyword)) return false;
  for (const token of tokens) {
    if (token.includes(keyword) || keyword.includes(token)) return true;
  }
  return false;
}

function formatHints(matched, source = 'prompt') {
  if (matched.length === 0) return '';
  const header = source === 'edit'
    ? '[Recall hint -- entering domain (CLAUDE.md recall-on-signal ambient assist on first edit)]'
    : '[Recall hints -- memory topics overlapping your prompt (CLAUDE.md recall-on-signal ambient assist)]';
  const lines = [header];
  for (let i = 0; i < matched.length; i++) {
    const t = matched[i];
    const ptrs = [...t.pointers].slice(0, MAX_POINTERS_PER_HINT).join(', ') || '(see MEMORY_INDEX.md)';
    lines.push(`${i + 1}. ${t.name} (overlap=${t.score}) -> ${ptrs}`);
  }
  lines.push('Read iff not in context. Pointers only -- decide whether to load from context.');
  return lines.join('\n');
}

function loadTopics() {
  const indexPath = path.join(process.cwd(), MEMORY_INDEX_PATH);
  if (!fs.existsSync(indexPath)) return null;
  return parseMemoryIndex(fs.readFileSync(indexPath, 'utf-8'));
}

// Normalize tool_input — sometimes delivered as a JSON string rather than
// an object (other hooks in this dir parse defensively for the same
// reason). Without this, handlePreToolUseEdit silently no-ops on
// stringified tool_input invocations.
function getToolInput(input) {
  let ti = input.tool_input;
  if (typeof ti === 'string') {
    try { ti = JSON.parse(ti); } catch { ti = null; }
  }
  return ti || {};
}

// Three-layer rate limit: interval gate + per-topic dedupe + timestamp
// recording. Applied to BOTH UserPromptSubmit and PreToolUse handlers.
// Reset on /resume Step 0 + PostCompact event (see handlePostCompact).
//
// Layer 1 -- interval: suppress everything if any hint was emitted within
// RECALL_INTERVAL_MS, regardless of topic. "Conservative, like a human."
// Layer 2 -- per-topic: drop topics already in recall_topics_hinted.
// Layer 3 -- record: mark survivors as hinted + bump timestamp.
//
// Returns the subset of `matched` that survived both gates, OR [] if
// suppressed/empty. Caller emits iff non-empty.
function dedupeAndMark(matched) {
  if (matched.length === 0) return [];
  let fresh = [];
  updateState(state => {
    // Interval gate
    if (state.last_recall_hint_ts) {
      const last = Date.parse(state.last_recall_hint_ts);
      if (Number.isFinite(last) && (Date.now() - last) < RECALL_INTERVAL_MS) {
        fresh = [];
        return;
      }
    }
    // Per-topic dedupe
    const seen = new Set(state.recall_topics_hinted || []);
    fresh = matched.filter(m => !seen.has(m.name));
    if (fresh.length === 0) return;
    // Record
    for (const m of fresh) seen.add(m.name);
    state.recall_topics_hinted = [...seen];
    state.last_recall_hint_ts = new Date().toISOString();
  });
  return fresh;
}

// PostCompact reset: clears the per-topic dedupe set AND the interval timer.
// Compaction discards prior recall context; the next UserPromptSubmit should
// re-hint freshly. Without this reset, the dedupe set persists across
// compaction boundaries and the agent gets no recall after a long session
// rolls over via /compact.
function handlePostCompact() {
  updateState(state => {
    state.recall_topics_hinted = [];
    state.last_recall_hint_ts = null;
  });
  // Silent -- no emit on PostCompact. The reset enables the NEXT
  // UserPromptSubmit to fire fresh; PostCompact itself is housekeeping.
}

function handleUserPromptSubmit(input) {
  const prompt = input.prompt || input.user_message || input.message || '';
  if (!prompt) return;

  const topics = loadTopics();
  if (!topics) return;

  const promptTokens = tokenize(prompt);
  if (promptTokens.size === 0) return;

  const matched = scoreTopics(topics, promptTokens, MAX_HINTS);
  const fresh = dedupeAndMark(matched);
  if (fresh.length === 0) return;

  emit(formatHints(fresh, 'prompt'));
}

function handlePreToolUseEdit(input) {
  // Edit/Write/MultiEdit tool input shape: {file_path: "...", ...}.
  const ti = getToolInput(input);
  const fp = ti.file_path || input.file_path;
  if (!fp || typeof fp !== 'string') return;

  const topics = loadTopics();
  if (!topics) return;

  const pathTokens = tokenizePath(fp);
  if (pathTokens.size === 0) return;

  // Top-1 only on edit (the most-likely domain), not top-3 -- edits enter
  // ONE domain at a time; multiple hints would be noise.
  const matched = scoreTopics(topics, pathTokens, 1);
  const fresh = dedupeAndMark(matched);
  if (fresh.length === 0) return;

  emit(formatHints(fresh, 'edit'));
}

function main() {
  const input = readInput();
  const event = input.hook_event_name;

  if (event === 'UserPromptSubmit') return handleUserPromptSubmit(input);

  if (event === 'PreToolUse') {
    const tool = input.tool_name || (input.tool && input.tool.name);
    if (tool !== 'Edit' && tool !== 'Write' && tool !== 'MultiEdit') return;
    return handlePreToolUseEdit(input);
  }

  if (event === 'PostCompact') return handlePostCompact();

  // Unknown event -- silent no-op (keeps hook robust to settings.json typos).
}

if (require.main === module) main();

module.exports = {
  tokenize,
  tokenizePath,
  parseMemoryIndex,
  scoreTopics,
  formatHints,
  loadTopics,
  dedupeAndMark,
  getToolInput,
  handleUserPromptSubmit,
  handlePreToolUseEdit,
  handlePostCompact,
  STOP_WORDS,
  PATH_NOISE,
  META_SECTIONS,
  MIN_TOKEN_LEN,
  MIN_OVERLAP,
  MAX_HINTS,
  RECALL_INTERVAL_MS,
};
