const http = require('http');
const crypto = require('crypto');
const { URL } = require('url');

const PORT = Number(process.env.PORT || 8080);
const PROVIDER_BASE_URL = (process.env.PROVIDER_BASE_URL || 'https://api.openai.com/v1').replace(/\/$/, '');
const PROVIDER_API_KEY = process.env.PROVIDER_API_KEY || '';
const DEFAULT_MODEL = process.env.DEFAULT_MODEL || 'gpt-4o-mini';
const SESSION_TTL_SECONDS = Number(process.env.SESSION_TTL_SECONDS || 43200);
const RATE_LIMIT_PER_MINUTE = Number(process.env.RATE_LIMIT_PER_MINUTE || 20);
const DAILY_TOKEN_LIMIT = Number(process.env.DAILY_TOKEN_LIMIT || 200000);

const USERS = parseUsers(process.env.USERS || 'owner:change_me,dev1:change_me');
const ADMIN_USERS = new Set((process.env.ADMIN_USERS || 'owner').split(',').map((s) => s.trim()).filter(Boolean));

const sessions = new Map();
const perMinuteCounter = new Map();
const usageDaily = new Map();

function parseUsers(raw) {
  const result = new Map();
  const pairs = raw.split(',').map((s) => s.trim()).filter(Boolean);
  for (const pair of pairs) {
    const idx = pair.indexOf(':');
    if (idx <= 0) continue;
    const user = pair.slice(0, idx).trim();
    const pwd = pair.slice(idx + 1).trim();
    if (user && pwd) result.set(user, pwd);
  }
  return result;
}

function nowSecond() {
  return Math.floor(Date.now() / 1000);
}

function dayKey() {
  const d = new Date();
  const y = d.getUTCFullYear();
  const m = String(d.getUTCMonth() + 1).padStart(2, '0');
  const day = String(d.getUTCDate()).padStart(2, '0');
  return `${y}-${m}-${day}`;
}

function minuteKey() {
  return Math.floor(Date.now() / 60000);
}

function json(res, status, payload) {
  res.writeHead(status, { 'Content-Type': 'application/json; charset=utf-8' });
  res.end(JSON.stringify(payload));
}

function parseJson(req) {
  return new Promise((resolve, reject) => {
    let data = '';
    req.on('data', (chunk) => {
      data += chunk;
      if (data.length > 1024 * 1024) {
        reject(new Error('Request too large'));
      }
    });
    req.on('end', () => {
      if (!data) return resolve({});
      try {
        resolve(JSON.parse(data));
      } catch (e) {
        reject(new Error('Invalid JSON'));
      }
    });
    req.on('error', reject);
  });
}

function issueToken(username) {
  const token = crypto.randomBytes(24).toString('hex');
  sessions.set(token, { username, exp: nowSecond() + SESSION_TTL_SECONDS });
  return token;
}

function getAuthToken(req) {
  const h = req.headers.authorization || '';
  if (!h.startsWith('Bearer ')) return '';
  return h.slice(7).trim();
}

function authenticate(req) {
  const token = getAuthToken(req);
  if (!token) return null;
  const session = sessions.get(token);
  if (!session) return null;
  if (session.exp < nowSecond()) {
    sessions.delete(token);
    return null;
  }
  return { token, username: session.username };
}

function checkRateLimit(username) {
  const key = `${username}:${minuteKey()}`;
  const count = (perMinuteCounter.get(key) || 0) + 1;
  perMinuteCounter.set(key, count);
  return count <= RATE_LIMIT_PER_MINUTE;
}

function getUserUsage(username) {
  const key = `${username}:${dayKey()}`;
  if (!usageDaily.has(key)) {
    usageDaily.set(key, {
      user: username,
      day: dayKey(),
      calls: 0,
      prompt_tokens: 0,
      completion_tokens: 0,
      total_tokens: 0
    });
  }
  return usageDaily.get(key);
}

function estimateTokens(payload) {
  if (!payload || !Array.isArray(payload.messages)) return 0;
  let chars = 0;
  for (const m of payload.messages) {
    if (m && typeof m.content === 'string') chars += m.content.length;
  }
  return Math.ceil(chars / 4);
}

async function proxyChat(payload) {
  const endpoint = `${PROVIDER_BASE_URL}/chat/completions`;
  const body = {
    model: payload.model || DEFAULT_MODEL,
    messages: payload.messages || [],
    temperature: payload.temperature,
    max_tokens: payload.max_tokens,
    stream: false
  };

  const resp = await fetch(endpoint, {
    method: 'POST',
    headers: {
      'Content-Type': 'application/json',
      Authorization: `Bearer ${PROVIDER_API_KEY}`
    },
    body: JSON.stringify(body)
  });

  const text = await resp.text();
  let data;
  try {
    data = text ? JSON.parse(text) : {};
  } catch {
    data = { raw: text };
  }

  if (!resp.ok) {
    const err = new Error('Provider request failed');
    err.status = resp.status;
    err.body = data;
    throw err;
  }

  return data;
}

async function handler(req, res) {
  const url = new URL(req.url, `http://${req.headers.host}`);

  if (req.method === 'GET' && url.pathname === '/healthz') {
    return json(res, 200, { ok: true, service: 'simple-ai-gateway' });
  }

  if (req.method === 'POST' && url.pathname === '/auth/login') {
    try {
      const body = await parseJson(req);
      const username = String(body.username || '').trim();
      const password = String(body.password || '').trim();
      if (!USERS.has(username) || USERS.get(username) !== password) {
        return json(res, 401, { error: 'Invalid credentials' });
      }
      const token = issueToken(username);
      return json(res, 200, {
        access_token: token,
        token_type: 'Bearer',
        expires_in: SESSION_TTL_SECONDS
      });
    } catch (e) {
      return json(res, 400, { error: e.message || 'Bad request' });
    }
  }

  if (req.method === 'GET' && url.pathname === '/v1/usage/me') {
    const auth = authenticate(req);
    if (!auth) return json(res, 401, { error: 'Unauthorized' });
    return json(res, 200, getUserUsage(auth.username));
  }

  if (req.method === 'GET' && url.pathname === '/v1/usage/all') {
    const auth = authenticate(req);
    if (!auth) return json(res, 401, { error: 'Unauthorized' });
    if (!ADMIN_USERS.has(auth.username)) return json(res, 403, { error: 'Forbidden' });

    const list = [];
    for (const value of usageDaily.values()) list.push(value);
    return json(res, 200, { day: dayKey(), items: list });
  }

  if (req.method === 'POST' && url.pathname === '/v1/chat/completions') {
    if (!PROVIDER_API_KEY) {
      return json(res, 500, { error: 'Server misconfigured: PROVIDER_API_KEY is empty' });
    }

    const auth = authenticate(req);
    if (!auth) return json(res, 401, { error: 'Unauthorized' });
    if (!checkRateLimit(auth.username)) {
      return json(res, 429, { error: 'Rate limit exceeded' });
    }

    try {
      const body = await parseJson(req);
      if (!Array.isArray(body.messages) || body.messages.length === 0) {
        return json(res, 400, { error: 'messages is required and must be a non-empty array' });
      }

      const usage = getUserUsage(auth.username);
      const estimated = estimateTokens(body);
      if (usage.total_tokens + estimated > DAILY_TOKEN_LIMIT) {
        return json(res, 429, { error: 'Daily token limit exceeded' });
      }

      const providerData = await proxyChat(body);

      usage.calls += 1;
      const p = Number(providerData?.usage?.prompt_tokens || estimated);
      const c = Number(providerData?.usage?.completion_tokens || 0);
      const t = Number(providerData?.usage?.total_tokens || p + c);
      usage.prompt_tokens += p;
      usage.completion_tokens += c;
      usage.total_tokens += t;

      return json(res, 200, providerData);
    } catch (e) {
      const status = Number(e.status || 500);
      return json(res, status, {
        error: e.message || 'Internal error',
        provider: e.body || null
      });
    }
  }

  return json(res, 404, { error: 'Not found' });
}

const server = http.createServer((req, res) => {
  handler(req, res).catch((e) => {
    json(res, 500, { error: e.message || 'Unexpected error' });
  });
});

server.listen(PORT, () => {
  console.log(`[simple-ai-gateway] listening on :${PORT}`);
});
