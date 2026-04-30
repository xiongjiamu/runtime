import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const runtimeRoot = path.resolve(__dirname, '..');
const defaultConfig = path.join(runtimeRoot, 'harness-hooks.json');

export function loadConfig(cwd = process.cwd()) {
  const candidates = [
    process.env.HARNESS_HOOK_CONFIG,
    path.join(cwd, '.harness-hooks.json'),
    defaultConfig,
  ].filter(Boolean);

  const filePath = candidates.find(file => fs.existsSync(file));
  if (!filePath) {
    throw new Error(`no hook config found; expected ${defaultConfig}`);
  }

  const raw = JSON.parse(fs.readFileSync(filePath, 'utf8'));
  return validateConfig(raw, filePath);
}

export function validateConfig(raw, filePath = 'hook config') {
  if (!raw || raw.version !== 1) {
    throw new Error(`${filePath}: version must be 1`);
  }
  if (!Array.isArray(raw.hooks)) {
    throw new Error(`${filePath}: hooks must be an array`);
  }
  if (!raw.state_path || typeof raw.state_path !== 'string') {
    throw new Error(`${filePath}: state_path is required`);
  }
  if (raw.state_path.includes('{') || raw.state_path.includes('}')) {
    throw new Error(`${filePath}: state_path placeholder was not replaced`);
  }

  const ids = new Set();
  for (const hook of raw.hooks) {
    if (!hook || !hook.id) throw new Error(`${filePath}: hook id is required`);
    if (ids.has(hook.id)) throw new Error(`${filePath}: duplicate hook id ${hook.id}`);
    ids.add(hook.id);
    if (!hook.handler || typeof hook.handler !== 'object') {
      throw new Error(`${filePath}: hook ${hook.id} requires handler object`);
    }
    if (!['module', 'command'].includes(hook.handler.type)) {
      throw new Error(`${filePath}: hook ${hook.id} handler.type must be module or command`);
    }
    if (hook.handler.type === 'module' && !hook.handler.name) {
      throw new Error(`${filePath}: hook ${hook.id} module handler requires name`);
    }
    if (hook.handler.type === 'command' && !hook.handler.run) {
      throw new Error(`${filePath}: hook ${hook.id} command handler requires run`);
    }
    if (!Array.isArray(hook.events) || hook.events.length === 0) {
      throw new Error(`${filePath}: hook ${hook.id} requires events`);
    }
  }

  return {
    version: 1,
    state_path: raw.state_path,
    hooks: raw.hooks,
  };
}
