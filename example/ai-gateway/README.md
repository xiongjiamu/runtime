Simple AI Gateway (no external deps)

What this does:
- Team login with username/password
- Bearer token auth
- Rate limit per minute (per user)
- Daily token limit (per user)
- Proxy to provider chat completions endpoint
- Usage query endpoint

Why this exists:
- Do not share Copilot account
- Do not expose provider API key to team members
- Keep API key on server only

Quick start:
1) Copy .env.example to .env and update values
2) Start server:
   npm start
3) Login:
   POST /auth/login
4) Call model:
   POST /v1/chat/completions with Authorization: Bearer <token>
5) Check usage:
   GET /v1/usage/me

Example login request:
POST /auth/login
{
  "username": "owner",
  "password": "change_me"
}

Example chat request:
POST /v1/chat/completions
Authorization: Bearer <token>
{
  "model": "gpt-4o-mini",
  "messages": [
    {"role": "system", "content": "You are a helpful assistant."},
    {"role": "user", "content": "Say hello"}
  ],
  "temperature": 0.2
}

Important notes:
- This is a minimal single-process implementation.
- In-memory sessions and usage reset after process restart.
- For production, move session/usage storage to Redis or DB.
- Add TLS, reverse proxy, and central logging in production.
