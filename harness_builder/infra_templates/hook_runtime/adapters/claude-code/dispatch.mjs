#!/usr/bin/env node
import { loadConfig, createDispatcher } from '../../core/index.mjs';
import { normalizeEvent } from './normalize.mjs';

async function readStdin() {
  let input = '';
  for await (const chunk of process.stdin) input += chunk;
  return input;
}

async function main() {
  const body = await readStdin();
  if (!body.trim()) return;
  let raw;
  try { raw = JSON.parse(body); } catch { return; }

  const cwd = process.env.CLAUDE_PROJECT_DIR || raw.cwd || process.cwd();
  const config = loadConfig(cwd);
  const { dispatch } = createDispatcher(config, cwd);
  const result = await dispatch(normalizeEvent(raw, cwd));

  if (result.action === 'block') {
    process.stderr.write(`${result.message || 'Blocked by harness hook'}\n`);
    process.exit(2);
  }
  if (result.message) process.stdout.write(`${result.message}\n`);
  if (result.inject) process.stdout.write(`${result.inject}\n`);
}

main().catch(err => {
  process.stderr.write(`[harness hook] ${err.message}\n`);
});
