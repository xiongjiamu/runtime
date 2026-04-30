<!--
Skill Template: bypass-gate
Pattern: Procedure

PORTING INSTRUCTIONS:
1. Adapt the gate-name list in §Arguments to match the gates your harness has
2. Adapt the token directory path if not using `.claude/bypass/`
3. If your platform supports a Write-guard (Claude Code-style PreToolUse hook),
   wire it so only this skill can write to the active/ directory; otherwise
   note "convention only" in the §Risks section
4. If the native commit/enforcement path does NOT read, validate, scope-bind,
   expire, and consume these tokens, DO NOT install this active workflow.
   Replace the whole body with the compatibility-only status note below or omit
   the command. A warning banner is not enough if runnable stale token steps
   remain.
5. Save to the selected native procedure directory.

This template is NOT ready to use as-is. It must be adapted.
-->

---
description: "Mint a one-shot, scope-bound, user-authorized gate-skip token. Verbatim quote required."
---
# Bypass Gate — Official User-Authorized Gate Skip

## Compatibility-Only Status Note Template

Use this instead of the active workflow below when the platform's native
enforcement does not consume bypass tokens:

```markdown
# Bypass Gate — Not Active On This Platform

This harness does not currently support scoped bypass tokens on `{agent_platform}`.
The native commit gate does not read or consume bypass token files, so creating
one would be false evidence.

If the user explicitly authorizes bypassing the local git hook, the only real
platform boundary is `git commit --no-verify` or the repository's documented
native override. Quote the user's authorization in the session log and explain
which checks were skipped.

Do not create `.claude/bypass/`, `.codex/bypass/`, or other token files unless
the native gate has been ported and tested to consume them.
```

Continue with the active workflow below only if the native enforcement path has
a tested token consumer.

Mint a file-based bypass token that lets `/commit` proceed past ONE specific
commit-gate warning ONE time, on explicit user authorization.

This is the **only** legitimate way to skip a commit gate. It exists because
`--no-verify` (silent, blanket bypass) and "agent decides the gate is wrong"
(self-authorization) are both protocol violations the harness must make
impossible-by-default. A token captures: which gate, the user's verbatim
authorization, the staged tree it applies to, and a 2-hour expiry.

## Arguments

`<gate-name> "<reason>"` — both required.

- **gate-name** must match EXACTLY one of the gate names that your
  commit-gate emits. The baseline commit-gate (see `hooks/claude-code/
  commit-gate.cjs`) emits these — use them verbatim:
  - `unit`           — Source staged without unit tests (or stale)
  - `review`         — Source staged without /review (or review stale)
  - `perf`           — Performance-critical source staged without /test-perf
  - `plan-pivot`     — Pivot detected; plan README not yet updated
  - `audit-logs`     — Remote/target tests ran without /test-audit logs
  - `audit-review`   — Test code modified without /test-audit review
  - `memory-drift`   — Wrong-direction memory edit left canonical/mirror drift unresolved

  PORTING: add more names here ONLY after extending commit-gate.cjs to
  emit the corresponding block. Adding a name here without the matching
  commit-gate block means `/bypass-gate <name>` will mint a valid-looking
  token that never matches any block — the user's authorization is silently
  lost. Common extensions seen in larger harnesses:
{- `smoke`          — Source staged without integration smoke (or stale) }
{- `harness`        — Harness files staged without /optimize-harness }
{- `deliverable`    — Significant doc changed without review }
- **reason** must be a non-empty string that quotes the user's authorization
  verbatim. Example: `"user: 'bypass perf, we'll run it after the commit'"`.

## The Protocol — Read Before Using

**This skill MUST only be invoked when the user has explicitly authorized the
specific bypass for the specific gate in the current conversation turn.**

- Agent self-authorization is a protocol violation. If you are about to invoke
  this skill because YOU decided the gate was wrong or unnecessary, STOP. The
  gate exists to catch mistakes you are specifically prone to. Run the real
  test/review/audit instead.
- The reason field must contain a verbatim quote of what the user said. Not a
  paraphrase, not "user asked me to skip", not "running perf after commit was
  agreed". A direct quote — so a future audit of `.claude/bypass/consumed/`
  can confirm each token traced to an actual user statement.
- One token = one gate = one commit. The token is consumed by commit-gate on
  the commit that would have been blocked, moved to `consumed/` with a
  `consumed_at` timestamp. It CANNOT bypass a second commit.
- Tokens expire 2 hours after creation. A forgotten token cannot silently
  authorize a skip in a later session.
- Tamper/state-integrity warnings (e.g., "timestamp IN THE FUTURE" or
  unreadable `workflow_state.json`) are deliberately NOT bypassable. They catch
  state-tamper or state-corruption risks, not missing processes.

## Step 1: Verify user authorization

Before doing anything, re-read the most recent user message. Confirm:

1. The user explicitly said to skip (or equivalent — "bypass", "skip",
   "don't run", "we'll do it later") the SPECIFIC gate you are about to bypass.
2. Their authorization applies to the CURRENT commit — not a past or
   hypothetical one.
3. You can quote their exact words.

If ANY of these fails, do NOT invoke this skill. Tell the user what you
observed and ask them to authorize explicitly.

## Step 2: Validate gate name

The gate name must match one of the list above exactly (lowercase,
hyphenated where shown). If the user's phrasing doesn't map cleanly to one
of the known gates, tell them — do not guess.

## Step 3: Capture the commit scope

Before writing the token, capture the git state the authorization applies to.
This binds the token to the SPECIFIC commit the user is authorizing — if the
staged tree or HEAD changes before commit-gate runs, the token will be
rejected instead of silently consumed on a different commit.

Run both commands and record the exact outputs:

```bash
git write-tree                                  # 40-char SHA-1 of staged index
git rev-parse HEAD 2>/dev/null || echo none     # 40-char HEAD SHA, or "none"
```

- `git write-tree` is the single fingerprint of "what will be committed".
  This is the same primitive used by content-addressed proofs (see
  `design_notes/content_addressed_proofs.md`) — bypass tokens and proofs both
  bind to the staged tree, so the gate's "clear" decision is content-addressed.
- `git rev-parse HEAD` catches the "mint, unrelated commit lands, try to
  reuse" case.

Both values go in the token's `scope` field (next step). Do NOT invent
placeholder values — if either command fails, tell the user and stop.

## Step 4: Write the token

Create `.claude/bypass/active/<gate>-<ISO8601>-<rand6>.json` with this exact
JSON schema:

```json
{
  "gate": "<gate-name>",
  "reason": "<verbatim user quote>",
  "created_at": "<ISO-8601 UTC now>",
  "expires_at": "<ISO-8601 UTC now + 2h>",
  "session_id": "<current session id if known, else \"unknown\">",
  "scope": {
    "staged_tree": "<40-char SHA-1 from `git write-tree`>",
    "head_sha":    "<40-char SHA-1 from `git rev-parse HEAD`, or \"none\">"
  }
}
```

**Filename template**: `<gate>-YYYYMMDDTHHMMSSZ-<rand6>.json`
- Same timestamp as `created_at`.
- 6-character lowercase-hex random suffix (e.g., from `python3 -c 'import
  secrets; print(secrets.token_hex(3))'`).
- The suffix prevents two same-second mints for the same gate from
  overwriting each other in `active/` and (via `consumeBypass`) in the
  `consumed/` audit trail.

**Platform note — Write guard**: Claude Code-style PreToolUse hooks can
restrict who is allowed to write to `.claude/bypass/active/` so that only
this skill (the in-progress skill) can mint a token; any other caller is
denied. On platforms without per-tool-call hooks, this is convention-only —
the agent must self-discipline. Either way, the protocol is the same: one
mint per `/bypass-gate` invocation, never preemptive batches.

## Step 5: Report

Report back to the user:

- The gate name being bypassed.
- The verbatim reason (to confirm you captured it correctly).
- The token file path.
- Token expiry time.
- Reminder that the token is ONE-SHOT and will be consumed by the next
  commit that would have been blocked by the matching warning.

## Step 6: Do NOT invoke /commit

The user still drives the commit. This skill only mints the token. Once the
user runs `/commit`, commit-gate will consult the token, consume it, and
proceed — or block on OTHER unresolved warnings, in which case the token
stays live until the commit actually goes through.

## Examples

### Valid use

> **User**: `ok we'll run the perf confirm right after. bypass it for now.`
> **Agent**: `/bypass-gate perf "we'll run the perf confirm right after. bypass it for now."`

### Invalid use (agent self-authorization)

> The agent decides perf is a waste of time and invokes
> `/bypass-gate perf "perf gate redundant for this change"` on its own.
> This is a protocol violation. The gate is advisory — the decision to skip
> must be the user's, not the agent's.

### Invalid use (wrong gate)

> **User**: `skip the review, we already looked at this together`
> **Agent**: writes a `smoke` token because source is also staged.
> Wrong. The user authorized `review`, not `smoke`. Mint a `review` token
> only, or ask if `smoke` should also be bypassed.

## Consumption (handled by commit-gate, documented here for completeness)

When the next `git commit` runs, the commit-gate hook (or git pre-commit
hook) does:

1. For each blocking warning, check `.claude/bypass/active/` for a token whose
   `gate` matches the warning AND whose `scope.staged_tree` matches the
   current `git write-tree` AND whose `expires_at` is in the future.
2. If a matching token is found, the warning is suppressed for this commit.
3. After the commit succeeds (PostToolUse on Claude Code, post-commit hook
   elsewhere), the token is moved to `.claude/bypass/consumed/<original
   filename>` with a `consumed_at` timestamp added. It can never authorize
   another commit.

The audit trail in `consumed/` is the receipt: for every gate-skip in repo
history, there is a token file whose `reason` quotes the authorizing user.

## Pitfalls

| Pitfall | Why it matters |
|---------|---------------|
| Paraphrasing the user's reason | Breaks the audit trail. Always quote verbatim. |
| Writing multiple tokens preemptively | Each gate requires explicit authorization. Never batch. |
| Using `review` for a `deliverable` warning | Wrong gate → token never matches → commit stays blocked. |
| Writing directly to `active/` from a script | Bypasses Write-guard (if one exists) and the audit trail. Always go through this skill. |
| Trying to bypass tamper-detection warnings | Not bypassable by design — they catch state-tamper attempts. |
| Recycling an "old" token from a prior commit | Tokens are scope-bound to a specific staged tree + 2-hour window. Old tokens won't match. |
