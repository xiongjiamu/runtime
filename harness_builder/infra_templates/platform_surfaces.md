# Platform Surfaces

Use this file before copying or adapting harness files. The builder is portable,
but every installed harness must choose native surfaces for the target agent.

## Surface Model

| Surface | Purpose | Required |
|---------|---------|----------|
| Resident rules | File or config the agent auto-loads on every repo session | Yes |
| Procedure discovery | Where slash commands, skills, or prompt procedures are discovered, plus a manifest/router that classifies them | Yes, or documented manual fallback |
| Workflow state | Repo-local state file and helper scripts used by gates | Yes |
| Enforcement | Deterministic checks that can block unsafe commits/actions | Yes |
| Runtime hooks | Native prompt/tool/compact events for memory recall or early nudges | Optional; must be smoke-tested |
| Review isolation | Native way to run +2 review outside the author context | Yes, or documented human/external fallback |
| Memory mode | AUTO-MEMORY or REPO-ONLY source-of-truth decision | Yes |

The portable Claude-shaped paths are reference implementations, not universal
targets. If the target platform has a native surface, install there first and
keep portable files only as compatibility/reference copies.

Platform selection is based on the **agent client/runtime that will read files
and expose commands**, not the model or API provider behind it. For example,
OpenCode configured to call an OpenAI/Codex-compatible API is still an OpenCode
target: use OpenCode resident rules, command discovery, state path, and plugin
surfaces. Do not unfold into `.codex/` merely because the model provider is
OpenAI/Codex.

## Known Platform Profiles

| Platform | Resident rules | Procedures | State path recommendation | Enforcement |
|----------|----------------|------------|---------------------------|-------------|
| Claude Code | `CLAUDE.md` | `.claude/commands/*.md` | `.claude/workflow_state.json` | local git gate for commits; `.claude/settings.json` hooks for real-time support; CI/server-side boundary for hostile local actors |
| Codex | `AGENTS.md` | `.codex/commands/*.md` or documented command manifest | `.codex/workflow_state.json` | local git gate for commits; optional hook config only if the installed Codex supports it and a real event is smoke-tested; CI/server-side boundary for hostile local actors |
| OpenCode | `AGENTS.md` | `.opencode/commands/*.md` or `opencode.json` `command` entries | `.opencode/workflow_state.json` | local git gate for commits; optional plugin events for real-time support; CI/server-side boundary for hostile local actors |
| Cursor / Windsurf | `.cursorrules` or native rules directory if configured | prompt templates or documented procedures | repo-local state under the chosen harness dir | git hook / CI |
| Aider | `.aider.conf.yml` plus repo docs read by config | documented procedures | repo-local state under the chosen harness dir | git hook / CI |
| Plain prompt / API | system prompt or startup prompt file | tool definitions or manual prompt procedures | repo-local state under the chosen harness dir | wrapper script / git hook / CI |

OpenCode specifics were fact-checked against current OpenCode docs:
- project rules: `AGENTS.md`, with `CLAUDE.md` as compatibility fallback
- project commands: `.opencode/commands/*.md` or `opencode.json` `command`
- extra standing instructions: `opencode.json` `instructions`

## Selection Rules

1. Prefer the target platform's native resident rules file.
2. Prefer the target platform's native procedure discovery path.
3. Put workflow state under the same native harness root when the platform has
   one; otherwise use a repo-local harness directory.
3a. Put the procedure manifest at `{native_harness_root}/COMMANDS.md` when the
    platform uses a native harness root, for example `.codex/COMMANDS.md`,
    `.opencode/COMMANDS.md`, or `.claude/COMMANDS.md`. Do not invent
    `procedure_manifest.md` unless the selected platform explicitly requires
    that filename.
4. If the native harness root or resident-rule file already exists, treat it as
   project/agent-owned state first and harness install target second. Inventory
   it, preserve existing content, and use an explicit collision plan before
   writing.
5. Do not claim a copied Claude hook is native just because it lives under a
   non-Claude directory. Audit state, proof, bypass, snapshot, settings, and
   command paths.
6. If a platform lacks real-time tool hooks, commit-time enforcement must inspect
   both workflow state and staged commit scope. State-only gates are not enough.
7. Native git hooks are the first-choice local enforcement layer for Git
   projects. Use both `pre-commit` and `prepare-commit-msg` with the shared
   native gate runner; `git commit --no-verify` skips `pre-commit` but not
   `prepare-commit-msg`. Runtime hooks are earlier UX/memory layers and may
   supplement, not replace, the git gate. Local hooks cannot defend against an
   actor who overrides `core.hooksPath` or disables hooks for the Git invocation;
   require CI/server-side/protected-branch enforcement for that threat model.
8. If a platform lacks a bypass-token consumer, do not install an active-looking
   `/bypass-gate`; install a status note or omit it.
9. If a platform cannot auto-load a file, document the manual startup step in the
   resident-equivalent file and in `PROJECT.md`.

## Existing Native Surface Collision Policy

Existing `.codex/`, `.opencode/`, `.claude/`, resident-rule files, platform
config files, or git hooks are not disposable setup scratch space. They may
contain user preferences, project-specific agent rules, credentials-free config,
or unrelated command workflows.

When a chosen harness target already exists:

- Preserve existing files by default.
- Add harness-owned files only when the path is unused.
- Never delete the selected native root (`.codex/`, `.opencode/`, `.claude/`,
  etc.) as a cleanup shortcut. Some agents auto-touch their native directory
  during setup, so asking the user to remove it can be ineffective and can also
  delete unrelated user/project state.
- A pre-existing native root is not automatically a conflict. If it contains no
  live harness files and no paths that overlap the harness targets, create the
  new harness-owned subdirectories/files directly and preserve unrelated files
  such as a user README or platform placeholder only when the root is a writable
  directory. A file, symlink, or other non-directory at `.codex`, `.opencode`,
  `.claude`, or another selected native-root path is a collision, not an empty
  native root.
- Preserve unrelated pre-existing files byte-for-byte unless the operator
  explicitly approves an edit to that exact file. Do not rewrite them merely to
  satisfy harness provenance wording, command naming, or style preferences.
- If target-file collisions exist, the selected native root is not a directory,
  or collision analysis is non-trivial, build the harness payload outside the
  selected native root in a repo-local sibling staging directory named by
  appending `_staging` to the native folder name: `.codex_staging/`,
  `.opencode_staging/`, `.claude_staging/`, or the same pattern for another
  native root. Never stage inside `.codex/`, `.opencode/`, `.claude/`, or
  another live native root; existing hooks or agent-native file watchers may
  treat those paths as active.
- After inventory and collision review, the setup agent must merge/copy the
  staged files into the selected native root itself. Do not leave "move these
  files into `.codex/`/`.opencode/`" as a manual user step. Stop only if a
  concrete collision requires operator choice or destructive overwrite approval.
  Remove only the `_staging` directory after successful merge.
- If the selected native root or Git config is mounted/read-only by the running
  agent platform, the setup agent cannot complete native installation in that
  turn. This is a platform/runtime boundary, not a successful staged install.
  The agent must stop with a host-finalization note containing exact commands
  for an operator or unrestricted setup process to merge the `_staging` payload,
  remove the staging directory, and set `core.hooksPath`. Do not proceed to
  post-init effectiveness checks until a later unrestricted step verifies the
  native root and git hook configuration in the real worktree.
  If a resumed setup agent still sees the native root or `.git/config` mounted
  read-only, the runtime is still restricted; stop and use an unrestricted
  host/runtime context rather than retrying chmod or continuing with staging.
- If a command name collides, merge only equivalent semantics; otherwise rename
  the harness command and update the manifest/router.
- If resident rules already exist, append or link a harness section rather than
  replacing the file.
- If git hooks already exist, chain them or stop for operator approval; do not
  overwrite hooks silently.
- Record every collision and resolution in `PROJECT.md §Project Paths` notes and
  the setup report.

## Output Contract

During init, record the chosen surfaces in `PROJECT.md §Project Paths`:

| Role | Path | Native? | Notes |
|------|------|---------|-------|
| Resident rules | `<path>` | yes/no | auto-loaded or startup command |
| Procedures | `<path>` | yes/no | command discovery mechanism |
| Procedure manifest | `<path>` | yes/no | mandatory/conditional/compatibility procedure router |
| Workflow state | `<path>` | yes/no | writer scripts |
| Enforcement | `<path>` | yes/no | hook/wrapper/CI |
| Runtime hooks | `<path-or-none>` | optional | prompt/tool/compact events; active only after real firing proof |
| Builder package path | `<external-or-temporary-path>` | no | setup input only; may remain through post-init while templates/guides are needed; remove during final post-init cleanup for ordinary target repos |

During post-init, prove each selected surface works. Existence is not enough:
the target agent must discover rules/procedures, helper scripts must update the
native state file, and enforcement must block a deliberately stale commit.
