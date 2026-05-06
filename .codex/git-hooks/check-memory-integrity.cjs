#!/usr/bin/env node
// Memory Integrity Check — validates active memory retrieval invariants.
//
// Configure for the target project with env vars:
//   MEMORY_DIR              default: memory
//   MEMORY_INDEX_PATH       default: <MEMORY_DIR>/MEMORY_INDEX.md
//   MEMORY_POINTER_PATH     default: <MEMORY_DIR>/MEMORY.md
//   MEMORY_SYSTEM_PATH      default: memory_system.md
//   MEMORY_SUPPORT_FILES    comma-separated repo-relative support-only files
//   MEMORY_REQUIRED_ABSENT  comma-separated repo-relative paths that must not exist
//   MEMORY_RETRIEVAL_DOCS   comma-separated extra session-facing docs to validate
//   RESIDENT_RULES          comma-separated resident rules docs to validate
//   MEMORY_INTEGRITY_SOURCE "worktree" (default) or "index"

const fs = require('fs');
const path = require('path');
const { execFileSync } = require('child_process');

const cwd = process.cwd();
const source = process.env.MEMORY_INTEGRITY_SOURCE || 'worktree';
const memoryDir = process.env.MEMORY_DIR || 'memory';
const memoryIndexPath = process.env.MEMORY_INDEX_PATH || path.join(memoryDir, 'MEMORY_INDEX.md');
const memoryPointerPath = process.env.MEMORY_POINTER_PATH || path.join(memoryDir, 'MEMORY.md');
const memorySystemPath = process.env.MEMORY_SYSTEM_PATH || 'memory_system.md';
const defaultSupportFiles = [
  path.join(memoryDir, 'README.md'),
  path.join(memoryDir, 'feedback_template.md'),
  path.join(memoryDir, 'gotchas_archive.md'),
].map(normalizeRel);
const supportFiles = new Set([
  ...defaultSupportFiles,
  ...(process.env.MEMORY_SUPPORT_FILES || '')
  .split(',')
  .map(s => s.trim())
  .filter(Boolean)
  .map(normalizeRel),
]);
const requiredAbsent = (process.env.MEMORY_REQUIRED_ABSENT || '')
  .split(',')
  .map(s => s.trim())
  .filter(Boolean)
  .map(normalizeRel);

function splitPaths(value) {
  return String(value || '')
    .split(',')
    .map(s => s.trim())
    .filter(Boolean)
    .map(normalizeRel);
}

// Retrieval docs are session-facing routing surfaces. Validate their links and
// backticked path cues strictly. Deeper memory reference docs often describe
// patterns and optional future files; validating every example path there causes
// false blocks during a clean init.
const residentRulesDocs = splitPaths(process.env.RESIDENT_RULES);
const defaultResidentRulesDocs = residentRulesDocs.length > 0
  ? residentRulesDocs
  : ['AGENTS.md', 'CLAUDE.md', '.cursorrules', '.aider.conf.yml'].map(normalizeRel);
const retrievalDocs = [...new Set([
  memoryPointerPath,
  memoryIndexPath,
  ...defaultResidentRulesDocs,
  'WORKFLOW.md',
  ...splitPaths(process.env.MEMORY_RETRIEVAL_DOCS),
].map(normalizeRel))];

const blocks = [];

function normalizeRel(file) {
  return file.replace(/\\/g, '/').replace(/^\.\//, '');
}

function isSupportFile(rel) {
  const normalized = normalizeRel(rel);
  if (supportFiles.has(normalized)) return true;
  return path.dirname(normalized) === normalizeRel(memoryDir) && /^feedback_\d{8}_.*\.md$/i.test(path.basename(normalized));
}

function git(args) {
  return execFileSync('git', args, {
    cwd,
    encoding: 'utf8',
    stdio: ['ignore', 'pipe', 'ignore'],
    timeout: 5000,
  }).trim();
}

function readIndex(rel) {
  try {
    return execFileSync('git', ['show', `:${normalizeRel(rel)}`], {
      cwd,
      encoding: 'utf8',
      stdio: ['ignore', 'pipe', 'ignore'],
      timeout: 5000,
    });
  } catch {
    return null;
  }
}

function exists(rel) {
  if (source === 'index') return readIndex(rel) !== null;
  return fs.existsSync(path.join(cwd, rel));
}

function read(rel) {
  if (source === 'index') {
    const body = readIndex(rel);
    if (body === null) throw new Error(`index path missing: ${rel}`);
    return body;
  }
  return fs.readFileSync(path.join(cwd, rel), 'utf8');
}

function markdownLinks(text) {
  const links = [];
  for (const match of text.matchAll(/\[[^\]]+\]\(([^)]+)\)/g)) {
    const raw = match[1];
    const target = raw.split('#')[0];
    if (!target || /^[a-z]+:/i.test(target)) continue;
    links.push({ raw, target });
  }
  return links;
}

function pathCues(text) {
  const cues = [];
  for (const match of text.matchAll(/`([^`]+)`/g)) {
    const raw = match[1].trim();
    const target = raw.split('#')[0];
    if (!target || /^[a-z]+:/i.test(target)) continue;
    if (/\s/.test(target)) continue;
    if (target.includes('=')) continue;
    if (target.startsWith('-')) continue;
    if (target.startsWith('/')) continue;
    if (target.endsWith('/')) continue;
    if (target.includes('<') || target.includes('>')) continue;
    if (target.includes('{') || target.includes('}') || target.includes('*')) continue;
    if (!target.includes('/') && !/^[\w.-]+\.(md|json|ya?ml|toml|txt)$/i.test(target)) continue;
    cues.push({ raw, target });
  }
  return cues;
}

function pathCandidates(doc, target) {
  const candidates = [
    normalizeRel(path.relative(cwd, path.resolve(cwd, path.dirname(doc), target))),
    normalizeRel(target),
  ];
  return [...new Set(candidates)];
}

function anyCandidateExists(doc, target) {
  return pathCandidates(doc, target).some(candidate => exists(candidate));
}

function listMemoryFiles() {
  if (source === 'index') {
    try {
      return git(['ls-files', `${memoryDir}/*.md`])
        .split('\n')
        .filter(Boolean)
        .map(normalizeRel)
        .sort();
    } catch {
      blocks.push(`memory: directory missing from index (${memoryDir})`);
      return [];
    }
  }
  const dir = path.join(cwd, memoryDir);
  try {
    return fs.readdirSync(dir)
      .filter(name => name.endsWith('.md'))
      .map(name => normalizeRel(path.join(memoryDir, name)))
      .sort();
  } catch {
    blocks.push(`memory: directory missing (${memoryDir})`);
    return [];
  }
}

let indexText = '';
let pointerText = '';
if (exists(memoryIndexPath)) indexText = read(memoryIndexPath);
else blocks.push(`memory: index missing (${memoryIndexPath})`);
if (exists(memoryPointerPath)) pointerText = read(memoryPointerPath);
else blocks.push(`memory: pointer missing (${memoryPointerPath})`);

for (const doc of retrievalDocs) {
  if (!exists(doc)) continue;
  const text = read(doc);
  for (const { raw, target } of markdownLinks(text)) {
    if (!anyCandidateExists(doc, target)) {
      blocks.push(`memory-link: ${doc} -> ${raw} is missing`);
    }
  }
  for (const { raw, target } of pathCues(text)) {
    if (!anyCandidateExists(doc, target)) {
      blocks.push(`memory-path: ${doc} -> ${raw} is missing`);
    }
  }
}

for (const rel of requiredAbsent) {
  if (exists(rel)) blocks.push(`memory-boundary: forbidden path exists (${rel})`);
}

for (const rel of listMemoryFiles()) {
  if (isSupportFile(rel)) continue;
  if (rel === normalizeRel(memoryIndexPath) || rel === normalizeRel(memoryPointerPath)) continue;
  const basename = path.basename(rel);
  if (!indexText.includes(basename) && !pointerText.includes(basename)) {
    blocks.push(`memory-index: ${rel} is not indexed or cited; add retrieval path or classify as support-only`);
  }
}

if (blocks.length > 0) {
  console.error('BLOCK: memory integrity check failed');
  for (const block of blocks) console.error(`- ${block}`);
  process.exit(1);
}

console.log('memory-integrity: ok');
