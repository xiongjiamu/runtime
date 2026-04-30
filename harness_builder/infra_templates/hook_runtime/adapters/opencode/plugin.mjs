import { loadConfig, createDispatcher } from '../../core/index.mjs';
import { normalizeEvent } from './normalize.mjs';

function requiredEvents(config) {
  const events = new Set();
  for (const hook of config.hooks || []) {
    if (hook.enabled === false) continue;
    for (const event of hook.events || []) {
      if (event === 'session.compact.after') events.add('session.compacted');
      if (event.startsWith('tool.') && event.endsWith('.before')) events.add('tool.execute.before');
      if (event.startsWith('tool.') && event.endsWith('.after')) events.add('tool.execute.after');
    }
  }
  return events;
}

async function inject(client, output, sessionID, message) {
  if (!message) return;
  if (output && Array.isArray(output.context)) output.context.push(message);
  try {
    if (sessionID && client?.session?.prompt) {
      await client.session.prompt({
        path: { id: sessionID },
        body: { noReply: true, parts: [{ type: 'text', text: message }] },
      });
      return;
    }
  } catch {}
  try {
    client?.app?.log?.({
      body: { service: 'harness-runtime', level: 'info', message },
    });
  } catch {}
}

export default async function HarnessRuntimePlugin({ client, directory }) {
  let config;
  let dispatch;
  try {
    config = loadConfig(directory);
    ({ dispatch } = createDispatcher(config, directory));
  } catch (err) {
    try {
      client?.app?.log?.({
        body: { service: 'harness-runtime', level: 'error', message: err.message },
      });
    } catch {}
    return {};
  }

  const events = requiredEvents(config);
  const listeners = {};

  for (const eventName of ['tool.execute.before', 'tool.execute.after']) {
    if (!events.has(eventName)) continue;
    listeners[eventName] = async (input, output) => {
      const event = normalizeEvent(eventName, input, output, directory);
      const result = await dispatch(event);
      if (result.action === 'block') throw new Error(result.message || 'Blocked by harness hook');
      await inject(client, output, input?.sessionID || event.args?.sessionID, result.message || result.inject);
    };
  }

  if (events.has('session.compacted')) {
    listeners.event = async ({ event }) => {
      if (event?.type !== 'session.compacted') return;
      const result = await dispatch(normalizeEvent('session.compacted', event.properties || {}, {}, directory));
      await inject(client, null, event.properties?.sessionID, result.message || result.inject);
    };
  }

  return listeners;
}
