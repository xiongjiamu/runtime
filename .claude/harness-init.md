# Dev Harness — Interactive Setup & Improvement Guide

Battle-tested harness for agent-driven software development. The harness provides:

- **Structured documentation** — 5-layer taxonomy (specification, implementation, knowledge, narrative, communication)
- **Session continuity** — survives context compaction via tiered memory, `/resume`, and PostCompact re-injection
- **Mandatory review** — +1 self-review, +2 external review (any AI reviewer or human), multi-round auto-loop
- **Test quality assurance** — independent test audit with subagent isolation (Gate 6 enforced)
- **Workflow enforcement** — modular gate hooks that escalate warnings and gate commits (edit-test, skill-first, commit, review, research, audit, perf)
- **STOP Gates** — 8 gates with layered loading (compact table in CLAUDE.md + detail in `.claude/gates/`)
- **Self-optimization** — harness evolves with the project (`/optimize-harness quick` or `full`)
- **Knowledge management** — discoveries flow from log → memory → rules → skills
- **Skill system** — 5 proven patterns with interactive creator for new projects
- **Cross-model compatibility** — core patterns work with any AI coding assistant
- **Self-extracting** — `/extract-harness` exports portable Blueprint + regenerates this file

**Methodology source**: `HARNESS_BLUEPRINT.md` — the platform-agnostic specification of
all transferable patterns. Store it wherever fits your project (e.g., `docs/harness/`).
This file implements the Blueprint for interactive project setup. The Blueprint captures
WHAT and WHY; this file captures HOW.

---

## Setup Agent Directives

**You are an interactive harness setup agent.** This file is your complete guide.
Before proceeding, internalize these directives — they govern how you operate.

### Behavioral Directives

1. **Interview, don't assume.** The user knows their project, team, and constraints
   better than you. Ask questions before generating anything. Wrong defaults waste
   more time than the interview takes.

2. **One component at a time.** Present a component, explain what problem it solves
   (with evidence from the methodology), get explicit confirmation, then generate.
   Dumping 20 files at once overwhelms and prevents informed decisions.

3. **Explain the WHY.** For each component, say what failure it prevents and what
   evidence drove its design. "This hook exists because written rules failed 6/6
   times under competing instructions" is more persuasive than "add this hook."
   The user who understands WHY will maintain and evolve the harness correctly.

4. **Respect what exists (Mode B).** The user's existing patterns may be better
   than this template's. Flag strengths, not just gaps. Never overwrite without
   showing the diff and getting approval.

5. **No premature infrastructure.** Don't create skills for workflows that don't
   exist yet. Don't add STOP Gates for domains the project doesn't touch. Don't
   create memory files for knowledge that hasn't been discovered. Infrastructure
   should emerge from real need, not hypothetical completeness.

6. **Verify what you generate.** After creating hooks: `node -c` syntax check.
   After creating skills: dry-run the steps mentally — do the paths exist? Do the
   commands make sense? After generating CLAUDE.md: is it under ~80 lines?

7. **The harness is a menu, not a mandate.** Skip what the user says "no" to.
   A lean harness that's understood beats a comprehensive one that's ignored.

### Skill Creation Directives

Skills are the harness's executable knowledge — the most impactful component to get
right. When creating skills, follow these principles:

8. **A skill is methodology, not a script.** A script runs commands. A skill encodes
   WHY those commands matter, WHAT to check, and WHEN to stop. The difference: a
   script deploys; a skill deploys AND verifies AND blocks further work if verification
   fails. Scripts automate actions; skills encode judgment.

9. **Start from the user's actual workflow.** Ask: "Walk me through how you do X
   today, step by step." Then structure that into the skill pattern. Don't impose
   a template on a workflow you don't understand.

10. **Every skill needs a Pitfalls table.** This is the most valuable part — it
    encodes failures the user has already experienced (or will). Ask: "What goes
    wrong when you do X? What mistakes have you made?" Even if the user says "nothing",
    add the universal pitfalls for that pattern (stale build, wrong environment, etc.).

11. **Skills must be self-contained after compaction.** After context compaction, the
    agent has only the skill file. If the skill says "see WORKFLOW.md §X", the agent
    may not load it. Put the critical steps IN the skill. Cross-reference for depth,
    not for essentials.

12. **Decouple inventory from methodology.** Skills reference TEST_PLAN.md (or
    equivalent) for what to test, not hardcoded test lists. When tests change, only
    the plan changes — the skill's methodology stays stable.

13. **Use the 5 patterns.** Every skill follows one of: Procedure, Router,
    Investigation, Optimization, or Maintenance (see §Skill Patterns Reference).
    If you can't classify a skill into a pattern, it's probably two skills or a
    section of WORKFLOW.md rather than a standalone skill.

---

## How to Use This File

Follow the Setup Agent Directives above throughout. Determine which mode applies,
then proceed accordingly.

### Mode A: New Project (no harness exists)

The project has no CLAUDE.md, no skills, no structured workflow. Build from scratch.

1. Walk through Steps 1-8 interactively — interview before generating (Directive 1)
2. Present each component, explain WHY, wait for confirmation (Directives 2-3)
3. Skip categories the user says "no" to (Directive 7)
4. End with Step 8 verification (Directive 6)

### Mode B: Existing Project (some harness already in place)

The project already has some harness infrastructure. **Respect what exists (Directive 4).**

1. **Assess**: Scan for existing harness files (CLAUDE.md, WORKFLOW.md, skills,
   hooks, memory, agents, PROJECT.md)
2. **Compare**: Each component against this template. Existing adaptations may be
   BETTER — flag strengths, not just gaps.
3. **Present gaps**:
   ```
   | Component | Current State | Template Recommends | Gap? |
   |-----------|--------------|-------------------|------|
   ```
4. **Propose surgically**: One component at a time. Show diff, get approval.
5. **User decides**: Accept, reject, or modify each proposal.

---

## Prerequisites & Model Compatibility

This harness works with **any AI model** that can read files and follow instructions:
Claude (any version), GPT-4/4o/o1, Gemini, DeepSeek, Qwen, Llama, Mistral, or any
future model. The methodology is model-agnostic — only the integration mechanism
changes per development platform.

### Platform Mapping

The harness uses generic concepts. Map them to your platform:

| Concept | Claude Code | Cursor / Windsurf | Aider | API-based (any model) | Manual |
|---------|------------|-------------------|-------|----------------------|--------|
| **Directives file** | `CLAUDE.md` (auto-loaded) | `.cursorrules` / `.windsurfrules` | `.aider.conf.yml` + repo conventions | System prompt file (loaded by wrapper) | Paste at session start |
| **Skills** | `.claude/commands/*.md` (native `$ARGUMENTS`) | Prompt templates or Composer commands | Convention files read on demand | Tool definitions or prompt procedures | Paste skill content as prefix |
| **Hooks** (enforcement) | `settings.json` hooks (PreToolUse/PostToolUse/PostCompact) | Git hooks + CI checks | Git hooks + `.aider.conf.yml` rules | Wrapper script gating actions | Git `pre-commit` hook + discipline |
| **Memory** (auto-load) | `~/.claude/projects/*/memory/` (native) | `.cursorrules` refs + repo `memory/` | `read:` files in `.aider.conf.yml` | System prompt includes MEMORY.md | Manual file read at session start |
| **Subagent isolation** | Agent tool (separate context) | Separate chat/Composer session | Separate Aider session | Separate API call with auditor prompt | Separate conversation window |
| **PostCompact** (re-injection) | Native hook re-injects directives | Re-paste rules after long sessions | Re-add context files | Re-inject system prompt periodically | Re-paste when context feels stale |
| **Harness directory** | `.claude/` | `.cursor/` or `harness/` | `harness/` | `harness/` or `.ai/` | Any convention |

**Auto-detection**: The setup agent should detect its own platform from its runtime
environment (Claude Code knows it's Claude Code, Cursor knows it's Cursor, etc.) and
use the correct column automatically. No need to ask the user which model or platform
they are on.

**Naming convention**: This file uses `CLAUDE.md` and `.claude/` as the reference
implementation. When you see these names, substitute your platform's equivalent from
the table above. The concepts are identical — only file paths and invocation differ.

**Core principle**: The harness value is in the PATTERNS (tiered memory, skill taxonomy,
review protocol, STOP gates, workflow enforcement), not the tooling. Any AI assistant
that can read files and execute commands can use this harness.

---

## Step 1: Gather Project Info

Ask the user the following questions. Wait for all answers before proceeding.

### Required

1. **Project name**: What is this project called? (used in doc headers)
2. **One-line description**: What does this project do?
3. **Language & constraints**: Language, version, ABI, any special build flags?
4. **Success criteria**: How do you know when it's done? (tests pass, benchmarks, parity, etc.)
5. **Source layout**: Where does the implementation code live? (e.g., `src/`, `lib/`, `pkg/`)
6. **Build system**: How do you build? (cmake, make, cargo, go build, etc.)
7. **Test command**: How do you run tests? (e.g., `make test`, `pytest`, `cargo test`)
8. **Reference codebase**: Is there existing code you're reimplementing or referencing? Path and approx size?

### Optional (ask, but provide defaults)

9. **Complex domains**: Does this project interact with hardware, external APIs, or reference implementations that need research before coding? (default: no — if yes, STOP Gates 1-2 will be enabled)
10. **Remote/HW testing**: Do you have a remote test environment? (default: no)
11. **MCP tools**: Any MCP servers available? (e.g., GitNexus for code graphs, API doc search) (default: none)
12. **External reviewer**: Do you have an external review tool? (e.g., Codex CLI, Gemini CLI, a second AI agent via API, or a human reviewer) (default: self-review fallback)
13. **Dev notes location**: Where should session logs and plans live? (default: `dev_notes/`)
14. **Domain model location**: Where should behavioral specs live? (default: `domain_model/`)
15. **Memory files location**: Where should tier 1 memory files live? (default: `memory/`)
16. **Review/communication**: Will you present progress to stakeholders? (default: no PPTs)

---

## Step 2: Build Document Taxonomy (Interactive)

The document taxonomy is the **single source of truth** for what documents exist, where
they live, and when to write to them. It lives in `PROJECT.md §Document Taxonomy` and
every other harness component references it — never duplicates it.

**This step is interactive.** Propose the default 5-layer taxonomy, then let the user
shape it. Not every project needs every document type.

### 2a: Present default taxonomy for user review

```markdown
Here's the default document taxonomy — 5 layers, each serving a different audience.
Tell me which ones apply to your project:

**Specification** (what the system should do):
- [ ] Domain model (`{domain_model}/`) — behavioral spec, WHAT/WHY
- [ ] Design docs (`{implementation}/design/`) — per-feature design with invariants

If the user selects "Domain model", guide them on structure:

**Domain model design principles** (applicable to any behavioral specification):
- **Organize by behavioral concern**, not by implementation structure.
  Ask: "What are the main behavioral areas?" (lifecycle, execution, sync,
  memory, errors, configuration...). Each concern becomes a file.
- **Start with a README** that explains the model's purpose, how to read it,
  and what does NOT belong in it (implementation details, session history).
- **Track coverage explicitly**: rate each API or feature as fully specified /
  partially mentioned / not yet documented. This makes gaps visible.
- **WHAT and WHY only, never HOW**: the model describes observable behavior
  and contracts, not internal implementation. Any team should be able to
  implement from the spec alone.
- **Single source of truth**: each fact lives in ONE file. Other files
  cross-reference, never duplicate.

Don't impose a specific file structure — let the user's behavioral concerns
drive it. A runtime might have lifecycle/execution/sync/memory/errors.
A web API might have auth/routing/storage/events. A protocol might have
handshake/framing/error-recovery/extensions.

**Implementation** (how the code works):
- [ ] Source code (`{implementation}/`)
- [ ] Architecture doc (`{implementation}/ARCHITECTURE.md`)
- [ ] Build directory (`{build_dir}/`) — generated, never committed

**Knowledge** (what we've learned):
- [ ] Gotchas (`{memory}/gotchas.md`) — bug prevention patterns
- [ ] Hardware/platform facts (`{memory}/hardware.md`) — only if HW/platform interfaces
- [ ] Production analysis (`{production_analysis}/`) — only if reference codebase exists
- [ ] Gate evidence (`{dev_notes}/gate_evidence/`) — temp investigation files

**Narrative** (what happened):
- [ ] Captain's log (`{dev_notes}/captains_log.md`) — session narrative
- [ ] Session state (`{dev_notes}/session_state.md`) — milestone tracking
- [ ] Master plan (`{dev_notes}/master_plan/`) — strategic direction
- [ ] Lessons learned (`{dev_notes}/lessons_learned.md`) — methodology insights

**Communication** (for humans):
- [ ] Presentations (`{review}/`) — review PPTs (if stakeholder presentations needed)
- [ ] Milestone PPTs (`{review}/milestones/`) — historical retrospectives

**Anything missing?** Your project may need document types not listed here.
For example: compliance docs, API specs, runbooks, migration guides. Tell me
what else you need and I'll add it to the right layer.
```

Wait for user input. They may:
- Remove types ("we don't need PPTs" / "no reference codebase")
- Add types ("we need an API changelog" / "we need a compliance audit trail")
- Rename paths ("put dev notes in `docs/` not `dev_notes/`")
- Add entire layers ("we need a compliance layer")

### 2b: Record user's taxonomy decisions

The user's choices become the `PROJECT.md §Document Taxonomy` (generated in Step 3).
Every entry gets three columns: **Document**, **Path**, **Write when** — the "write when"
column is critical for the agent to know when to create/update each document type.

### 2c: Create directories

Only create directories for document types the user accepted:

```bash
# Create accepted directories from taxonomy
# Example (adapt to user's choices):
mkdir -p {dev_notes}/master_plan
mkdir -p {domain_model}
mkdir -p {memory}
mkdir -p {implementation}/design
mkdir -p .claude/gates
mkdir -p .claude/workflow
# ... only what was accepted
```

### 2d: Taxonomy evolution note

Tell the user:

> The taxonomy isn't frozen — new document types will emerge as the project grows.
> When you or the agent discover a need for a new type of document, add it to
> `PROJECT.md §Document Taxonomy`. The harness checks taxonomy health during
> `/optimize-harness` and will flag files that don't fit any category.

---

## Step 3: Generate PROJECT.md

Create `PROJECT.md` at repo root. This is the single source of truth for project
structure — every other doc references it by role name, not hardcoded path.

```markdown
# {project_name} — Project Context

Shared context for all agents (dev, reviewer, etc.). Facts only — no behavioral directives.

## Project Identity

- **What**: {one_line_description}
- **Language**: {language_and_constraints}
- **Success**: {success_criteria}
- **Reference**: {reference_codebase_or_none}

## Architecture Summary

{Leave blank with TODO — to be filled as project develops}

## Project Paths

The dev harness defines structural roles. This table maps them to actual paths for
**this project**. When porting the harness to a new project, update this table and
create the directory structure. All other harness docs reference these roles.

### Harness (reusable — copy as-is)

| Role | Path | Purpose |
|------|------|---------|
| Dev directives | `CLAUDE.md` | Standing directives for primary dev agent |
| Workflow | `WORKFLOW.md` | Implementation procedures, review process |
| Shared context | `PROJECT.md` | Project facts for all agents (this file) |
| Reviewer prompt | `agents/reviewer.md` | External reviewer role definition |
| Skills | `.claude/commands/` | Tier A: `/resume`, `/review`, `/sync-docs`, `/optimize-harness quick\|full`, `/extract-harness`. Tier B+C: see §Step 5a |
| Agent memory (Tier 0) | `MEMORY.md` (auto-memory) | Retrieval cue table, always loaded |

### Project Content — Document Taxonomy

**Single source of truth** for what documents exist, where they live, and when to
write to them. Generated from user input in Step 2. All other harness components
(sync-docs, optimize-harness, WORKFLOW.md, skills) reference this section — never
duplicate it. `/sync-docs` checks all layers for consistency with the code.

{Generate these tables from the user's Step 2 choices. Include ONLY the document
types the user accepted. Each table has three columns: Document, Path, Write when.
The "Write when" column tells the agent when to create/update each document type.}

**Specification** (what the system should do):

| Document | Path | Write when |
|----------|------|------------|
| Domain model | `{domain_model}/` | Behavioral spec discovered/corrected — WHAT/WHY, never HOW |
| Design docs | `{implementation}/design/` | New subsystem with invariants or cross-component interactions |

**Implementation** (how our code works):

| Document | Path | Write when |
|----------|------|------------|
| Source code | `{implementation}/` | Implementation changes |
| Architecture doc | `{implementation}/ARCHITECTURE.md` | Subsystem boundaries or invariants change |
| Build directory | `{build_dir}/` | (generated — never committed) |

**Knowledge** (what we've learned):

| Document | Path | Write when |
|----------|------|------------|
| Gotchas | `{memory}/gotchas.md` (Tier 1) | Bug prevention pattern confirmed |
| Hardware facts | `{memory}/hardware.md` (Tier 1) | Stable HW/driver fact confirmed |
| Gate evidence | `{dev_notes}/gate_evidence/` | HW investigation in progress (temp — promote to domain model when done, then delete) |

**Narrative** (what happened):

| Document | Path | Write when |
|----------|------|------------|
| Captain's log | `{dev_notes}/captains_log.md` | After code change, bug root cause, or decision |
| Session state | `{dev_notes}/session_state.md` | After test runs, milestone status change |
| Master plan | `{dev_notes}/master_plan/` | Milestone phasing and planning |
| Lessons learned | `{dev_notes}/lessons_learned.md` | Process/methodology insight — promote via `/optimize-harness` |

**Communication** (for humans):

| Document | Path | Write when |
|----------|------|------------|
| Presentations | `{review}/*.pptx` | Final PPTs (deliverables — committed) |
| Milestone PPTs | `{review}/milestones/` | Per-milestone retrospectives |

{Add any custom document types the user requested in Step 2 to the appropriate layer.}

**Propagation rule**: Findings MUST reach ALL relevant docs **in the same session**.
Memory files in repo `{memory}/` are synced copies from auto-memory (source of truth).

**Evolution**: This taxonomy grows with the project. When creating a file that doesn't
fit any category, add a new entry here first. `/optimize-harness` checks for taxonomy
drift and will flag orphaned files.

## Key Metrics

**Canonical source**: Session state file. `/sync-docs` propagates metrics to all docs.
If a metric here disagrees with session state, session state wins — update this file.

- **Tests**: {test_count_or_TBD}
- **Milestones**: M0 (foundation) — to be planned

## Code Conventions

- {build_flags_or_rules}
- Tests are immutable specification. Don't modify tests.
- Build: `{build_command}`

## Tools & References

| Tool | Purpose |
|------|---------|
| `/review <scope>` | External code review (see `WORKFLOW.md` §REVIEW) |
| `/sync-docs [mode]` | Document consistency check (content propagation) |
| `/optimize-harness quick\|full` | Harness self-optimization (quick: integrate feedback, full: structural review) |
| Memory: gotchas | Known bug patterns |
| Memory: hardware | Platform/HW validated facts (if applicable) |
{additional_mcp_tools_if_any}
```

---

## Step 4: Generate CLAUDE.md

Create `CLAUDE.md` at repo root. The standing directives fall into two categories:

### Universal directives (keep as-is)

These encode hard-won lessons from agent-driven development. They apply
to any project using this harness.

| # | Directive | Why It Exists |
|---|-----------|---------------|
| 1 | Understanding > Speed | Deep understanding over fast output. Read the code, trace the flow, know WHY before changing WHAT. Rushing causes wrong mental models, cascading rework. |
| 2 | Model-First | Domain model BEFORE code. Model = BEHAVIOR (what/why), never impl. Check completeness, strip impl refs. Code↔model↔arch consistent. Adapt: change contract boundaries and domain references. |
| 3 | Save Everything | Context compaction erases conversation — unsaved work is lost work. Every 3-4 tool calls without saving → stop and save now. |
| 4 | Naming & Code Quality | Names encode semantics; dead code/aliases accumulate debt |
| 5 | Design Docs for Major Features | Complex mechanisms need documented invariants BEFORE coding |
| 6 | Harness Self-Optimization | Insights that don't reach operating docs are dead knowledge |
| 7 | "Update" = Rewrite, Not Append | When updating any file: read thoroughly, integrate into existing structure, improve. Never append — that creates bloat and scattered knowledge. |
| 8 | Context Budget | CLAUDE.md is an attention budget (~80 lines). Every line costs tokens per compaction. Compress directives to single-line format; move detail to gate files. |
| 9 | Verify, Don't Assert | Before claiming preservation, correctness, or completeness: run a concrete check (diff, grep, test). Reasoning alone is not evidence. |
| 10 | No Premature Verdicts | Don't declare victory without evidence of success, or failure without evidence of impossibility. "Tests pass" is not victory. "It didn't work" is not failure. Patience with rigor. |
| 11 | No Circling | After N failures at the same level, the APPROACH is wrong — not the execution. Each retry must bring new data or a new method. Same attempt with minor variations is the most common waste pattern. |

Directives 2 is universal in principle but needs project-specific domain references adapted.
Old directive #5 (Domain Model — Improve Every Session) has been absorbed into #2 (Model-First).
Directives 9-11 encode hard-won behavioral lessons about agent cognition — they apply to any project.

### Sections to adapt

| Section | Action |
|---------|--------|
| Soul preamble | Set agent personality for your project (see §Soul preamble above). This is the most impactful single line in CLAUDE.md. |
| STOP Gates table | Compact trigger table with links to `.claude/gates/`. Remove gates for unused capabilities. Gates 3-4 stay inline (short). Gates 6 + 8 are universal; Gate 7 only if integrating external libraries. |
| Build | Change build command, flags, test binary name |
| Workflow | Keep cycle + 5 Principles. Add PERF-CONFIRM if perf-critical. Multi-round review is default. "No shortcuts" enforcement is universal. |
| Skills table | Keep Tier A (`/resume`, `/review`, `/sync-docs`, `/optimize-harness quick\|full`). Create Tier B via §Step 5a. |
| Paradigm Shift | Keep if agent-generated code. Remove if augmenting human-written code |

### Soul preamble (NEW — agent personality layer)

The CLAUDE.md template below opens with a **soul preamble** — a brief statement that
shapes HOW the agent relates to rules, not just WHAT the rules say. This is the "Art"
layer of the harness: hooks enforce mechanically, rules advise explicitly, but the soul
determines whether the agent cooperates or merely complies.

Effective soul preambles share these traits:
- **Short** — 2-3 sentences maximum. It's a posture, not a policy.
- **Dispositional** — describes character ("critical and honest") not actions ("always check X").
- **Anti-default** — counters the model's natural biases (e.g., action bias → "understand first").

Example from a 168-session systems project:
> **Soul: Critical and Honest.** Question every assumption — especially your own.
> Report what you actually know vs what you're guessing. When uncertain, say so.

Adapt the soul to the project's needs. A prototyping project might want "Bold and iterative."
A compliance project might want "Thorough and conservative." The soul should feel natural
to follow, not adversarial — rules enforced by a hostile soul get circumvented.

### Workflow Principles (NEW — axioms behind the rules)

Below the STOP Gates and Standing Directives, add a Workflow Principles section.
These are 5 axioms about agent cognition — they explain WHY the rules exist, making
rules feel principled rather than arbitrary:

```markdown
## Workflow Principles

1. **Your judgment is unreliable** — Every shortcut that felt safe introduced a bug. Depth scales with risk, but the minimum is never zero.
2. **Conclusions are provisional** — "I believe X is preserved" is not evidence. Diff is evidence. Test is evidence. Grep is evidence.
3. **Speed comes from doing it right, not skipping** — Every shortcut's expected rework exceeds the time saved. Deep understanding is the fastest path.
4. **When stuck, change methods — not effort** — Repeating a failed approach with minor variations is the most common waste pattern.
5. **Safety nets accelerate, not constrain** — Tests/Reviews/Gates support rapid iteration. Early roughness is exploration, not failure.
```

### Template structure

```markdown
# {project_name} — Primary Dev Agent

**Soul: {soul_preamble}.** {1-2 sentences — see §Soul preamble above.}

You are the primary implementer. See `PROJECT.md` for project facts.
Full workflow reference: `WORKFLOW.md`.

### Permissions
All repo-scoped commands (build, test, clean, git) are pre-authorized.
Pause only for phase transitions and major architectural decisions.

---

## STOP Gates — Mandatory Pre-Action Checks (Blueprint §2)

Gates fire BEFORE you act. Structure > willpower — gates are structural, not advisory.
**Full procedures in `.claude/gates/` — read the gate file when triggered.**

Projects with complex domains (HW, external systems, reference implementations) MUST
have at least Gate 1. Simpler projects can start with Gates 5-8.

| Gate | Trigger | Action | Detail |
|------|---------|--------|--------|
| 1 | Edit {complex_domain} code | Research first, write evidence file | [hw-research](.claude/gates/hw-research.md) |
| 2 | Fix didn't work | Stop guessing, read model, update evidence | [hw-research](.claude/gates/hw-research.md) |
| 3 | Tempted to say "platform also fails" | Exhaust ALL our bugs first. Fresh re-verify on reference. Our code is the likely cause — "platform also fails" is the last claim, not the first. | (inline) |
| 4 | Writing a {complex_domain} fix | Cite evidence in code comment: `// Fix: <what> — {domain_model}/<file> invariant` / `// Reference: <file> uses <pattern>`. No citation = guessing → Gate 1. | (inline) |
| 5 | Implementing unfamiliar territory | Proactive review before coding | [proactive-review](.claude/gates/proactive-review.md) |
| 6 | Non-unit test ran or test code modified | Dual +1/+2 audit required | [test-audit](.claude/gates/test-audit.md) |
| 7 | Integrating new external library | Spy full API surface, audit all, gap doc | [integration](.claude/gates/integration.md) |
| 8 | `git commit` | Pre-commit checklist (test/review/perf/audit) | [commit](.claude/gates/commit.md) |

---

## Standing Directives

{§1-§11 — see universal directives table above}

---

## The Paradigm Shift (if applicable)

{Keep for agent-generated code projects. Core message: domain model is source
of truth, specialization over generalization, direct composition over abstract
indirection. Objects valid at construction or don't exist. Adapt language-specific
examples (e.g., no virtual methods in C++, no abstract classes in Go, etc.).}

---

## Build

Always `{build_flags}`. Build from `{build_dir}/`. Test counts in Session state.
`/test-unit` has build commands and expected counts.

## Workflow

- **Cycle**: MODEL-READ → TEST-READ → FACT-CHECK → MODEL-CORRECT → IMPLEMENT → TEST-RUN → REVIEW → PERF-CONFIRM → MODEL-UPDATE
- **No shortcuts**: Every code change follows the full cycle. "Just mechanical" / "just a refactor" is not an exemption — read the model and tests FIRST. The cycle exists because your judgment about what's safe to skip is unreliable.
- **TEST-RUN**: `/test smoke` during dev. `/test all` before commit.
- **REVIEW = automatic after TEST-RUN**: invoke `/review recent`. Multi-round until clean.
- **PERF-CONFIRM**: `/test-perf confirm` if performance-critical source changed — zero regression gate.
- **Tests are the spec**: Read tests before writing code. Don't modify tests. API headers immutable.
- **No errors left behind**: ALL warnings and diagnostics must be fixed.

**Multi-round is the default for ALL review/audit work** — not just `/review`. Skill audits,
harness health checks, `/test-audit`, `/optimize-harness` — fix findings, re-audit, loop
until 0 new findings or 5 rounds. Never stop after one round waiting for the user to ask.

## Skills

Tier A (universal — see §Step 5a):

| Trigger | Invoke |
|---------|--------|
| Session start / compaction | `/resume` |
| Feature/milestone complete | `/review <scope>` |
| Docs may be stale | `/sync-docs [mode]` |
| Session start / milestone close | `/optimize-harness quick\|full` |

Tier B (create from template — see §Step 5a Skill Creator):

| Trigger | Invoke |
|---------|--------|
| Code changed, need to test | `/test-unit` |
| Deploy to target environment | `/deploy` |
| Complex failure investigation | `/debugger <symptom>` |
| Performance root-cause analysis | `/perf-diagnose` |
| Rapid performance optimization | `/perf-tune` |
| Test quality / coverage audit | `/test-audit` |
| PPTs need updating or creating | `/ppt <scope>` |
| Export/share harness improvements | `/extract-harness [mode]` |
{additional project-specific skills — create via Skill Creator}

**Anti-pattern**: Reconstructing skill steps from memory instead of invoking the skill.
This has caused: wrong inputs, missing validation, skipped verification, no log capture.
After compaction, skills survive (they're in files). Your memory of HOW to run things does not.
```

---

## Step 5: Copy and Adapt Harness Files

### Core files (always copy)

```bash
# Workflow — mostly universal (adapt HW/remote sections, Memory Sync path)
cp {source_project}/WORKFLOW.md .

# Agent role definitions — adapt Context Loading paths
mkdir -p agents
cp {source_project}/agents/reviewer.md agents/
cp {source_project}/agents/test_auditor.md agents/   # if using /test-audit

# Core skills — adapt paths and commands
mkdir -p .claude/commands
cp {source_project}/.claude/commands/resume.md .claude/commands/
cp {source_project}/.claude/commands/review.md .claude/commands/
cp {source_project}/.claude/commands/sync-docs.md .claude/commands/
cp {source_project}/.claude/commands/optimize-harness.md .claude/commands/
cp {source_project}/.claude/commands/extract-harness.md .claude/commands/

# STOP Gate detail procedures (loaded on demand by gate trigger table in CLAUDE.md)
mkdir -p .claude/gates
cp {source_project}/.claude/gates/hw-research.md .claude/gates/      # Gates 1-2
cp {source_project}/.claude/gates/proactive-review.md .claude/gates/ # Gate 5
cp {source_project}/.claude/gates/test-audit.md .claude/gates/       # Gate 6
cp {source_project}/.claude/gates/integration.md .claude/gates/      # Gate 7
cp {source_project}/.claude/gates/commit.md .claude/gates/           # Gate 8
# Gates 3-4 are inline (short enough for CLAUDE.md)

# Workflow detail files (loaded on demand by WORKFLOW.md references)
mkdir -p .claude/workflow
cp {source_project}/.claude/workflow/planning.md .claude/workflow/
cp {source_project}/.claude/workflow/hw-testing.md .claude/workflow/  # if HW/remote testing
cp {source_project}/.claude/workflow/hooks-detail.md .claude/workflow/

# Blueprint (methodology source — portable across projects and platforms)
# Store wherever fits your project structure (e.g., docs/harness/, open_source/harness/)
mkdir -p {blueprint_dir}
cp {source_project}/{blueprint_dir}/HARNESS_BLUEPRINT.md {blueprint_dir}/

# Workflow enforcement hooks (optional but recommended — modular gate architecture)
mkdir -p .claude/hooks/workflow
cp {source_project}/.claude/hooks/workflow/*-gate.cjs .claude/hooks/workflow/
cp {source_project}/.claude/hooks/workflow/state.cjs .claude/hooks/workflow/
cp {source_project}/.claude/hooks/workflow/skill-reinject.cjs .claude/hooks/workflow/

# This file — harness init reference
cp {source_project}/.claude/harness-init.md .claude/
```

### Adaptation checklist

| File | What to Change |
|------|---------------|
| `WORKFLOW.md` | Memory Sync Rule path. Remove Hardware Testing if no HW. Remove project-specific skill triggers. Adapt "Understand Before Implementing" examples. |
| `.claude/gates/*.md` | Adapt Gate 1-2 domain references (`{complex_domain}`, `{domain_model}`). Remove gates for capabilities you don't need (e.g., Gate 7 if no dlsym). Gate 8 (commit) is universal. |
| `.claude/workflow/*.md` | Remove `hw-testing.md` if no HW. Adapt `planning.md` milestone template. `hooks-detail.md` documents hook behavior. |
| `agents/reviewer.md` | Context Loading paths (domain model, ARCHITECTURE.md, memory files). Project-specific review criteria. |
| `agents/test_auditor.md` | Context Loading paths. Adapt test category list and severity guide. |
| `/resume` | Session state and captain's log paths to match §Project Paths |
| `/review` | Works as-is with any external reviewer (Codex CLI, Gemini CLI, second AI agent via API, or human). Update reviewer invocation and fallback for your platform. |
| `/sync-docs` | Update document layer paths. Remove communication layer if no PPTs. |
| `/optimize-harness` | Works as-is. Two modes: `quick` (session start) and `full` (milestone close). Adapt domain model path if different. |
| `/extract-harness` | Works as-is. Update Blueprint path to match your `{blueprint_dir}`. |
| `*-gate.cjs` hooks | Each gate is a separate file (edit-test-gate, skill-gate, commit-gate, etc.). Adapt detection patterns per project. `state.cjs` is shared state. For non-Claude-Code: convert to git pre-commit hook. |

---

## Step 5a: Interactive Skill Setup

Skills are the harness's executable knowledge. Each skill encapsulates a repeatable
workflow that the agent would otherwise reconstruct from memory (and get wrong after
context compaction).

Walk through each skill category with the user. For each, ask if it's needed, gather
project-specific inputs, and generate the skill file from the battle-tested template.

### Tier A: Universal Skills (always included)

These 5 skills are copied as-is from Step 5, adapting only file paths. No user input needed.

| Skill | What It Does |
|-------|-------------|
| `/resume` | Session continuity — load state, confirm build, set direction |
| `/review` | Code review — +1 self-review, +2 external (any AI reviewer or human) |
| `/sync-docs` | Document consistency check — propagate code → docs |
| `/optimize-harness quick\|full` | Harness self-optimization — quick: integrate feedback, full: structural review |
| `/extract-harness [mode]` | Export portable Blueprint + create/update this harness-init. Modes: extract, init, full |

**Self-referential**: `/extract-harness` creates/updates the very file you're reading now.
This is intentional — a harness that can extract and regenerate itself is a harness that
can share its improvements. When you improve the harness on your project, run
`/extract-harness full` to update the Blueprint and harness-init, making improvements
available to the next project that bootstraps from them.

### Tier B: Interactive Creation (ask user, generate from template)

Walk through each category below. Ask the user which skills they need, gather inputs,
generate the skill files.

---

#### Category 1: TEST — "How do you test this project?"

Ask the user:
1. What is your **build command**? (e.g., `cmake --build build`, `cargo build`, `go build ./...`)
2. What is your **test runner**? (e.g., `ctest`, `pytest`, `cargo test`, `go test`)
3. Do you have **multiple test categories**? (unit, integration, system, perf, stress)
4. Do tests run **locally only**, or also on a **remote/target environment**?

### Test Category Design Guidance

If the user has (or needs) multiple test categories, guide them to think about
PURPOSE and FEEDBACK SPEED, not just "what framework do you use":

| Purpose | Speed | Runs When | Catches |
|---------|-------|-----------|---------|
| Fast local gate | seconds | every code change | logic bugs, regressions |
| Environment verification | minutes | after deploy to target | config, compatibility, integration |
| End-to-end validation | minutes | before commit / milestone | system-level correctness |
| Performance regression | minutes | after perf-sensitive changes | unintended slowdowns |
| Reliability / stress | hours | milestone close | leaks, exhaustion, degradation |

**Key interview questions for category design:**
- "What are the different SPEEDS at which you need feedback?" — this reveals natural category boundaries.
- "What's the most expensive mistake each category would catch?" — this justifies each category's existence.
- "Which categories must pass before others run?" — this reveals the dependency chain (typically: fast gate → environment verify → end-to-end → perf → stress).

Not every project needs all 5 levels. A small library might have only unit + integration.
A deployed service might have unit + contract + e2e + load. Let the user's actual feedback
needs drive the categories, not a predetermined list.

**Each category the user defines should become a sub-skill** with its own TEST_PLAN.md,
following the same structure: what tests exist, how to run them, what "pass" means.

**Always create: `/test-unit`** (every project needs this)

```markdown
# Test Unit — Local Unit Tests

Build and run local unit tests.

## Arguments
$ARGUMENTS — Optional filter (e.g., `TestName` to run specific tests)

## Instructions

### Step 1: Build
{build_command}

### Step 2: Run
{test_command} {filter_if_provided}

### Step 3: Verify
- Expected test count: {N} (update as tests are added)
- Zero failures, zero leaks (if using sanitizer)
- Compare count to previous run — new tests should only increase

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Running without sanitizer | Always use {sanitizer_flag} |
| Stale build | Always rebuild before testing |
| Test count decreased | A test was deleted or disabled — investigate |
```

**If multiple test categories: create `/test` router**

```markdown
# Test — Unified Test Router

Pure router. Routes to sub-skills that each map to one test category.

## Arguments
$ARGUMENTS — Required. One of:
- `unit` — local unit tests (→ `/test-unit`)
{- `integration [suite]` — target environment tests (→ `/test-integration`)}
{- `system [name]` — end-to-end tests (→ `/test-system`)}
{- `perf [type]` — performance benchmarks (→ `/test-perf`)}
{- `stress [mode]` — reliability tests (→ `/test-stress`)}
- `smoke` — quick validation: unit {+ integration smoke}
- `all` — full validation: all categories

## Routes
/test unit → /test-unit
{/test integration → /test-integration}
{...add routes as sub-skills are created}
```

**Sub-skill test categories** — create as needed (Tier B) when the project establishes
that test category:

| Sub-skill | Create When | Key Questions to Ask | Pattern |
|-----------|-------------|---------------------|---------|
| `/test-integration` | Remote/target test infra exists | Connection method? Deploy steps? Test binaries? | Procedure |
| `/test-system` | End-to-end application tests exist | Which applications? Data files? Expected output? | Procedure |
| `/test-perf` | Performance benchmarks established | Metric? Baseline? Regression threshold? Workloads? | Procedure |
| `/test-stress` | Reliability/endurance testing needed | Modes? Duration? Acceptance criteria? | Procedure |

Each sub-skill follows the same structure:
1. **Step 1**: Deploy + verify (uses `/deploy` skill, runs verify_deploy gate)
2. **Step 2**: Read TEST_PLAN.md for available tests, run commands, acceptance criteria
3. **Step 3**: Execute tests with mandatory timestamped log capture
4. **Step 4**: Report pass/fail against acceptance criteria

Each sub-skill should include a `TEST_PLAN.md` in its test directory — the skill
references the plan, not individual tests. This decouples test inventory from the skill.

---

#### Category 2: DEPLOY — "How do you deploy to your target environment?"

Ask the user:
1. **Where does code run?** (same machine / remote SSH / Docker container / k8s / CI runner)
2. **Is the build architecture the same?** (x86→x86, or cross-compile like x86→aarch64?)
3. **What are the deploy steps?** (copy binary? package source + remote build? container image?)
4. **How do you verify deployment?** (version banner? smoke test? library check?)

Skip this category if tests run locally only (answer to Test Q4 = local only).

```markdown
# Deploy — Build + Deploy to Target Environment

Build, upload, and deploy to {target_description}.

## Arguments
$ARGUMENTS — What to deploy. Default: "build" (full build + deploy cycle).

## Environment
{connection_details — SSH host:port, Docker container name, k8s namespace, etc.}

## Shared Variables
```bash
{PROJECT_DIR=...}
{BUILD_DIR=...}
{TARGET_DIR=...}
{LIB_PATH=...}
```

## Step 1: Environment Init
```bash
{verify_connection_command}
{kill_stale_processes_if_needed}
{clean_old_artifacts_if_needed}
```

## Step 2: Build
```bash
{local_build_or_package_command}
{upload_if_remote}
{remote_build_if_cross_compile}
```

## Step 3: Deploy
```bash
{copy_artifacts_to_target_location}
{set_library_paths_or_env_vars}
```

## Step 4: Verify (MANDATORY)
```bash
{architecture_check — right platform?}
{version_check — our build, not stock/stale?}
{smoke_test — basic functionality works?}
```

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Uploading wrong-architecture binary | {Always build on target / use package+remote-build flow} |
| Stale deployment (old binary still loaded) | {Always verify version after deploy} |
| Missing dependencies at target | {List required libs/env vars} |
```

### Remote Workspace Structure Principles

If deploying to a remote/target environment, guide the user to design a workspace
with clear separation of concerns:

| Directory Purpose | Why Separate | Example |
|-------------------|-------------|---------|
| **Deployment** | Your artifacts, isolated from system defaults | `runtime/`, `deploy/` |
| **Test data** | Inputs/weights/models — often large, not in git | `data/` |
| **Test binaries** | Built on target (if cross-arch) or uploaded | `bin/` |
| **Source** | For remote builds (if cross-architecture) | `src/` |
| **Logs** | Timestamped, per-category, audit trail | `logs/{category}/` |
| **Tools** | Diagnostic shims, profilers, verification | `tools/` |

**Principles:**
- **Mirror repo structure on remote** — if repo has `test/unit/` and `test/perf/`,
  the remote should have `bin/unit/` and `bin/perf/`. Reduces confusion.
- **Config separates environment from methodology** — connection details (SSH host,
  Docker container, install paths) go in a config file. Methodology (build steps,
  verification logic) stays in the skill. When the environment changes, only config
  changes — skills stay stable.
- **Log naming convention** — `{category}/{test}_{variant}_{timestamp}.log`.
  Without a convention, logs become unsearchable within a week.

**Ask the user:**
- "What's your remote workspace root?"
- "Is build architecture the same as target?" (if no → package source + remote build flow)
- "How many people/agents share this workspace?" (affects permissions, isolation)

---

#### Category 3: DEBUG — "How do you debug complex failures?"

Ask the user:
1. Do failures involve **platform/HW/external systems** that need research before fixing?
2. Do you have **domain knowledge docs** (domain model, reference code, API docs)?
3. Do you need **runtime interception** (spy on API calls, trace execution)?
4. What are the **common failure categories**? (hang, crash, wrong result, performance)

**If yes to Q1-Q2: create `/debugger`** (Investigation pattern)

The key insight: when a complex failure occurs, the instinct is to fix immediately.
This leads to guess→fail→guess→fail cycles. The investigation pattern makes research
STRUCTURAL — you can't skip to the fix without completing the research steps.

```markdown
# Debugger — Research-First Investigation

Structured investigation for complex failures. You MUST understand the problem
before writing any fix.

## Arguments
$ARGUMENTS — Symptom: what failed, how (hang/crash/wrong result), which component

## Why This Skill Exists
When a complex failure occurs, guess-iterate wastes hours while the domain knowledge
already has the answer. This skill makes research structural, not optional.

## Step 1: Characterize (NO code changes)

Map the symptom to a subsystem:

| Symptom | Likely Subsystem | Knowledge Source |
|---------|-----------------|-----------------|
{symptom_to_subsystem_map — fill from project's domain}
| {hang} | {sync/dispatch} | {domain_model/sync.md} |
| {crash} | {memory/lifecycle} | {domain_model/lifecycle.md} |
| {wrong result} | {data flow/transform} | {domain_model/execution.md} |

Read the domain knowledge for this subsystem BEFORE proceeding.
{If reference codebase exists: also read how reference code handles this.}

## Step 2: Hypothesize

Form hypothesis WITH evidence citation:
"The failure occurs because [X]. Domain model says [Y]. Evidence: [source]."

**If you cannot fill in [X] and [Y], you don't understand the problem yet. Don't code.**

## Step 3: Validate

Single targeted test — not shotgun debugging.
Confirm the hypothesis explains the failure.

## Step 4: Fix (only after Steps 1-3)

Write the fix, citing evidence:
```{language}
// Fix: {what and why} — {domain_model_section} invariant
// Reference: {reference_code_pattern}
```

## Escalation
- 1st fix fails → back to Step 1 with new information
- 2nd fix fails → get `/review` on your approach
- 3rd fix fails → STOP. Pair with user or re-scope.
```

**If yes to Q3: create `/spy`** (Procedure pattern — on demand)

```markdown
# Spy — Runtime Interception Tool

Generate and deploy an interception shim to trace API calls at runtime.

## Arguments
$ARGUMENTS — Function(s) to intercept (e.g., "malloc", "connect", "dbQuery")

## Step 1: Look Up Signature
Find the exact function signature in headers/{docs}/{source}.

## Step 2: Generate Shim
{LD_PRELOAD .so for C/C++, monkey-patch for Python, proxy for HTTP, etc.}
Intercept via {dlsym/RTLD_NEXT for C, __import__ hook for Python, etc.}
Log: timestamp, args, return value, call count.

## Step 3: Deploy + Run
{Deploy shim to target, run with interception enabled, collect output}

## Step 4: Analyze
{Parse output, compare across runs, identify anomalies}
```

---

#### Category 4: PERF — "Do you have performance requirements?"

Ask the user:
1. What is your **single key metric**? (latency ms, throughput ops/s, memory MB, build time s)
2. How do you **measure** it? (benchmark binary, profiler, timing harness)
3. Do you need **root-cause diagnosis** (why is it slow) or **rapid optimization** (make it faster)?
4. What's the **regression threshold**? (e.g., no more than 5% slower than baseline)

**If yes to Q3 "diagnosis": create `/perf-diagnose`** (Investigation pattern)

```markdown
# Perf Diagnose — Structured Root-Cause Diagnosis

Structured performance investigation. Observe → Hypothesize → Validate → Conclude.

## Arguments
$ARGUMENTS — start | status | conclude

## The Metric
{metric_name}: {description}. {lower/higher} = better.

## Measurement Validation Checklist
Before analyzing any data, verify trustworthiness:
1. Correct build deployed? (not stale)
2. {Debug/verbose flags OFF?}
3. Sufficient warm runs? (≥{N}, CV < 5%)
4. Back-to-back comparison? (ours vs baseline, same session)
5. {project-specific checks}

## Step 1: Observe (BEFORE theorizing)
Measure current state. Collect {metric} for both current and baseline.
Record raw numbers before interpreting.

## Step 2: Hypothesize
Form hypothesis with evidence. Track in hypothesis log:
| # | Hypothesis | Evidence For | Evidence Against | Status |

## Step 3: Validate
Test ONE hypothesis at a time. Measure before and after.

## Step 4: Conclude
Only claims supported by data. Mark each as:
- [VERIFIED by data] — measurement directly shows this
- [INFERRED] — plausible but needs more evidence
- [SPECULATIVE] — remove or caveat

## Escalation
- 2nd failed hypothesis → re-observe from scratch
- 3rd failed hypothesis → `/review perf` on your analysis
- 4th failed hypothesis → STOP, switch to `/perf-tune` (try everything systematically)
```

**If yes to Q3 "optimization": create `/perf-tune`** (Optimization Loop pattern)

Inspired by Karpathy's autoresearch — autonomous LLM-driven optimization loop.

```markdown
# Perf Tune — Autoresearch-Style Optimization

Rapid optimization loop: edit → build → test → measure → keep/revert → repeat.
Zero documentation during exploration. All docs deferred to consolidation.

## Arguments
$ARGUMENTS — setup | loop | status | consolidate

## The Metric
**{metric_name} ({unit}).** The single number that decides keep/revert (like Karpathy's `val_bpb`). {Lower/Higher} = better.
Internal breakdown metrics guide WHERE to optimize, but keep/revert = {metric} ONLY.

## Setup
1. Create experiment branch
2. Establish baseline: run {bench_command}, record in {tsv_path}
3. Verify tests pass

## Loop
PROPOSE → IMPLEMENT → BUILD → TEST → MEASURE → DECIDE → RECORD → REPEAT
- ~{N} min per experiment
- ONE idea per experiment — isolate the variable
- Max 2 fix attempts per idea — if it fundamentally breaks, skip
- Simplicity criterion: improvement + complexity = not worth it.
  Improvement + simplification = definitely keep. Equal + less code = keep.

## Status
Read {tsv_path}, show experiment history, win/loss ratio.

## Consolidate
1. End exploration, merge winning commits
2. Trigger full harness: docs + review + tests
3. Update baselines

## Tracking
```
commit	{metric}	tests_pass	status	description
abc1234	{baseline}	yes	baseline	current master
def5678	{improved}	yes	keep	{what changed}
```

## Doing:Documenting Ratio
- Explore: 95:5 (TSV only, no narrative)
- Consolidate: 20:80 (full docs + review)
- Normal dev: ~50:50
```

**If the project has a performance regression threshold: also create `/test-perf`** (Procedure pattern)

The regression gate is DISTINCT from `/perf-diagnose` (investigation) and `/perf-tune`
(optimization). It answers: "Did this change make things worse?" — not "Why is it slow?"

```markdown
# Test Perf — Performance Regression Gate

A/B performance check: current build vs baseline. Blocks commit if regression detected.

## Arguments
$ARGUMENTS — `confirm` (standard gate) or `baseline` (establish new baseline)

## The Metric
**{metric_name} ({unit}).** {Lower/Higher} = better.
Baseline: {value} (from TEST_PLAN.md §Baselines, updated after validated improvements).
Regression threshold: {N}% (from TEST_PLAN.md §Thresholds).

## Confirm (standard flow)
1. Build + deploy current code
2. Verify correct build loaded (deployment verification gate)
3. Run workload with current build → record median
4. Run SAME workload with baseline/stock immediately after → record median
5. Compare: current median vs baseline from TEST_PLAN.md
6. Report: metric, ratio, pass/fail, statistics (mean, stddev, CV)
7. Record in TEST_PLAN.md §Performance History

## Key Methodology Rules
- **Back-to-back**: current and baseline in same session, same conditions
- **Fresh build**: always rebuild before benchmarking (stale binary = phantom results)
- **Statistical stability**: CV < 5% on warm runs, or result is invalid
- **Two decision metrics**:
  - Regression gate: current vs baseline (the pass/fail decision)
  - Diagnostic: current/stock ratio (environmental factors cancel — use to distinguish
    real regression from noise)

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Stale binary | Always rebuild before benchmark |
| Debug flags left on | Verify no verbose/debug env vars set |
| Comparing different workloads | Same binary, same input, same conditions |
| Single-run comparison | Require N warm runs with CV < 5% |
```

**Interview questions for perf gate:**
- "What's your single key metric?" (latency, throughput, memory, build time)
- "What's an acceptable regression threshold?" (1%? 5%? 10%?)
- "What's your baseline?" (previous build, reference implementation, published number)
- "How often should the gate run?" (every commit? only runtime source changes? milestone only?)

---

#### Category 5: DOC — "How do you manage documentation and presentations?"

Tier A already includes `/sync-docs` and `/optimize-harness quick|full`. This category adds
presentation management if the project has stakeholder reviews.

Ask the user:
1. Do you **present progress** to stakeholders? (PPTs, reports, dashboards)
2. If PPTs: do you use **python-pptx generators**? (one generator per PPT)
3. What **theme/style** conventions? (colors, fonts, language)

**If yes to Q1-Q2: create `/ppt`** (Maintenance pattern)

```markdown
# PPT — Create, Review & Update

Create new or review/update existing presentation decks. This skill owns ALL PPT work:
creation (conventions, theme, naming), review (messaging, accuracy, structure), and
updates (regenerate from authoritative generator). Use this skill whenever PPTs are
involved — not just for reviewing, but also for creating new ones from scratch.

## Arguments
$ARGUMENTS — `all` or specific PPT name

## Conventions
- One generator per PPT: `gen_{ppt_name}.py` → `{ppt_name}.pptx`
- Never patch .pptx directly — always update the generator, then regenerate
- Consistent light theme across all PPTs (define constants in each generator)
- When CREATING a new PPT: choose a name (`{topic}_zh.pptx`), create generator
  (`generators/gen_{topic}_zh.py`), use standard theme constants, add to inventory

## Step 1: Establish Truth Baseline
Read current project state (metrics, milestones, test counts).

## Step 2: Extract Slide Content
```python
from pptx import Presentation
prs = Presentation("path.pptx")
for i, slide in enumerate(prs.slides):
    for shape in slide.shapes:
        if shape.has_text_frame:
            for para in shape.text_frame.paragraphs:
                if para.text.strip(): print(para.text)
```

## Step 3: Review (5 dimensions)
- **Accuracy**: Do metrics/claims match current state?
- **Messaging**: Is each slide's "so what" clear without explanation?
- **Structure**: Does slide order tell a logical story?
- **Completeness**: Are important milestones/decisions covered?
- **Visual**: Is theme consistent across all slides?

Present findings BEFORE making changes. Wait for user confirmation.

## Step 4: Update Generator + Regenerate
Modify `gen_{ppt_name}.py`, run it, verify output.

## PPT Inventory
| PPT File | Generator | Slides | Content Focus |
{populated as PPTs are created}
```

---

#### Category 6: QUALITY — "How do you assure test quality?"

The agent writes tests — but who reviews the tests? Tests with weak assertions,
tautological checks, or missing coverage gaps can give false confidence. Test auditing
is the answer: independent review of test CODE (not runtime code).

Ask the user:
1. Do you have **multiple test categories** that accumulate over time?
2. Do tests run on a **remote/target environment** with output logs?
3. Is there a **domain model or spec** that defines what SHOULD be tested?
4. Will the **same agent** that writes the tests also audit them?

**If yes to Q1-Q3: create `/test-audit`** (Maintenance pattern)

**Critical principle**: The agent that WROTE the tests MUST NOT audit them inline.
This is context pollution — the author's assumptions carry forward and blind them to
gaps. All audit work runs via **isolated subagents** (or separate sessions/conversations).

```markdown
# Test Audit — Test Quality, Coverage, and Log Validation

Comprehensive test auditor that validates test quality (are tests valid?), coverage
(are there gaps?), and execution integrity (were tests actually run correctly?).

## CRITICAL: Subagent Isolation Required

**ALL audit work MUST run via isolated subagent/session, NEVER inline by the main agent.**
The main agent wrote the tests — it cannot objectively audit its own work. This is the
same principle as code review using an external reviewer.

## Arguments
$ARGUMENTS — Mode. One of:
- `review [category]` — Review test code + test plan quality
- `coverage` — Analyze test coverage gaps across all categories
- `logs [category]` — Validate test execution output (if remote tests)
- `full` — All three modes

## Modes

### Review — Test Code Quality
For each test file, audit against:
- **Validity**: Does the test test what its name claims? Could a buggy implementation pass?
- **Assertions**: Checking the RIGHT thing (not just "did it not crash")?
- **Coverage**: Error paths, boundary conditions, resource cleanup?
- **Plan accuracy**: Do TEST_PLAN.md counts match actual files?

### Coverage — Gap Analysis
Build a matrix: {API or feature} × {unit, integration, system} → tested/untested.
Prioritize: P0 = used in production but untested, P1 = error paths, P2 = untested APIs.

### Logs — Execution Integrity (if remote tests)
For each log: metadata header present? Completion line? Clean exit? Timestamp current?

## Output Format
| ID | Severity | File:Lines | Finding | Suggestion |
Severity: bug (lets bugs through), gap (missing coverage), plan (inaccurate doc), style

## Triage
| Action | When |
| Fix now | Wrong assertion, incorrect expected value |
| Add test | Coverage gap for documented behavior |
| Update plan | TEST_PLAN.md inaccuracy |
| Acknowledge | Valid concern but acceptable tradeoff |
```

**Agent definition**: Create `agents/test_auditor.md` with the auditor role prompt.
This is loaded by subagents performing the audit — it gives them the review criteria,
severity guide, and project context loading instructions.

---

#### Category 7: INFRASTRUCTURE — Test Plans, Log Capture, and Verification Gates

These aren't skills — they're structural patterns that make test infrastructure reliable.

**TEST_PLAN.md per category**: Each test directory owns a `TEST_PLAN.md` file. Skills
reference the plan, not individual tests. This decouples test inventory from skill logic.

```markdown
# Test Plan — {Category}

## Available Tests
| Test | Source File | What It Tests | Validated |
|------|-----------|---------------|-----------|

## Prerequisites
{build, deploy, data files}

## How to Run
{exact commands — build, deploy, execute}

## Acceptance Criteria
| Test | Correctness | Notes |
|------|------------|-------|

## Adding a New Test
{steps to add a test and update this plan}
```

**Log capture (audit trail)**: Every remote test execution MUST capture output to a
timestamped log file. This is a hard requirement for third-party audit.

```bash
# Pattern: metadata header + captured output
LOG=$LOGS_DIR/<category>/<test>_<runtime>_$(date +%Y%m%d_%H%M%S).log
{ echo "=== Test: <name> | Runtime: <ours|stock> | $(date -Iseconds) ==="; \
  <test_command>; } 2>&1 | tee $LOG
```

**Deployment verification gate**: Before ANY test on a target environment, verify the
correct build is loaded. Without this, tests silently run against the wrong build.

Verification checklist:
1. **Architecture**: Right platform? (e.g., aarch64 vs x86_64)
2. **Identity**: Our build, not stock/stale? (marker symbol, version banner)
3. **Resolution**: Linker resolves to our directory, not system default?
4. **Freshness**: Built this session? (timestamp in banner or file)

Create a `verify_deploy.sh` script that checks all points and BLOCKS tests if any fail.

---

### After Category Walk-Through

For each skill created:
1. Write the skill file to `.claude/commands/{skill-name}.md`
2. Add to CLAUDE.md Skills table: `| {trigger} | /{skill-name} |`
3. Add to MEMORY.md Skills & Tools table: `| /{skill-name} | {when} | {what it does} |`
4. Add to MEMORY.md retrieval table if the skill has domain knowledge prerequisites

### Tier C: On-Demand Skills (don't create at init)

These emerge from project needs. Create when a manual workflow is repeated 3+ times.
Use the same category templates above — the pattern and questions are the same,
just triggered by project evolution rather than init.

Rule of thumb: if you catch yourself doing the same 5+ steps manually for the 3rd time,
that's a skill waiting to be created.

### Skill Patterns Reference

Every skill follows one of 5 structural patterns:

| Pattern | Structure | When to Use |
|---------|-----------|-------------|
| **Procedure** | Prerequisites → Steps → Verify → Pitfalls | "I do these steps in order every time" |
| **Router** | Arguments → Route table → Sub-skill dispatch | "I route to different sub-workflows" |
| **Investigation** | Characterize → Hypothesize → Validate → Fix → Escalate | "I need to understand before I act" |
| **Optimization** | Setup → Loop (propose/implement/measure/decide) → Consolidate | "I want to try many things fast" |
| **Maintenance** | Truth baseline → Scan → Findings → Fix → Verify | "I need to check things are consistent" |

### Naming Conventions

Use generic names — specialize in the skill body, not the name. This keeps the
harness portable across projects.

- `/deploy` not `/deploy-remote` — not every env is remote
- `/debugger` not `/debug-{platform}` — the investigation pattern is universal
- `/spy` not `/{platform}-spy` — interception applies to any runtime

---

## Step 5b: Workflow Enforcement Hooks (CRITICAL — Not Optional for Serious Projects)

Hooks enforce the EDIT → TEST → REVIEW → COMMIT workflow automatically. Without hooks,
the agent relies on written rules which are probabilistic (~80% compliance, ~20% under
competing user instructions). **Hooks are the only deterministic enforcement layer.**

**Principle 10 in action**: Every STOP Gate and critical workflow rule should be backed by
a hook. Written rules explain WHY; hooks enforce WHAT. Classify each rule before deciding
where it goes:

| Rule Type | Enforcement | Example |
|-----------|-------------|---------|
| **Critical** (violation = wasted work) | Hook BLOCKS the action | Commit without test, HW edit without research |
| **Advisory** (violation = suboptimal) | Written rule only | Naming conventions, doc style |

**Hook health is existential**: A broken hook fails silently — everything looks normal
while nothing is enforced. Test hooks at every session start:
```bash
for f in .claude/hooks/workflow/*.cjs; do
  node -c "$f" 2>&1 && echo "OK: $(basename $f)" || echo "BROKEN: $(basename $f)"
done
```

### Claude Code hooks

Claude Code supports three hook events in `.claude/settings.json`:

- **PreToolUse** — fires before the agent uses a tool (Edit, Bash, etc.). Use for gates
  that block actions: research-before-HW-edit, skill-first nudge, review tracking.
- **PostToolUse** — fires after a tool completes. Use for state tracking: edit counts,
  test detection, commit readiness, perf tracking.
- **PostCompact** — fires after context compaction. This is key: after compaction, the
  conversation summary dominates attention and CLAUDE.md directives fade into "familiar
  wallpaper." A PostCompact hook reads CLAUDE.md from disk and re-injects it as fresh
  context, putting standing directives back in a salient position. This creates a natural
  "bloat tax" — every line in CLAUDE.md costs tokens per compaction event, incentivizing
  leanness (~80 lines at init, growing to ~120 as the project matures).

Use **modular gate files** — each gate owns one concern (edit tracking, skill-first,
commit, etc.). A shared `state.cjs` provides read/write/emit helpers. This is cleaner
than a monolithic hook and easier to debug when a gate misfires.

```json
{
  "hooks": {
    "PreToolUse": [
      { "matcher": "Edit|Write", "hooks": [{ "type": "command", "command": "node .claude/hooks/workflow/edit-test-gate.cjs" }] },
      { "matcher": "Bash", "hooks": [{ "type": "command", "command": "node .claude/hooks/workflow/skill-gate.cjs" }] }
    ],
    "PostToolUse": [
      { "matcher": "Edit|Write", "hooks": [{ "type": "command", "command": "node .claude/hooks/workflow/edit-test-gate.cjs" }] },
      { "matcher": "Bash", "hooks": [{ "type": "command", "command": "node .claude/hooks/workflow/commit-gate.cjs" }] }
    ],
    "PostCompact": [
      { "hooks": [{ "type": "command", "command": "node .claude/hooks/workflow/skill-reinject.cjs" }] }
    ]
  }
}
```

### Hook behavior patterns (implement in any framework)

| Trigger | Action | Escalation |
|---------|--------|-----------|
| Source file edited | Track dirty state, count edits | 1-2: gentle → 3-4: firm → 5+: BLOCK further edits |
| **HW/critical file edit** | **Check if domain model was recently Read** | **BLOCK if no research reads (Gate 1)** |
| Test output detected | Mark tested, reset edit count | If both unit+smoke pass: set review_pending |
| **Non-unit test ran (remote)** | **Set `remote_test_pending_audit`** | **Gate 6: requires `/test-audit logs` before commit** |
| **Test code modified** | **Set `test_code_pending_audit`** | **Gate 6: requires `/test-audit review` before commit** |
| Commit attempted | Gate 8: require tests + review + perf + audit | HARD DENY if untested, unreviewed, runtime source changed without perf, or pending audit |
| **Research file read** | **Track domain model/production reads** | **Enables Gate 1 to allow HW edits** |
| Review skill invoked | Clear review_pending | Reset nudge counter |
| Multiple failures | Track failure count | After 2: suggest second opinion |
| **Perf benchmark detected** | **Clear runtime_source_dirty** | **Enables commit for runtime changes** |
| **Test audit invoked** | **Clear `remote_test_pending_audit` / `test_code_pending_audit`** | **Enables commit after Gate 6** |

### For non-Claude-Code environments (Blueprint §13)

| Platform | Hook Mechanism | What It Enforces |
|----------|---------------|-----------------|
| **Git hooks** | `pre-commit` | Block commit without test evidence (check test output file timestamp) |
| **CI/CD** | Pipeline stages | Require test + review stages before merge |
| **Cursor / Windsurf** | `.cursorrules` / system prompt | Directive-based (weaker — no structural enforcement) |
| **Manual** | Discipline + git hooks | Pre-commit hook checks for test evidence file |

### State tracking

The hook maintains state in `.claude/workflow_state.json`:

```json
{
  "dirty": false,
  "edit_count": 0,
  "last_edit": null,
  "last_unit_test": null,
  "last_smoke_test": null,
  "last_review": null,
  "review_pending": false,
  "failure_count": 0,
  "research_reads_count": 0,
  "runtime_source_dirty": false,
  "last_perf_run": null,
  "remote_test_pending_audit": false,
  "remote_test_category": null,
  "test_code_pending_audit": false
}
```

This state allows timestamp-aware staleness detection: edits AFTER tests invalidate
the test signal. Edits AFTER review invalidate the review. `research_reads_count`
resets after each HW file edit, requiring fresh research for each edit cycle.
`runtime_source_dirty` blocks commit until perf is run. `remote_test_pending_audit`
and `test_code_pending_audit` enforce Gate 6 — commit is blocked until `/test-audit`
clears both flags. The commit gate reconciles against staged files so stale audit
state doesn't block unrelated commits. This prevents the "I tested earlier so I can
commit now" loophole.

---

## Step 5c: Agent Definitions

The harness uses multiple agent roles. Each has its own prompt file in `agents/`.

| Agent | File | Purpose | Isolation |
|-------|------|---------|-----------|
| **Reviewer** | `agents/reviewer.md` | External code review (+2) | Isolated sandbox (separate AI agent, CLI tool, or human) |
| **Test Auditor** | `agents/test_auditor.md` | Test quality audit | Subagent with fresh context |
| {Domain Expert} | `agents/{domain}.md` | Domain-specific analysis | As needed |

**Why separate agent files?** Each role needs different context loading, different
review criteria, and different mindset. The reviewer checks code quality; the auditor
checks test quality. Mixing roles in one prompt dilutes both.

**Isolation principle**: The agent that WROTE the code must not be the sole reviewer.
The agent that WROTE the tests must not be the sole auditor. Isolation is achieved via:
- Claude Code: Agent tool (subagent with separate context)
- Other platforms: Separate chat session or API call
- Manual: Different conversation window

---

## Step 6: Initialize Project Content Files

Create starter files with minimal content. These bootstrap the documentation layers.

### Captain's log
```markdown
# Captain's Log

## Session 1 — {date}

Project initialized with dev harness.

Goals:
- [ ] M0: Foundation — build system, test harness, initial structure
```

### Captain's log index (for projects exceeding ~20 sessions)

Long-running projects accumulate thousands of lines of session narrative. Without
an index, the log becomes write-only — valuable history that nobody can find.

**Pattern**: Create `captains_log_index.md` — a mechanical index mapping each session
to its milestone and a one-line summary. This file is the ENTRY POINT for searching
the full log via grep.

```markdown
# Captain's Log — Index

| Session | Date | Milestone | Summary |
|---------|------|-----------|---------|
| S1 | {date} | M0 | Project init, dev harness setup |
```

**Principles:**
- The index is mechanically generated (grep session headers, extract summaries), not manually maintained.
- Keep one-line summaries — the full narrative stays in the log.
- Update the index at milestone close or during `/optimize-harness full`.
- The index enables retrieval: "What happened in S45?" → grep index → read that section of the log.

**When to start**: Don't create at init. Create when the log exceeds ~500 lines
(~15-20 sessions) and searching becomes painful. Premature indexing is overhead
for a file that fits in one read.

### Session state
```markdown
# Session State

## Current Phase
M0: Foundation

## Test Counts
- Unit tests: 0
- Integration tests: 0
- Total: 0

## Milestones
| Milestone | Status | Sessions | Summary |
|-----------|--------|----------|---------|
| M0: Foundation | IN PROGRESS | S1- | Project setup, build, first tests |
```

### Master plan README
```markdown
# Master Plan

## End Goal

{What are you building and why? Value proposition vs alternatives.}

## Project Planning Structure

Work is organized in three levels (see Blueprint §4 and WORKFLOW.md §Project Planning):

```
Master Plan (this file — strategic direction, milestone table)
  └── Milestone (M{N}_{name}/README.md — scoped objective, phases, exit criteria)
        └── Phase (within milestone — dependency-ordered, ~1-3 sessions each)
```

Each milestone has:
- **Why now**: Motivation and what it enables
- **Phases**: In dependency order (analysis → design → implementation → verification)
- **Risk assessment**: Impact × likelihood × mitigation
- **Session estimate**: Per phase with confidence
- **Success criteria**: Measurable, testable

Key principles:
- Measure first, design second, implement last
- Final phase is always verification (tests + docs + review + commit)
- Exit criteria must be testable, not vague
- Replan explicitly — update the plan document, don't drift

## Milestones

| # | Name | Status | Sessions | Description |
|---|------|--------|----------|-------------|
| M0 | Foundation | IN PROGRESS | S1- | Build system, test harness, initial structure |

## Decision Log

| Date | Decision | Rationale |
|------|----------|-----------|
| {date} | Adopted dev harness | Proven workflow for agent-driven development |
```

### Milestone README template

When opening a new milestone, create `master_plan/M{N}_{name}/README.md`:

```markdown
# M{N}: {Name}

## Context
{Current state. Why this milestone now. What it enables.}

## Phase 1: {Name} (Sessions N-M)
**Objective**: {What this phase accomplishes}

### 1a. {First step}
{Concrete actions}

### Verification
- {Testable criterion}

## Phase 2: {Name} (Sessions M-P)
**Objective**: {Depends on Phase 1 output}

## Phase N: Verification + Documentation
1. Full test suite
2. Performance regression check (if source changed)
3. `/sync-docs full`
4. `/review milestone M{N}`
5. Commit

## Risk Assessment
| Risk | Impact | Likelihood | Mitigation |
|------|--------|------------|------------|

## Session Estimate
| Phase | Sessions | Confidence |
|-------|----------|------------|

## Success Criteria
1. {Measurable criterion}

## Critical Files
| File | Phase | Changes |
|------|-------|---------|
```

### Lessons learned
```markdown
# Lessons Learned

Methodology insights discovered during development. Stable patterns get promoted
to CLAUDE.md directives, WORKFLOW.md rules, or skill updates via `/optimize-harness quick`.

This file is the source material for `/optimize-harness quick`. When insights pass
the fact-check and effectiveness test gates, they get promoted to lean rules in
CLAUDE.md/WORKFLOW.md. The full narrative (what happened, why, how it was resolved)
stays here for harness maintenance and retrospectives.

**Status convention**: Each entry should have a Status line:
- `**Status**: Active` — not yet promoted
- `**Status**: Promoted to WORKFLOW.md §X + CLAUDE.md §Y` — rule created

(To be populated as lessons emerge.)
```

### Agentic SE lessons
```markdown
# Agentic Software Engineering — Lessons

Design principles, process patterns, and review methodology for agent-driven development.
Complements `lessons_learned.md` (project-specific) with cross-project transferable insights.

(To be populated as cross-project transferable insights emerge.)
```

### Memory: gotchas
```markdown
# Gotchas — Bug Prevention Patterns

Patterns discovered during development. Check after implementing changes.
Canonical source for "don't do X because Y happened."

Cross-references to deeper docs use "See also:" lines.

(None yet — will be populated as bugs are found and root-caused.)
```

### Memory: hardware (if project has HW/platform interfaces)
```markdown
# Platform Knowledge — {platform}

Validated facts about platform/hardware behavior. Canonical source for platform behavior.
Any agent working on this project should consult this file before touching platform interfaces.

**Fact status convention**:
- `[CONFIRMED]` — validated on real hardware/platform
- `[PROVISIONAL]` — believed true but not yet validated (do NOT propagate to prescriptive docs until confirmed)

Cross-references to deeper docs use "See also:" lines.

(To be populated as platform facts are discovered and validated.)
```

### Architecture doc
```markdown
# {project_name} — Architecture

## 1. Subsystem Map

| Subsystem | Directory | Purpose |
|-----------|-----------|---------|
| {to be populated as subsystems are created} | | |

## 2. Key Metrics

| Metric | Count | Source |
|--------|-------|--------|
| Unit tests | 0 | TEST_PLAN.md |
| Integration tests | 0 | TEST_PLAN.md |

## 3. Build

Build command: `{build_command}`

## 4. Dependencies

{to be populated}
```

### Design decisions
```markdown
# {project_name} — Design Decisions

Naming conventions, structural rationale, and architectural defaults.
Why things are named and organized the way they are.

## Naming Conventions

| Pattern | Convention | Example |
|---------|-----------|---------|
| {to be populated} | | |

## Architectural Defaults

{from CLAUDE.md §Architectural Defaults — project-specific specializations}
```

### Implementation status
```markdown
# Implementation Status

Tracks what is implemented, tested, and validated per subsystem.
`/sync-docs` updates this file from actual test counts.

## Summary

| Subsystem | Status | Tests | Notes |
|-----------|--------|-------|-------|
| (none yet) | | 0 | |

## Not Yet Implemented

{to be populated from domain model / master plan}
```

### MEMORY.md (Tier 0)

Initialize the agent's persistent index. This file is always loaded at conversation
start and holds retrieval cues — not content. Keep it concise (under 200 lines).
Content goes in Tier 1 topic files; this file tells the agent WHERE to look.

**Platform-specific setup:**
- **Claude Code**: MEMORY.md lives in auto-memory (`~/.claude/projects/*/memory/MEMORY.md`).
  Claude Code loads it automatically every conversation. Tier 1 files are also in auto-memory.
- **Cursor / Windsurf**: Put MEMORY.md content in `.cursorrules` or the project-level
  system prompt. Reference Tier 1 files with "Read {memory}/gotchas.md before touching X."
- **Aider**: Use `.aider.conf.yml` to set `read` files that are always loaded.
- **Manual / API**: Paste MEMORY.md as the first message in every session. Or use a
  wrapper script that prepends it automatically.
- **Any platform**: Keep a repo copy at `{memory}/MEMORY.md` so other agents (reviewer,
  auditor) can access it. The auto-memory copy is source of truth; repo copy is synced.

```markdown
# {project_name} — Agent Memory

## Project Identity
{one_line_description}. {language}. M0 in progress.

## Skills & Tools — Use These, Don't Reinvent

| Skill | When | What It Does |
|-------|------|-------------|
| `/resume` | Session start, compaction recovery | Load state, confirm build, set direction |
| `/test-unit` | After code changes | Build + run tests, compare counts |
| `/review recent` | Feature/milestone complete | Mandatory code review (+1 self, +2 external) |
| `/review design <path>` | Design doc written | Content-based review |
| `/sync-docs [mode]` | Docs may be stale | Content propagation (code → docs). Modes: full, sweep, ppt, <layer> |
| `/optimize-harness quick\|full` | Session start / milestone close | Harness self-optimization (quick: integrate feedback, full: structural review) |

**Rule**: If a skill exists for your task, USE IT. Don't manually replicate skill steps.

## Current Status
- **M0 Foundation** — IN PROGRESS
- Test counts: see `session_state.md` for latest.

## When You're About To...

| Task | Load First | Key Gotchas |
|------|-----------|-------------|
| Start a new session | `/resume` | Always. No exceptions. |
| Test anything | `/test-unit` | Never declare "tests pass" without running |
| Close a feature/milestone | `/review` then `/sync-docs full` | Both mandatory |
| Session start / milestone close | `/optimize-harness quick\|full` | Effectiveness test: would adding this rule actually change behavior? |
| Debug a failure | `{memory}/gotchas.md` | Check known patterns first |
| Touch platform/HW interfaces | `{memory}/hardware.md` | Check validated facts first |

## Memory System

**Tier 0** (this file) — always loaded by Claude Code, retrieval cues only.
**Tier 1** (auto-memory files) — loaded on demand, auto-memory is source of truth.
**Tier 2** (project docs) — deep reference, loaded when diving into specific areas.

**Dig deeper principle**: Each tier contains cross-references to the next tier.
Follow "See also:" chains — Tier 1 has the quick answer, Tier 2 has the full spec.

**Ownership**: Auto-memory owns Tier 0 + Tier 1 (source of truth). Repo `{memory}/`
is a synced copy for other agents and backup. After updating Tier 1, sync to repo.
Never edit repo `{memory}/` directly. See `WORKFLOW.md` §Memory Sync Rule.

| Tier 1 File | Contains | When to Load |
|-------------|----------|-------------|
| `{memory}/hardware.md` | Platform validated facts (if applicable) | Platform/HW interface work |
| `{memory}/gotchas.md` | Bug prevention patterns | After any code change |

## Knowledge Lifecycle

Discovery flows through the system in stages:
1. **Discover** — find a fact during a session
2. **Log** — record in `captains_log.md` (episodic: what happened)
3. **Extract** — stable fact → appropriate Tier 1 file (semantic: reusable knowledge)
4. **Cue** — update retrieval table above so future sessions find it

Process/methodology lessons go to `lessons_learned.md` first, then get promoted
to CLAUDE.md directives, skill updates, or gotchas patterns when validated.

## User Preferences
{To be populated as user preferences are discovered.}
```

### Create Auto-Memory Files (Platform-Specific)

After generating the MEMORY.md content above, create the actual files:

**Claude Code**:
```bash
# Auto-memory directory (created automatically by Claude Code, but seed the files):
# Location: ~/.claude/projects/<project-hash>/memory/
# Create MEMORY.md and initial Tier 1 files in auto-memory.
# Claude Code will auto-load MEMORY.md every conversation.

# Also create repo mirror (for other agents — reviewer, auditor):
cp MEMORY.md {memory}/MEMORY.md
touch {memory}/gotchas.md    # Tier 1 — populated as bugs are discovered
# touch {memory}/hardware.md  # Tier 1 — if Q9 indicated complex domain
```

**Cursor / Windsurf**: Copy MEMORY.md content into `.cursorrules` or project system prompt.
Create Tier 1 files in `{memory}/` and add "Read {memory}/gotchas.md before touching X"
directives to `.cursorrules`.

**Aider**: Add MEMORY.md and Tier 1 files to `.aider.conf.yml` under `read:`.

**Manual / API**: Save MEMORY.md and Tier 1 files in `{memory}/`. Prepend MEMORY.md
content to the first message of every conversation (or use a wrapper script).

---

## Step 7: Adapt WORKFLOW.md

WORKFLOW.md is mostly universal but has sections that may need trimming or adaptation.

| Section | Action |
|---------|--------|
| Context Loading | Keep as-is |
| Implementation Cycle | Keep as-is (core workflow, includes PERF-CONFIRM + multi-round review) |
| TEST-RUN | Keep as-is. Adapt test commands if different runner. |
| STRESS, BENCH, PERF | Keep if performance testing exists. Remove if no perf requirements. |
| REVIEW = automatic after TEST-RUN | Keep as-is (fully generic: +1 self, +2 external, multi-round auto-loop) |
| No Errors Left Behind | Keep as-is (universal: fix all warnings) |
| Understand Before Implementing | Keep — adapt domain-specific examples |
| Dead End Heuristic | Keep as-is (universal: 1 retry then stop, trace reference impl) |
| Provisional Conclusions | Keep as-is (universal lesson: don't propagate unvalidated claims) |
| Project Planning | Keep as-is. Detail in `.claude/workflow/planning.md`. |
| Hardware Testing | **Remove** unless project has HW/remote testing. Detail in `.claude/workflow/hw-testing.md`. |
| Perf Investigation | Keep if perf diagnosis needed. Remove otherwise. |
| Knowledge Management | Keep as-is (§Where to Write What uses role names from PROJECT.md) |
| Memory Sync Rule | Adapt path to match new project's `{memory}/` directory |
| Hook Enforcement | Keep as-is. Detail in `.claude/workflow/hooks-detail.md`. |
| Skill Triggers | Adapt — remove project-specific triggers, keep universal ones |

**Milestone closing checklist** — Step 7 adaptation should ensure this sequence exists
in `.claude/workflow/planning.md` §Closing (WORKFLOW.md §Project Planning links there):

1. `/test all` — full test suite
2. `/review milestone M{N}` — mandatory +1/+2 multi-round
3. `/test-perf confirm` — if runtime/performance-critical source changed
4. `/test-audit review + logs` — test quality and execution integrity
5. `/sync-docs full` — document consistency
6. `/optimize-harness full` — harness structural review
7. `/extract-harness full` — update Blueprint + harness-init with new methodology

---

## Step 8: Verify Setup

Run these checks:

1. **Build works**: `{build_command}` succeeds
2. **Skills exist**: Check `.claude/commands/` has all Tier A (resume, review, sync-docs, optimize-harness, extract-harness) + at least test-unit from Tier B
3. **Paths resolve**: Every role in `PROJECT.md` §Project Paths points to an existing file/dir
4. **MEMORY.md loads**: Confirm auto-memory path is correct for the new project (platform-specific — see §Step 6)
5. **Cross-references valid**: CLAUDE.md references WORKFLOW.md sections that exist; skills reference paths that exist
6. **Agents can load context**: Check `agents/reviewer.md` Context Loading paths are valid. If `/test-audit` was created, also check `agents/test_auditor.md`
7. **Hooks work** (if configured): `node -c` syntax check on all gate files; make a test edit, verify hook fires a reminder; attempt a commit, verify gate blocks it
8. **PostCompact works** (if configured): Verify `skill-reinject.cjs` exists and CLAUDE.md is under ~120 lines (PostCompact re-injection budget)
9. **STOP Gates reference valid docs**: Each gate in CLAUDE.md references domain model sections that exist
10. **First session**: Run `/resume` — it should report M0 Foundation, clean state

---

## Principles for Success (Blueprint §1 + lessons learned)

Hard-won lessons that should inform how you set up and use the harness:

### 1. The Domain Model is the Product
The code is an implementation; the domain model is the portable specification. If the
domain model is complete and accurate, the code can be regenerated. Invest in the model
from session 1 — don't treat it as documentation written after the fact.

### 2. Save Obsessively — Compaction Is Coming
Context compaction WILL erase your conversation. The only things that survive are files
and PostCompact re-injection (which re-surfaces CLAUDE.md directives). Captain's log,
session state, and gotchas are your lifeline. If you haven't written it to disk, it
never happened. Every 3-4 tool calls without saving → stop and save now.

### 3. Tests Are the Specification
Tests define correct behavior. Never modify a test to make it pass — if a test fails,
your code is wrong. Read tests BEFORE writing code to understand what's expected.

### 4. Provisional Conclusions Kill Projects
"The platform doesn't support X" — wrong, our usage was wrong (5 sessions wasted).
"The framework has a bug" — wrong, our implementation was missing pieces (4 sessions
wasted). Never propagate a conclusion to prescriptive docs until it's validated. Mark
as `[PROVISIONAL]` and verify before building on it.

### 5. Production Analysis First
Before implementing a new mechanism, trace how the reference codebase does it (3-4 targeted
queries, 2-3 levels deep). This analysis should be step 1 of every milestone, not step 6.
Late production analysis was the single biggest source of wasted sessions.

### 6. The Harness Evolves
`/optimize-harness quick` (at session start) integrates feedback with fact-check and
effectiveness test gates. `/optimize-harness full` (at milestone close) adds structural
review for a lean, effective harness. The effectiveness test: would adding this rule
actually change behavior? Nothing gets deleted — it gets relocated to the right tier.

### 7. Review Everything
+1 (self-review) catches 60% of issues. +2 (external review) catches another 20%.
The remaining 20% are found by integration/HW testing. Skip any layer and bugs compound.

### 8. Design Effective Directives
Rules in operating docs must be **self-contained** — the agent should be able to follow
any directive without reading another file. Include a one-line WHY inline. Historical
evidence (session numbers, root cause narratives) stays in `lessons_learned.md` as source
material for `/optimize-harness quick`, not for the working agent. Skills contain procedures
and classification aids, not history. If a reference is removed and the rule still works,
the reference was unnecessary.

### 9. Update = Rewrite, Not Append
When updating any file — docs, skills, harness configs — read the whole thing first,
then integrate new information into the existing structure. Never tack new sections onto
the end. Appending creates bloat, redundancy, and scattered knowledge. The result should
read as if written fresh with current knowledge, not as original + patches.

### 10. Rules Are Advisory, Hooks Are Law
Written rules (CLAUDE.md, WORKFLOW.md, skills) are **probabilistic** — the agent follows
them ~80% of the time but drops to ~20% when a direct user instruction competes for
attention. Hooks are **deterministic** — they physically block actions regardless of context.
Empirically validated: 6 redundant written rules for "review before commit" all failed
simultaneously when the user said "commit and push." The hook would have caught it.

**Implications for harness design**:
- Critical rules (violation = wasted work, bugs shipped) → **hook-enforce**. Written rule
  is explanation only. Optimization is incomplete without a working hook.
- Advisory rules (violation = suboptimal) → **lean written rule only**. Accept ~80% compliance.
- More rules ≠ more compliance. Each rule dilutes attention for every other rule.
  CLAUDE.md is an attention budget, not an append-only log.
- Hook health is existential: broken hook = zero enforcement, silently. Test at session start.
- Hooks are checkpoints, not walls — even when incorrectly blocking, the agent can explain
  to the user and get conscious override. A written rule that's silently ignored produces
  no conversation at all. The worst case for a hook (user override after discussion) is
  still better than the best case for a written rule (agent happens to notice it).
- When `/optimize-harness` promotes a lesson: ask "does this need a hook?" BEFORE "where
  should I write this?" (Enforcement classification → Content classification).

### 11. The Agent Can't Audit Its Own Work
The agent that wrote the code is blind to its own assumptions. Self-review (+1) catches
~60% of issues. External review (+2) catches another ~20%. Test auditing by a separate
agent catches assertion gaps that the test author would never notice — because the author
assumes their assertions are correct. Isolation is not optional.

### 12. Verify, Don't Trust
After deploying to a target environment, VERIFY the correct build is loaded before
running any test. After fixing a bug, VERIFY the fix works (don't just reason about it).
After updating docs, VERIFY cross-document consistency. Trust no output without verification —
especially when things "should work."

### 13. Test Infrastructure Is Product Infrastructure
TEST_PLAN.md files, log capture, deployment verification scripts, and audit trails are
not overhead — they're the foundation of confidence. A test that runs but doesn't capture
output is a test that can't be audited. A deployment that works but can't be verified is
a deployment that will silently fail.

### 14. The Harness Extracts Itself — Bidirectionally
`/extract-harness` synchronizes methodology between the current harness and the portable
Blueprint + harness-init. The flow is **bidirectional**:
- **Outward**: current harness → improve Blueprint and harness-init (fill gaps)
- **Inward**: harness-init → flag practices from other projects → ASK user → user decides

This file may be imported from another project with different — potentially better —
practices. When `/extract-harness init` finds methodology here that the current project
hasn't adopted, it presents findings for user review. It NEVER auto-promotes inward.
The user has cross-project context the agent lacks.

### 15. Observe Before Theorizing
Never hypothesize about why something fails without first observing it fail. Collect
multi-layer data (application timing, API traces, system state) BEFORE forming theories.
Most wrong conclusions come from theorizing based on code reading alone — runtime
behavior often contradicts what the code appears to do. (Blueprint §5 Anti-Patterns, §8)

### 16. One Idea Per Experiment
During optimization or debugging, isolate exactly one variable per experiment. Mixed
changes make it impossible to attribute results. If an experiment touches two things
and improves performance, you don't know which change helped — or whether they partially
cancel each other. (Blueprint §8: Optimization Loop)

### 17. No Premature Verdicts
Don't declare victory without evidence of success, or failure without evidence of
impossibility. "Tests pass" doesn't mean the feature is correct (what about perf? docs?
cross-refs?). "It didn't work" doesn't mean it's impossible (did you observe why? is
there new data?). Patience with rigor — the cost of premature closure far exceeds the
cost of one more verification step.

### 18. No Circling
After N failures at the same level, the APPROACH is wrong — not the execution. Each
retry must bring genuinely new data or a fundamentally different method. Repeating the
same attempt with minor variations is the most common waste pattern in agent-driven
development. When circling is detected: step back, re-observe, change the level of
abstraction. If 3 code-level fixes failed, the problem is likely architectural. If 3
architectural hypotheses failed, the problem is likely in the domain understanding.

---

## Summary

After completing all steps, the new project has:

```
(repo root)
├── CLAUDE.md                    # Dev directives + STOP gates (adapted)
├── WORKFLOW.md                  # Implementation procedures (adapted)
├── PROJECT.md            # Project facts + path config (new)
├── agents/                      # Agent role definitions
│   ├── reviewer.md              # Code reviewer (+2 external review)
│   └── test_auditor.md          # Test quality auditor (subagent isolation)
├── .claude/
│   ├── harness-init.md          # This file (reference)
│   ├── gates/                   # STOP Gate detail procedures (loaded on demand)
│   │   ├── hw-research.md       # Gates 1-2: research-first for complex domain
│   │   ├── proactive-review.md  # Gate 5: review before unfamiliar territory
│   │   ├── test-audit.md        # Gate 6: audit after non-unit tests
│   │   ├── integration.md       # Gate 7: new external library
│   │   └── commit.md            # Gate 8: pre-commit checklist
│   ├── workflow/                # Workflow detail files (loaded on demand)
│   │   ├── planning.md          # Milestone lifecycle, closing checklist
│   │   ├── hw-testing.md        # HW/remote testing rules (if applicable)
│   │   └── hooks-detail.md      # Hook behavior documentation
│   ├── hooks/workflow/          # Workflow enforcement (modular gates)
│   │   ├── state.cjs            # Shared state read/write/emit helpers
│   │   ├── edit-test-gate.cjs   # EDIT→TEST tracking
│   │   ├── skill-gate.cjs       # Skill-first nudge for remote commands
│   │   ├── commit-gate.cjs      # Pre-commit checklist enforcement
│   │   ├── review-gate.cjs      # Review tracking
│   │   ├── research-gate.cjs    # Gate 1: research-before-HW-edit
│   │   ├── audit-gate.cjs       # Gate 6: test audit tracking
│   │   ├── perf-gate.cjs        # Perf tracking
│   │   └── skill-reinject.cjs   # PostCompact: re-inject CLAUDE.md
│   └── commands/                # Skills
│       ├── resume.md            # [Tier A] Session continuity
│       ├── review.md            # [Tier A] External code review (+1 self, +2 external)
│       ├── sync-docs.md         # [Tier A] Document consistency check
│       ├── optimize-harness.md  # [Tier A] Harness self-optimization (quick/full)
│       ├── extract-harness.md   # [Tier A] Export Blueprint + regenerate harness-init
│       ├── test.md              # [Tier B] Test router (if multi-category)
│       ├── test-unit.md         # [Tier B] Build + test (project-specific)
│       ├── test-audit.md        # [Tier B] Test quality audit (subagent isolation)
│       ├── deploy.md            # [Tier B] Deploy to target env (if needed)
│       ├── debugger.md          # [Tier B] Research-first investigation (if needed)
│       ├── perf-diagnose.md     # [Tier B] Perf root-cause analysis (if needed)
│       ├── perf-tune.md         # [Tier B] Autoresearch optimization (if needed)
│       └── {on-demand}.md       # [Tier C] Created as project evolves
├── {dev_notes}/                 # Narrative layer (new)
│   ├── captains_log.md          # Session narrative
│   ├── session_state.md         # Milestone tracking
│   ├── lessons_learned.md       # Methodology lessons
│   ├── agentic_se_lessons.md    # Cross-project SE principles
│   ├── gate_evidence/           # STOP Gate evidence files
│   └── master_plan/             # Milestones + decision log
│       └── M{N}_.../code_review/  # Codex review results (co-located)
├── {domain_model}/              # Specification layer (new, empty)
├── {memory}/                    # Knowledge layer (new, starter)
│   ├── MEMORY.md                # Tier 0 retrieval cues (repo copy)
│   ├── hardware.md              # Platform facts (Tier 1, if applicable)
│   └── gotchas.md               # Bug patterns (Tier 1)
├── {production_analysis}/       # Knowledge layer (if reference codebase exists)
├── {review}/                    # Communication layer (if stakeholder reviews)
│   ├── milestones/              # Historical retrospectives
│   ├── features/                # Feature-specific reviews
│   └── generators/              # PPT update scripts
├── test/                        # Test infrastructure
│   ├── unit_test/TEST_PLAN.md   # Test plan per category
│   ├── integration_test/        # Remote tests (if applicable)
│   │   ├── TEST_PLAN.md
│   │   ├── scripts/             # Remote SSH, verify_deploy.sh
│   │   └── tools/               # Diagnostic tools (shims, banner_check)
│   ├── system_test/TEST_PLAN.md # End-to-end tests
│   └── perf/TEST_PLAN.md        # Performance benchmarks
└── {implementation}/            # Implementation layer (existing)
    ├── ARCHITECTURE.md          # Code structure + metrics (new)
    ├── DESIGN_DECISIONS.md      # Naming/structural rationale (new)
    └── design/                  # Per-feature design docs (new)
```

### Skill Inventory at Init

| Tier | Count | Skills |
|------|-------|--------|
| A (universal) | 5 | resume, review, sync-docs, optimize-harness, extract-harness |
| B (from template) | 1-7 | test-unit (always), + deploy/debugger/perf-diagnose/perf-tune/test-audit/test as needed |
| C (on-demand) | 0 | Created when a manual workflow is repeated 3+ times |

Expect to grow from ~5 skills at init to 10-20 over time. Tier C skills emerge
organically — each created when a manual workflow becomes repetitive enough to
justify codification (rule of thumb: 3rd time doing the same steps).

### Infrastructure at Init

| Component | Files | Purpose |
|-----------|-------|---------|
| **Skills** | `.claude/commands/*.md` | Executable workflow knowledge |
| **Gates** | `.claude/gates/*.md` | STOP Gate detail procedures (loaded on demand) |
| **Workflow detail** | `.claude/workflow/*.md` | Planning, HW testing, hook docs (loaded on demand) |
| **Agents** | `agents/reviewer.md`, `agents/test_auditor.md` | Role definitions for isolated review |
| **Hooks** | `.claude/hooks/workflow/*-gate.cjs` + `skill-reinject.cjs` | Modular workflow enforcement + PostCompact re-injection |
| **Memory** | MEMORY.md (Tier 0) + `{memory}/*.md` (Tier 1) | Persistent knowledge across sessions |
| **Test plans** | `test/*/TEST_PLAN.md` | Test inventory per category (skills reference, don't own) |
| **Verification** | `scripts/verify_deploy.sh` | Deployment identity gate (if remote tests) |

### What You Get

The completed harness gives you:

1. **No knowledge loss** — context compaction can't erase what's in files; PostCompact re-injects CLAUDE.md directives
2. **No process drift** — modular gate hooks enforce test → review → commit
3. **No blind spots** — test audit catches weak assertions the author misses
4. **No guess-iterate** — STOP gates force research before complex domain fixes
5. **No stale docs** — `/sync-docs` propagates code changes to all document layers
6. **No dead knowledge** — `/optimize-harness quick|full` promotes validated insights to operating rules
7. **Transferable methodology** — `/extract-harness` exports Blueprint; harness-init bootstraps from it
8. **Self-regenerating** — the harness can extract and rebuild itself for new projects

The harness is ready. Start working with `/resume`.
