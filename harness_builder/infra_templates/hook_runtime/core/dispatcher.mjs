import { execFileSync } from 'node:child_process';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { createStateManager } from './state.mjs';
import { matches } from './match.mjs';

const __dirname = path.dirname(fileURLToPath(import.meta.url));

function eventMatches(registered, actual) {
  if (registered === actual) return true;
  if (!registered.includes('*')) return false;
  const re = new RegExp(`^${registered.replace(/\./g, '\\.').replace(/\*/g, '[^.]+')}$`);
  return re.test(actual);
}

function mergeResponses(responses) {
  let action = 'allow';
  const messages = [];
  const stateDelta = {};
  let inject = '';

  for (const response of responses) {
    if (!response) continue;
    if (response.action === 'block') {
      return {
        action: 'block',
        message: response.message,
        state_delta: response.state_delta,
        inject: response.inject,
        source: response.source,
      };
    }
    if (response.action === 'warn') action = 'warn';
    if (response.message) messages.push(response.message);
    if (response.inject && !inject) inject = response.inject;
    if (response.state_delta) Object.assign(stateDelta, response.state_delta);
  }

  return {
    action,
    message: messages.join('\n') || undefined,
    state_delta: Object.keys(stateDelta).length > 0 ? stateDelta : undefined,
    inject: inject || undefined,
  };
}

async function runModuleHandler(handler, event, ctx) {
  const handlerPath = path.join(__dirname, 'handlers', `${handler.name}.mjs`);
  const mod = await import(`file://${handlerPath.replace(/\\/g, '/')}`);
  if (typeof mod.handle !== 'function') {
    return { action: 'warn', message: `handler ${handler.name} missing handle()` };
  }
  return mod.handle(event, ctx);
}

function runCommandHandler(handler, event, ctx) {
  const input = JSON.stringify({ event, state: ctx.state, hook: ctx.hook, cwd: ctx.cwd });
  const command = handler.run.replace(/\$HARNESS_ROOT/g, __dirname);
  const [bin, ...args] = command.split(/\s+/);
  const output = execFileSync(bin, args, {
    cwd: ctx.cwd,
    input,
    encoding: 'utf8',
    stdio: ['pipe', 'pipe', 'pipe'],
  });
  return JSON.parse(output || '{"action":"allow"}');
}

export function createDispatcher(config, cwd = process.cwd()) {
  const stateManager = createStateManager(config.state_path, cwd);
  const enabledHooks = config.hooks.filter(hook => hook.enabled !== false);

  async function dispatch(event) {
    const subscribers = enabledHooks.filter(hook =>
      hook.events.some(registered => eventMatches(registered, event.kind)) &&
      matches(hook.match, event)
    );
    if (subscribers.length === 0) return { action: 'allow' };

    const state = stateManager.readState();
    const responses = [];

    for (const hook of subscribers) {
      const ctx = {
        state: { ...state },
        hook,
        options: hook.options || {},
        cwd,
        statePath: stateManager.statePath,
        updateState: stateManager.updateState,
      };
      try {
        const response = hook.handler.type === 'module'
          ? await runModuleHandler(hook.handler, event, ctx)
          : runCommandHandler(hook.handler, event, ctx);
        if (response) {
          response.source = response.source || hook.id;
          responses.push(response);
        }
      } catch (err) {
        responses.push({
          action: hook.strict ? 'block' : 'warn',
          message: `[Hook ${hook.id}] ${err.message}`,
          source: hook.id,
        });
      }
    }

    const merged = mergeResponses(responses);
    if (merged.state_delta) {
      stateManager.updateState(state => ({ ...state, ...merged.state_delta }));
    }
    return merged;
  }

  return { dispatch, stateManager };
}
