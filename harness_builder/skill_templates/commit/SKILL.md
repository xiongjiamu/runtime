<!--
Skill Template: commit
Pattern: Procedure

PORTING INSTRUCTIONS:
1. Adapt path conventions in §Repo Hygiene to your project's layout
2. Adapt §Step 0 hook wiring to the selected enforcement surface
3. Decide whether the agent may push or only commit (default: commit only)
4. Adapt commit-message generation to your project's commit-message style
5. Replace placeholders: {build_files}, {harness_dir}, {native_harness_root},
   {gate_dir}, {procedure_manifest}, and {workflow_state_path}
6. Save to the selected native procedure location

This template is NOT ready to use as-is. It must be adapted.
-->

---
description: "Stage, hygiene-check, and commit. Enforces repo-hygiene + bypass protocol inline."
---
# Commit — Repo-Hygienic Git Commit

Wraps `git commit` with three things the bare command doesn't enforce:

1. **Repo hygiene** — refuse to stage things that don't belong (build
   artifacts, large media, IDE config, secrets).
2. **Local gate wiring** — ensure the native git hooks are wired
   on this checkout, so commit-time enforcement actually fires. The scaffold
   uses both `pre-commit` and `prepare-commit-msg`; `--no-verify` skips
   `pre-commit` but does not skip `prepare-commit-msg`.
3. **Bypass protocol reminder** — if a gate blocks, use only the bypass path
   that the native procedure manifest marks active; never let the agent
   self-authorize a `--no-verify` shortcut.

## Arguments

`$ARGUMENTS` — Optional commit message. If omitted, the skill drafts one
from staged changes. Append `push` to also push after commit.

## Repo Hygiene — What Belongs in Git

Git stores **end products and source of truth**. Intermediate artifacts don't.

**Commit**: source code, design docs, test source, build definitions
({build_files}), harness/workflow ({harness_dir}), session state.

**Never commit**:

| Category | Pattern | Why |
|----------|---------|-----|
| Videos / large media | `*.mp4`, `*.avi`, `*.mov` | Bloats repo permanently |
| Build artifacts | `build*/`, `*.o`, `*.so` | Regenerated from source |
| Generators (deliverables only) | `*/generators/*.py` | The output is the deliverable |
| Process logs | `code_review/`, `test_audit/` | Findings applied to code |
| Cache / bytecode | `__pycache__/`, `*.pyc` | Regeneratable |
| IDE config | `.clangd`, `.vscode/` | Per-developer preference |
| Credentials | `*.env`, `credentials.*` | Security |

> Rule of thumb: if it can be regenerated from something already in the repo,
> don't commit it.

## Step 0: Wire the Git Hooks (one-time per checkout, idempotent)

If your project uses content-addressed proofs (see
`design_notes/content_addressed_proofs.md`) or any other commit-time check
in `{native_harness_root}/git-hooks/`, those hooks run only when git
knows about them. Wire them via `core.hooksPath` if not already set. For Claude
Code this root may be `.claude`; for Codex/OpenCode or other platforms, use
the native harness root selected during init.

```bash
CURRENT=$(git config --get core.hooksPath || echo "")
if [ -z "$CURRENT" ]; then
  git config core.hooksPath {native_harness_root}/git-hooks
  echo "[commit] Wired core.hooksPath = {native_harness_root}/git-hooks (one-time setup)"
elif [ "$CURRENT" = "{native_harness_root}/git-hooks" ]; then
  : # already wired — no-op
else
  echo "[commit] STOP: core.hooksPath is already set to '$CURRENT'."
  echo "[commit] Refusing to overwrite — that would disable any existing"
  echo "[commit] hooks the user or repo configured (lint, format, secret-scan)."
  echo ""
  echo "To wire this repo's hooks alongside your existing hooks,"
  echo "make '$CURRENT/pre-commit' chain to {native_harness_root}/git-hooks/pre-commit"
  echo "and '$CURRENT/prepare-commit-msg' chain to {native_harness_root}/git-hooks/prepare-commit-msg:"
  echo ""
  echo "    # at the end of $CURRENT/pre-commit"
  echo "    exec {native_harness_root}/git-hooks/pre-commit \"\$@\""
  echo "    # at the end of $CURRENT/prepare-commit-msg"
  echo "    exec {native_harness_root}/git-hooks/prepare-commit-msg \"\$@\""
  echo ""
  echo "Then re-run /commit."
  exit 1
fi
```

Skip this step only if your project has an equal or stronger commit/submission
boundary.

## Step 1: Stage Changes

If nothing is staged, show `git status -s` and ask what to stage.
If changes are already staged, proceed to Step 2.

Prefer `git add <file1> <file2>` over `git add -A` or `git add .`. Wildcard
adds can pull in `.env`, generated artifacts, or large binaries the user
didn't intend.

If tests or review just ran, include the native workflow state file in the
explicit staging list. Also stage durable review/audit evidence files when the
native gate reads them from the index. If the native git gate records
`last_unit_test_evidence_sha256`, stage the referenced unit-test evidence log;
the gate validates the staged/index copy, not an unstaged worktree log. Do not
rely on unstaged workflow state or unstaged evidence to satisfy the commit gate.

## Step 2: Hygiene Check (after staging)

Scan staged files for violations:

```bash
# Large files (>5MB)
git diff --cached --name-only | while read f; do
  size=$(git cat-file -s :0:"$f" 2>/dev/null || echo 0)
  [ "$size" -gt 5242880 ] && echo "LARGE: $f ($(($size/1048576))MB)"
done

# Banned patterns
git diff --cached --name-only | grep -E '\.(mp4|avi|mov|pyc|so|o)$' && echo "BLOCKED: binary/media"
git diff --cached --name-only | grep -E '__pycache__/|\.vscode/' && echo "BLOCKED: cache/IDE"
git diff --cached --name-only | grep -E '\.env$|credentials\.' && echo "BLOCKED: credentials"
git diff --cached --name-only | grep -E '^build' && echo "BLOCKED: build artifacts"
```

If any BLOCKED items found: unstage them (`git reset HEAD -- <file>`) and
warn the user. Do not commit blocked files.

## Step 3: Preflight Inventory

List the exact staged scope before deciding which procedures/evidence are
required:

```bash
git diff --cached --name-status
git diff --cached --stat
```

Then map staged paths to likely required procedures. This table is a baseline
for porting; the native procedure manifest and project-specific resident rules
remain authoritative after setup:

| Staged path / change | Required procedure or gate | Evidence to stage |
|----------------------|----------------------------|-------------------|
| `src/`, `lib/`, app code, build manifests | `/test-unit`, `/review` | test command/evidence metadata in state, self-review, external-review, `{workflow_state_path}` |
| `test/`, `tests/`, non-unit test output, test harness | `/test-unit`, `/test-audit` if installed or `{gate_dir}/test-audit.md` | test command/evidence metadata in state, audit/review evidence, `{workflow_state_path}` |
| `memory/`, `memory_system.md`, resident rules with memory instructions | `/optimize-harness quick` if maintenance changed, memory integrity gate | memory docs/index changes, `{workflow_state_path}` if changed |
| docs/spec/design that define behavior | `/sync-docs` if installed, `/test-unit` where behavior changed, `/review` | docs diff, test/review evidence |
| bug fix, regression from user feedback, or surprising failure | knowledge-capture decision; write `{memory}/gotchas.md` if the pitfall is reusable | gotcha entry or explicit no-write rationale |
| durable user preference or correction about how the agent should work | feedback memory convention from `{memory}/feedback_README.md` | `feedback_*.md` entry or explicit no-write rationale |
| unfamiliar domain, external protocol/API, reference implementation | `/research` if installed or `{gate_dir}/research.md` | research notes or cited source docs |
| new external library, ABI, FFI, weak-typed integration | `{gate_dir}/integration.md` or target `/integration` if created | API surface, gap analysis, integration design |
| workflow/procedure/gate files | `/optimize-harness quick`, `/review` | harness review evidence, `{workflow_state_path}` |

If a required procedure is missing, do not improvise silently. Check the native
procedure manifest (`{procedure_manifest}`) for either:

- an active native procedure/command
- a STOP Gate References row that points to a gate file
- a compatibility-only/omitted note with the trust boundary

If none exists, stop and report the missing procedure/gate mapping as a harness
defect before committing.

## Step 4: Evidence Checklist

Before the final gate command, list:

```text
Staged paths:
- ...

Required procedures/gates:
- ...

Evidence expected in this commit:
- test evidence metadata: ...
- review evidence: ...
- memory integrity/index evidence: ...
- knowledge-capture decision: gotcha/feedback/lesson/docs/no-write rationale
- audit/integration/research evidence: ...
- workflow state: {workflow_state_path}

Missing or intentionally not required:
- ...

Final gate command:
{native_harness_root}/git-hooks/pre-commit
```

For higher-trust release or regulated projects, prefer CI-produced test/build
artifacts and human/external-tool review reports that the same local authoring
agent cannot fabricate. This is optional policy unless the target project
chooses it during setup; the default local harness still accepts configured
repo-local evidence plus distinct +1/+2 review provenance.

## Step 5: Run The Canonical Gate Command

If the project uses a native git hook wrapper, run that wrapper as the
canonical preflight command before `git commit`:

```bash
{native_harness_root}/git-hooks/pre-commit
```

Do not tell users to run `evaluate-commit-state.cjs` directly unless the command
also supplies every environment variable normally set by the wrapper, including
memory-integrity and bypass-token paths. The wrapper is the source of truth.

The native gate validates workflow state, repo-local review evidence, and
sha-bound unit-test evidence from the staged commit/index, not from unstaged
worktree files. Before preflight, ensure updated workflow state, referenced
unit-test logs, and durable review/audit evidence are staged intentionally.

If the gate reports `workflow enforcement paused`, do not treat that as the
harness being disabled. It means user-controlled advisory workflow-debt gates
are paused; commit-scope freshness is not paused. Staged verification-relevant
files still require fresh unit-test and review proof. Memory integrity, memory
drift, state readability, and hook wiring also still apply. Do not activate or
pause workflow enforcement from `/commit`; use `/workflow` only on explicit user
request.

## Step 6: Generate Commit Message

If no message was provided in `$ARGUMENTS`:

1. Read `git diff --cached --stat` and `git diff --cached` (first 200 lines).
2. Read `git log --oneline -5` for style reference.
3. Draft a concise commit message (1-2 lines) focused on **WHY**, not WHAT.
4. Show the draft to the user before committing if the change is non-trivial.

## Step 7: Commit

```bash
git commit -m "$(cat <<'EOF'
<message>
EOF
)"
```

Use a heredoc to preserve formatting and avoid shell escaping issues.

**If the commit is blocked by a gate**:

- Read the gate's error message and address the root cause. Run the missing
  test, do the missing review, audit the missing logs.
- Do NOT pass `--no-verify` to git commit. The scaffold's
  `prepare-commit-msg` hook is installed specifically to catch that bypass, but
  attempting it is still a policy violation and should be reported.
- Do NOT disable hooks with `git -c core.hooksPath=...`, `git config
  core.hooksPath ...`, hook deletion, or hook rewriting to get a commit
  through. Local hooks cannot mechanically stop an actor who disables the hook
  path before Git runs, so the agent must refuse and report the requested
  bypass unless a stronger CI/server-side/runtime boundary is explicitly
  documented.
- The ONLY legitimate skip is the active bypass path listed in the native
  procedure manifest. If `/bypass-gate` is active, invoke
  `/bypass-gate <gate> "<verbatim user quote>"` separately on explicit user
  authorization. If bypass is omitted or status-only, stop and report that this
  harness has no active bypass procedure. The agent is NEVER authorized to mint
  a bypass token unilaterally.

## Step 8: Push (if requested)

If `$ARGUMENTS` contains `push`:

```bash
git push origin $(git branch --show-current)
```

Push is a hard-to-reverse action visible to others. Only push if the user
explicitly asked for it in the same turn. Never push to `main`/`master`
without confirmation. Never `--force` push without explicit confirmation,
and never to protected branches.

Report the commit SHA and push status when done.

## Pitfalls

| Pitfall | Fix |
|---------|-----|
| `git add -A` includes secrets/artifacts | Stage by name |
| `--no-verify` to bypass a blocking gate | Do not use it; use only the manifest-listed active bypass path; `/bypass-gate` only if active |
| `git -c core.hooksPath=/dev/null commit` or hook-path rewiring | Refuse and report; local hooks cannot police disabled hooks |
| Confusing paused workflow with disabled harness | Memory integrity and state sanity still run; use `/workflow status` |
| Amending instead of new commit | Default to new commits; amend only on explicit user request |
| Pushing without asking | Push only when `push` arg present AND user asked this turn |
| Skipping Step 0 on a fresh clone | Native git hooks do not fire — gate has no teeth |
