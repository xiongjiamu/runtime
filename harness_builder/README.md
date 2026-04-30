# Harness Builder

**Version**: 0.3.4
**Author**: jiecai/j00771170

Harness Builder is a portable package for unfolding a development harness into
a target software project. The unfolded harness gives coding agents durable
project memory, explicit workflow procedures, review/test gates, and native
commit-time enforcement.

The builder is not meant to remain as project-facing documentation after
unfolding. In ordinary target projects, `harness_builder/` is temporary setup
input and is removed during final `POST_INIT.md` cleanup.

## What This Package Is

This directory contains:

- setup instructions that guide an agent through interactive harness unfolding
- portable templates for resident rules, workflow, memory, procedures, gates,
  hooks, and review agents
- platform-surface guidance for adapting those templates to Codex, OpenCode,
  Claude Code, Cursor/Windsurf, Aider, plain prompt/API agents, and similar
  coding-agent environments
- native git-gate scaffolds that provide a platform-independent enforcement
  fallback
- optional native runtime-hook scaffolds for platforms that can prove
  prompt/tool/compact hook support
- tests, benchmark protocols, and the clean benchmark sample adjacent to the builder under
  `../test/`

Use this builder when a project needs agent-operable structure instead of
one-off prompts: repeatable session startup, memory retrieval, test discipline,
review discipline, and guardrails around risky commits.

## Setup Entrypoints

For unfolding, the agent should run `INIT.md`.

`README.md` is orientation: it explains what is in the builder. `INIT.md` is the
operator/setup-agent entrypoint: it gives exact prompts, the confirmation model,
and the loop that drives `harness-init.md` and `POST_INIT.md`.

Do not ask an agent to infer setup from this README. If a user says "run
INIT.md", the agent must treat `INIT.md` as the source of truth, follow its
verbatim prompt rule, and use its confirmation model.

Core setup files:

| File | Purpose |
|------|---------|
| `INIT.md` | Setup entrypoint for the operator and setup agent. |
| `harness-init.md` | Initial interactive setup procedure and template selection. |
| `POST_INIT.md` | Native unfolding, enforcement wiring, cleanup, and effectiveness review. |
| `PRINCIPLES.md` | Design principles behind the harness. |
| `memory_system.md` | Memory model reference. |

The expected operator prompt is in `INIT.md`; do not copy a setup recipe from
this README.

## What Gets Unfolded

The target project receives a native harness shaped for its selected agent and
workflow. Typical outputs include:

- resident rules file, such as `AGENTS.md`, `CLAUDE.md`, `.cursorrules`, or a
  platform-specific equivalent
- `PROJECT.md` with project facts and path taxonomy
- `WORKFLOW.md` with the chosen `lite` or `full` implementation cycle
- `memory/` with `MEMORY.md`, `MEMORY_INDEX.md`, gotchas, architecture notes,
  and project-specific durable knowledge
- native procedure/command files for tasks such as resume, test, review, commit,
  memory linting, and harness optimization
- reviewer/test-auditor role files where useful
- native hooks or git-gate scripts for test/review/memory enforcement
- optional project-specific procedures for deploy, performance, research,
  debugging, docs sync, and other repeated workflows

The final unfolded project should read as if it owns the harness. Active project
files should not depend on builder/template provenance.

## Builder Contents

```text
harness_builder/
  README.md
  INIT.md
  harness-init.md
  POST_INIT.md
  PRINCIPLES.md
  memory_system.md
  agents/                 reviewer and test-auditor role templates
  gates/                  gate descriptions and checklists
  hooks/                  Claude Code hooks plus cross-platform hook docs/libs
  infra_templates/        platform surfaces, procedure manifest, native git gate, optional hook runtime, init checks
  memory/                 memory starter files and memory architecture docs
  workflow/               workflow template
  skill_templates/        reusable procedure templates
  spec/, design/          starter spec/design docs
  dev_notes/, test/       starter operational docs
```

Adjacent test assets for this version live outside the builder package:

```text
latest/2026_04_23/test/
  TEST_RUNNER_GUIDE.md
  sample_project/
  test_protocols/
  test_runs/
```

## Platform Model

The builder is generic. It should not assume Codex, Claude Code, or OpenCode as
the only target. Platform-specific differences are selected during init from
`infra_templates/platform_surfaces.md`.

Examples:

| Concept | Codex | OpenCode | Claude Code | Other agents |
|---------|-------|----------|-------------|--------------|
| Resident rules | `AGENTS.md` | `AGENTS.md` / native config | `CLAUDE.md` | documented system/rules file |
| Procedures | `.codex/commands/` or manifest | `.opencode/` / `opencode.json` | `.claude/commands/` | native prompt/tool files |
| Enforcement | git hooks/scripts | git hooks/scripts | hooks + git fallback | wrapper, git hooks, or CI |
| Runtime hooks | optional if locally supported and smoke-tested | optional OpenCode plugin | native settings hooks | optional only with proven platform support |

If a platform lacks real-time hooks, the unfolded harness must say so honestly
and provide the strongest available fallback, usually the native git gate.
Even when real-time hooks exist, the native git gate remains the local
commit-time enforcement layer because it runs at Git's staged content boundary.
For Git targets, install both `pre-commit` and `prepare-commit-msg`; the latter
keeps `git commit --no-verify` from silently bypassing the normal pre-commit
hook. Local hooks are not a hostile-local-actor boundary; use required CI,
server-side hooks, or protected branches when that threat model matters.

## Important Guarantees

The builder aims to produce a harness that:

- survives context compaction through durable memory files
- makes workflow state explicit and auditable
- blocks unsafe normal commits when tests, review, or memory integrity are
  missing through the configured local/CI gate
- requires distinct self-review and external review when configured
- records reusable project lessons in indexed memory instead of transient chat
- can be tested by a fresh agent without builder context

These guarantees are only valid after `INIT.md`, `harness-init.md`, and
`POST_INIT.md` complete successfully.

## Testing The Builder

Versioned test assets are under `../test/`.

Start with:

```text
../test/TEST_RUNNER_GUIDE.md
```

That guide separates reusable protocols, the benchmark sample, and curated
release evidence. Scratch and exploratory run output should not be promoted
into `test_runs/` unless it is release-significant evidence.

## Version History

See `CHANGELOG.md` for current unreleased changes and detailed version history.
