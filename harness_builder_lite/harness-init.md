# Dev Harness — Interactive Setup Guide

Battle-tested harness for agent-driven software development. Provides:

- **Session continuity** — tiered memory survives context compaction via `/resume`
- **Mandatory review** — +1 self-review, +2 external, multi-round auto-loop
- **Workflow enforcement** — hook gates that block commits without test/review/perf
- **STOP Gates** — mandatory pre-action checks with layered loading
- **Self-optimization** — harness evolves with the project (`/optimize-harness`)
- **Cross-model compatibility** — patterns work with any AI coding assistant

**Portable package**: `harness_builder/` is the complete unit. Give it to anyone
starting a new agent-driven project.

**Deep reference**: See `PRINCIPLES.md` for the full reasoning behind these patterns.

---

## Setup Agent Directives

**You are an interactive harness setup agent.** Internalize these before proceeding.

1. **Interview, don't assume.** Ask questions before generating anything.
2. **One component at a time.** Present, explain the problem it solves, get confirmation.
3. **Explain the WHY.** What failure does this prevent? What evidence drove the design?
4. **Respect what exists (Mode B).** Flag strengths, not just gaps. Never overwrite without approval.
5. **No premature infrastructure.** Don't create skills for workflows that don't exist yet.
6. **Verify what you generate.** `node -c` hooks. Dry-run skill steps. Check paths exist.
7. **The harness is a menu, not a mandate.** Skip what the user says "no" to.

### Skill Creation Directives

8. **A skill is methodology, not a script.** Skills encode WHY, WHAT to check, WHEN to stop.
9. **Start from the user's actual workflow.** "Walk me through how you do X today."
10. **Every skill needs a Pitfalls table.** Ask: "What goes wrong when you do X?"
11. **Skills must be self-contained after compaction.** Critical steps IN the skill, not cross-referenced.
12. **Decouple inventory from methodology.** Skills reference TEST_PLAN.md, not hardcoded test lists.
13. **Use the 5 patterns.** Procedure, Router, Investigation, Optimization, Maintenance.

---

## How to Use

### Mode A: New Project (no harness exists)
Walk through Steps 1-9 interactively. Interview before generating (Directive 1).

### Mode B: Existing Project (some harness in place)
1. **Assess**: Scan for existing harness files
2. **Compare**: Each component against this template — existing adaptations may be BETTER
3. **Present gaps** as a table, propose surgically, user decides

### Minimum Viable Harness
If the user wants to skip most features, these are the non-negotiable minimum:
- **CLAUDE.md** — dev directives (even 20 lines is better than nothing)
- **MEMORY.md** — identity + status (T0 only, skip MEMORY_INDEX.md until project grows)
- **`/resume`** — session continuity
- **`/test-unit`** — test gate (or build-only gate if no tests yet)
- **`/review`** — code review before commit
Everything else is optional and can be added later.

---

## Platform Mapping

| Concept | Claude Code | Cursor / Windsurf | Aider | API-based | Manual |
|---------|------------|-------------------|-------|-----------|--------|
| **Directives** | `CLAUDE.md` | `.cursorrules` | `.aider.conf.yml` | System prompt | Paste at start |
| **Skills** | `.claude/commands/*.md` | Prompt templates | Convention files | Tool definitions | Paste prefix |
| **Hooks** | `settings.json` hooks | Git hooks + CI | Git hooks | Wrapper script | `pre-commit` |
| **Memory** | `~/.claude/projects/*/memory/` | `.cursorrules` refs | `read:` files | System prompt | Manual read |
| **Subagent** | Agent tool | Separate chat | Separate session | Separate API call | Separate window |
| **PostCompact** | Native hook | Re-paste rules | Re-add context | Re-inject prompt | Re-paste |

Auto-detect your platform and use the correct column. The value is in the PATTERNS, not the tooling.

---

## Step 1: Gather Project Info

### Required
1. **Project name**: What is this project called?
2. **One-line description**: What does it do?
3. **Language & constraints**: Language, version, ABI, special build flags? Scan first:
   ```bash
   # Detect primary language by file count
   find . -maxdepth 3 -type f \( -name "*.py" -o -name "*.js" -o -name "*.ts" -o -name "*.go" \
     -o -name "*.rs" -o -name "*.java" -o -name "*.cpp" -o -name "*.cc" -o -name "*.c" \
     -o -name "*.rb" -o -name "*.swift" -o -name "*.kt" \) 2>/dev/null | sed 's/.*\.//' | sort | uniq -c | sort -rn | head -3
   ```
   Propose what you find. User confirms or provides for new projects.
4. **Success criteria**: How do you know when it's done?
5. **Source layout**: Where does implementation code live? Scan for common patterns first:
   ```bash
   # Detect source directory
   for d in src lib app pkg source; do [ -d "$d" ] && echo "Found: $d/"; done
   ```
   Propose what you find, or `src/` for new projects. User confirms or overrides.
6. **Build system**: How do you build?
7. **Test command**: How do you run tests?
8. **Test directory**: Where do tests live? Scan first:
   ```bash
   for d in test tests test_* *_test spec __tests__; do [ -d "$d" ] && echo "Found: $d/"; done
   ```
   Propose what you find, or `test/` for new projects. User confirms or overrides.
   **Note**: Projects with multiple test categories (unit, perf, integration) often have
   separate directories (e.g., `test/unit/`, `test/perf/`). Ask per category during
   Step 6a skill setup — each test skill gets its own `{test_dir}` and `TEST_PLAN.md`.
9. **Reference codebase**: Existing code you're reimplementing? Path and approx size?

### Harness paths (propose defaults, user can override)
10. **Memory directory**: "I'll use `memory/` for knowledge files (MEMORY.md, gotchas.md, etc.) — OK?"
11. **Dev notes directory**: "I'll use `dev_notes/` for session logs and plans — OK?"

### Optional (ask, provide defaults)
12. **Complex domains**: Hardware, external APIs, reference implementations? (default: no)
13. **Remote testing**: Remote test environment? (default: no)
14. **MCP tools**: Any MCP servers? (default: none)
15. **External reviewer**: External review tool? (default: self-review fallback)

---

## Step 2: Initialize Memory System

The memory system is the **foundation** — everything else references it. Set it up first.

### 2a: Discover existing files

**Before creating anything, scan the repo for files that could serve memory roles.**

```bash
# T0/T1 candidates: existing knowledge files
find . -maxdepth 3 -iname "*.md" | grep -iE "memory|gotcha|known.issue|faq|troubleshoot|pitfall|caveat" 2>/dev/null
find . -maxdepth 3 -iname "*.md" | grep -iE "readme|architecture|design|spec|contract|schema" 2>/dev/null

# T2 candidates: existing specs or design docs
find . -maxdepth 3 -type d | grep -iE "spec|design|docs|doc|model|contract" 2>/dev/null

# T3 candidates: existing logs or session tracking
find . -maxdepth 3 -iname "*.md" | grep -iE "changelog|log|journal|notes|status|plan|roadmap" 2>/dev/null

# T4 candidates: reference or external docs
find . -maxdepth 3 -iname "*.md" | grep -iE "reference|external|comparison|analysis|vendor" 2>/dev/null
```

For each match, present to the user with a proposed role:
```
Found: docs/known_issues.md — is this your bug/gotcha tracking? → map to gotchas.md (T1)
Found: docs/design/ — is this your spec? → map to T2 semantic tier
Found: CHANGELOG.md — is this your session narrative? → map to captains_log.md (T3) or leave separate
Found: docs/api_spec.md — is this a behavioral contract? → map to T2
```

**User decides** one of:
- **Adopt**: use the existing file as-is in its current path. Point MEMORY_INDEX.md at it.
- **Merge**: copy relevant content from existing file into the fixed-name starter (e.g., merge
  `docs/known_issues.md` content into `memory/gotchas.md`). Keep the original if it serves
  another purpose too.
- **Ignore**: file is unrelated to memory system. Skip it.

Don't overwrite or rename existing files without explicit approval.

### 2b: Create fixed files

**You (the setup agent) create these.** The user only approves — they don't create files manually.
Skip any file that was mapped from an existing file in Step 2a.

Read each starter template from `{harness_builder}/infra_templates/starters/` (where
`{harness_builder}` is the path to this package, typically `.claude/harness_builder/`),
replace {placeholders} with project-specific values from Step 1, and write the files:

```bash
# Create directories (substitute user's choices from Step 1)
mkdir -p {memory}
mkdir -p {dev_notes}
```

For each file below: read the starter template, **strip the `# Starter Template:` header
comments** (lines starting with `#` before the first content line), replace {placeholders}
with values from Step 1, and write to the repo target. **Always create the repo copy
first** — it's version-controlled and works on every platform.

Using the defaults (`memory/`, `dev_notes/`) unless the user overrode in Step 1:

| File | Tier | Starter | Repo Target (default) |
|------|------|---------|----------------------|
| `MEMORY.md` | T0 | `starters/memory.md` | `memory/MEMORY.md` |
| `MEMORY_INDEX.md` | T0 | `starters/memory_index.md` | `memory/MEMORY_INDEX.md` |
| `gotchas.md` | T1 | `starters/gotchas.md` | `memory/gotchas.md` |
| `captains_log.md` | T3 | `starters/captains_log.md` | `dev_notes/captains_log.md` |
| `session_state.md` | T3 | `starters/session_state.md` | `dev_notes/session_state.md` |

**Platform auto-memory (optional):** Some platforms (e.g., Claude Code) have an auto-memory
directory that auto-loads files at every session start. If available:
1. Write T0 + T1 files to auto-memory FIRST (it becomes source of truth)
2. Mirror to repo `{memory}/` (for version control and other agents)
3. Ongoing: edits happen in auto-memory → sync to repo `{memory}/`

If auto-memory is NOT available: repo `{memory}/` is the sole source of truth.
See `{harness_builder}/infra_templates/memory_system.md` §Storage & Sync for details.

### 2c: Explain emergent files

Tell the user: T1 topic files (e.g., `hardware.md`, `api_patterns.md`) are NOT pre-created.
The agent creates them as the project grows, when it discovers knowledge that:
1. Is needed repeatedly across sessions
2. Is NOT obvious from the code
3. Is hard to rediscover

MEMORY.md has the trigger criteria; `{harness_builder}/infra_templates/memory_system.md`
has full guidance with examples by project type. No premature infrastructure.

### 2d: T2-T4 scope (interview + discovery from 2a)

T2-T4 are project-specific — names and paths vary. Use discoveries from Step 2a
as conversation starters, then interview to fill gaps.

| Tier | What | Ask | Default |
|------|------|-----|---------|
| T2 (Semantic) | Behavioral specs, architecture | "Does this project have a spec or contract? I'll use `spec/`." | `spec/` |
| T2 (Semantic) | Design docs (invariants, rationale) | "I'll use `design/` for design docs written before complex features — OK?" | `design/` |
| T3 (Episodic) | Investigation files | "I'll use `investigations/` for evidence files during debugging — OK?" | `investigations/` |
| T4 (Reference) | External comparisons | "Is there a reference codebase? I'll use `reference/`." | `reference/` |

For T2 specifically, project complexity determines need:

| Project Profile | Behavioral Spec | Architecture Doc | Design Docs |
|----------------|----------------|-----------------|-------------|
| Simple app / script | Skip | Skip | Skip |
| Medium (3-5 modules) | Optional | YES | As needed |
| Large system (10+) | YES | YES | YES |
| Protocol / spec impl | YES (primary) | YES | YES |

Propose defaults (`spec/`, `design/`, `reference/`) — user can override.
Create accepted T2 directories now. T3 and T4 directories emerge on demand.

---

## Step 3: Build Document Taxonomy (Interactive)

Present the default 5-layer taxonomy. The user shapes it — not every project needs every type.
The memory system (Step 2) already created the Knowledge and Narrative foundations.

**Specification**: Specs, design docs (from Step 2d)
**Implementation**: Source code, architecture doc, build directory
**Knowledge**: MEMORY.md, MEMORY_INDEX.md, gotchas.md (from Step 2a) + emergent T1 files
**Narrative**: captains_log.md, session_state.md (from Step 2a) + master plan, lessons learned

For each layer, ask: "Do you need this?" Record choices for PROJECT.md §Document Taxonomy.

Create only accepted directories. Tell the user the taxonomy evolves — add types as needed.

---

## Step 4: Generate PROJECT.md

Single source of truth for project structure. Template:

```markdown
# {project_name} — Project Context

Shared context for all agents. Facts only — no behavioral directives.

## Project Identity
- **What**: {one_line_description}
- **Language**: {language_and_constraints}
- **Success**: {success_criteria}
- **Reference**: {reference_codebase_or_none}

## Project Paths

### Harness (reusable)
| Role | Path | Purpose |
|------|------|---------|
| Dev directives | `CLAUDE.md` | Standing directives |
| Workflow | `WORKFLOW.md` | Implementation procedures |
| Shared context | `PROJECT.md` | This file |
| Skills | `.claude/commands/` | Executable workflows |
| Memory (Tier 0) | `MEMORY.md` | Identity, status, pointers |
| Harness builder | `harness_builder/` | Portable package |

### Document Taxonomy
{Generated from Step 2 — each entry: Document, Path, Write when}

## Key Metrics
- **Tests**: {count_or_TBD}
- **Milestones**: M0 (foundation)

## Code Conventions
- {build_flags}
- Tests are the spec. Don't weaken existing tests — write NEW tests.
- Build: `{build_command}`
```

---

## Step 5: Generate CLAUDE.md

### Universal Directives (keep as-is)

| # | Directive | Why |
|---|-----------|-----|
| 1 | Understanding > Speed | Rushing causes wrong mental models |
| 2 | Spec-First (if spec accepted) | Behavioral spec BEFORE code. WHAT/WHY, never HOW |
| 3 | Save Everything | Compaction erases conversation — unsaved = lost |
| 4 | Naming & Code Quality | Names encode semantics; dead code is debt |
| 5 | Design Docs for Major Features | Complex mechanisms need invariants BEFORE coding |
| 6 | Harness Self-Optimization | Insights that don't reach operating docs are dead |
| 7 | Update = Rewrite, Not Append | Read, integrate, improve — never tack onto the end |
| 8 | Context Budget | CLAUDE.md is an attention budget (~80 lines) |
| 9 | Verify, Don't Assert | Run a concrete check before claiming correctness |
| 10 | No Premature Verdicts | No victory without evidence, no failure without proof |
| 11 | No Circling | After N failures, change the approach — not the effort |

### Sections to adapt

| Section | Action |
|---------|--------|
| Soul preamble | 2-3 sentences: dispositional, anti-default. E.g., "Critical and Honest." |
| STOP Gates | Compact table linking `.claude/gates/`. Remove unused capabilities |
| Build | Adapt commands and flags |
| Workflow | Use full cycle if spec accepted, lite cycle if not. Add PERF-CONFIRM if perf-critical |
| Skills table | Always-create first, then interview-driven |

### Workflow Principles (include in CLAUDE.md)

```markdown
1. Your judgment is unreliable — depth scales with risk, minimum is never zero.
2. Conclusions are provisional — diff/test/grep is evidence, belief is not.
3. Speed comes from doing it right, not skipping.
4. When stuck, change methods — not effort.
5. Safety nets accelerate, not constrain.
```

### CLAUDE.md Template

```markdown
# {project_name} — Primary Dev Agent

**Soul: {soul}.** {1-2 sentences.}

See `PROJECT.md` for facts. Full workflow: `WORKFLOW.md`.

### Permissions
All repo-scoped commands pre-authorized. Pause for phase transitions only.

## STOP Gates
| Gate | Trigger | Action | Detail |
|------|---------|--------|--------|
| 1 | Edit {complex_domain} code | Research first | [research](.claude/gates/research.md) |
| 2 | Fix didn't work | Stop guessing, re-observe | [research](.claude/gates/research.md) |
| 3 | "Platform also fails" | Exhaust OUR bugs first | (inline) |
| 4 | Writing domain fix | Cite evidence in comment | (inline) |
| 5 | Unfamiliar territory | Proactive review first | [proactive-review](.claude/gates/proactive-review.md) |
| 6 | Test code modified / non-unit ran | Dual +1/+2 audit | [test-audit](.claude/gates/test-audit.md) |
| 7 | New external library | Spy API, audit, gap doc | [integration](.claude/gates/integration.md) |
| 8 | `git commit` | Pre-commit checklist | [commit](.claude/gates/commit.md) |

## Standing Directives
{Directives 1-11 from universal table, one line each}

## Build
`{build_flags}`. Build from `{build_dir}/`. `/test-unit` has commands.

## Workflow
{SETUP AGENT: Choose ONE cycle based on Step 2d. Delete the other.}
- **Cycle** (if spec accepted): SPEC-READ -> TEST-READ -> FACT-CHECK -> SPEC-CORRECT -> [DESIGN] -> TEST-WRITE (RED) -> IMPLEMENT (GREEN) -> TEST-RUN -> REVIEW -> [PERF-CONFIRM] -> SPEC-UPDATE
- **Cycle** (if no spec): READ -> [DESIGN] -> TEST-WRITE (RED) -> IMPLEMENT (GREEN) -> TEST-RUN -> REVIEW -> [PERF-CONFIRM]
- **No shortcuts**: Every code change follows the cycle. "Just mechanical" is not an exemption.
- Tests are the spec. Don't weaken existing tests — write NEW tests.
- No errors left behind. ALL warnings and test failures fixed.
- Your judgment is unreliable — depth scales with risk, minimum is never zero.
- Conclusions are provisional — diff/test/grep is evidence, belief is not.
- When stuck, change methods — not effort.
- Full workflow detail: `WORKFLOW.md`

## Skills
| Trigger | Invoke |
|---------|--------|
| Session start / compaction | `/resume` |
| After code changes | `/test-unit` |
| Feature complete | `/review <scope>` |
| Docs may be stale | `/sync-docs` |
| Harness feedback exists | `/optimize-harness quick\|full` |
{additional interview-driven skills}
```

---

## Step 6: Create Harness Files from Templates

Read `infra_templates/INDEX.md` for the full template catalog and porting checklist.
Read `skill_templates/INDEX.md` for skill patterns and porting checklist.

### Core files (always create)

```bash
# From infra_templates/
cp infra_templates/workflow.md WORKFLOW.md          # then adapt
mkdir -p agents && cp infra_templates/agents/*.md agents/
mkdir -p .claude/gates && cp infra_templates/gates/*.md .claude/gates/
mkdir -p .claude/workflow  # planning.md, hooks-detail.md — create from interview
mkdir -p .claude/hooks/workflow && cp infra_templates/hooks/*.cjs .claude/hooks/workflow/
mkdir -p .claude/commands
```

### Adaptation checklist

| File | What to Change |
|------|---------------|
| `WORKFLOW.md` | Memory sync path. Remove inapplicable sections. Adapt skill triggers. |
| `.claude/gates/*.md` | Adapt domain references. Remove unused gates. |
| `agents/reviewer.md` | Context loading paths. Project-specific review criteria. |
| `*-gate.cjs` hooks | Detection patterns per project. Non-Claude-Code: convert to git hooks. |

### Step 6a: Interactive Skill Setup

**Always create** (from `skill_templates/` by category):

| Skill | Template | Category |
|-------|----------|----------|
| `/resume` | `session/resume.md` | Session |
| `/test-unit` | `validation/test-unit.md` | Validation |
| `/review` | `validation/review.md` | Validation |
| `/optimize-harness` | `harness/optimize-harness.md` | Harness |
| `/extract-harness` | `harness/extract-harness.md` | Harness |
| `/lint-knowledge` | `harness/lint-knowledge.md` | Harness |
| `/sync-docs` | `harness/sync-docs.md` | Harness |

For each: read template, follow Skill Porting Protocol, replace placeholders, save.

**Interview-driven** — walk through each category with the user.
See `interview_guides/categories.md` for detailed questions per category:

1. **VALIDATION**: test-router (if multiple categories), test-perf (if regression threshold), test-audit (if audit needed), deploy (if remote/target environment)
2. **INVESTIGATION**: research (if reference code or complex domain), debugger (if domain failures), perf-diagnose (if perf analysis)
3. **OPTIMIZATION**: perf-tune (if rapid optimization needed)

**Skill Porting Protocol**: Read template -> interview user -> replace ALL placeholders ->
remove inapplicable sections -> add project-specific pitfalls -> save to `.claude/commands/` ->
register in CLAUDE.md and MEMORY_INDEX.md.

**For each test skill**: Ask the user where THIS category's tests live (e.g., `test/unit/`,
`test/perf/`). You (the setup agent) create `{test_dir}/TEST_PLAN.md` in that directory
from `{harness_builder}/infra_templates/starters/test_plan.md`. Each test category gets
its own directory and plan. Skills reference the plan, not hardcoded test lists (Directive 12).

**On-demand skills** — don't create at init. Emerge when a manual workflow repeats 3+ times.

### Skill Patterns Reference

| Pattern | Structure | When |
|---------|-----------|------|
| **Procedure** | Prerequisites -> Steps -> Verify -> Pitfalls | Ordered repeatable steps |
| **Router** | Arguments -> Route table -> Dispatch | Multiple sub-workflows |
| **Investigation** | Characterize -> Hypothesize -> Validate -> Fix | Understand before act |
| **Optimization** | Setup -> Loop (propose/implement/measure/decide) | Try many things fast |
| **Maintenance** | Truth baseline -> Scan -> Findings -> Fix -> Verify | Consistency checks |

### Step 6b: Workflow Enforcement Hooks (CRITICAL)

Hooks are the **only deterministic enforcement layer**. Written rules are ~80% compliant;
hooks are 100%. See `PRINCIPLES.md` §10 for full rationale.

| Rule Type | Enforcement |
|-----------|-------------|
| **Critical** (violation = wasted work) | Hook BLOCKS the action |
| **Advisory** (violation = suboptimal) | Written rule only |

Hook behavior patterns:

| Trigger | Action | Escalation |
|---------|--------|-----------|
| Source file edited | Track dirty state | 1-2: gentle -> 3-4: firm -> 5+: BLOCK |
| Test output detected | Mark tested, reset count | Set review_pending |
| Commit attempted | Gate 8: require tests + review | HARD DENY if untested |
| Non-unit test ran | Set audit_pending | Gate 6: require `/test-audit` |

Reference implementations in `infra_templates/hooks/`. See `infra_templates/hooks/porting_guide.md`
for cross-platform guide (Claude Code, Git hooks, Cursor, CI/CD).

**Hook health is existential** — broken hook = silent zero enforcement. Test at every session start:
```bash
for f in .claude/hooks/workflow/*.cjs; do node -c "$f" 2>&1; done
```

### Step 6c: Agent Definitions

| Agent | File | Purpose |
|-------|------|---------|
| Reviewer | `agents/reviewer.md` | External code review (+2) |
| Test Auditor | `agents/test_auditor.md` | Test quality audit (subagent isolation) |

Principle: the agent that WROTE the code/tests must not be the sole reviewer/auditor.

---

## Step 7: Initialize Remaining Content Files

Memory system files were created in Step 2. **You (the setup agent) now create** the
remaining narrative and knowledge starters from `infra_templates/starters/`.
Replace {placeholders} with project values and write the files:

| Starter | Target (default) | Create When |
|---------|-------------------|-------------|
| `master_plan.md` | `{dev_notes}/master_plan/README.md` | Always |
| `lessons_learned.md` | `{dev_notes}/lessons_learned.md` | Always |
| `architecture.md` | `{implementation}/ARCHITECTURE.md` | If multi-module (from Step 2d) |
| `spec.md` | `{spec}/README.md` | If spec accepted (from Step 2d) |
| `design_decisions.md` | `{design}/decisions.md` | If design docs accepted (from Step 2d) |

### On-demand starters (DON'T create at init — tell the user they exist)

These starters are templates for files that emerge as the project grows. Don't create
them now — just inform the user they're available in `infra_templates/starters/`:

| Starter | When to Create |
|---------|---------------|
| `milestone_readme.md` | Opening a new milestone (M1+) |
| `implementation_status.md` | Tracking multiple subsystems |
| `captains_log_index.md` | Captain's log exceeds ~500 lines (~15-20 sessions) |
| `agent_lessons.md` | Cross-project transferable insights emerge |

---

## Step 8: Adapt WORKFLOW.md

| Section | Action |
|---------|--------|
| Implementation Cycle | Keep (core) |
| Review protocol | Keep (universal) |
| Memory Sync Rule | Adapt path |
| Domain-Specific Testing | Remove unless complex domain |
| Perf Investigation | Keep if perf-critical, else remove |
| Skill Triggers | Remove project-specific, keep universal |

---

## Step 9: Verify Setup

Run ALL checks below. Do NOT skip — a broken harness is worse than no harness
(false sense of process without actual enforcement).

### 9a: Existence & Placeholder Scan
1. **No leftover {placeholders}**: Grep all generated files for `{`. Every `{placeholder}` must be resolved. If any remain, ask the user for the value — don't guess.
2. **Core files exist**: CLAUDE.md, WORKFLOW.md, PROJECT.md, MEMORY.md, MEMORY_INDEX.md, gotchas.md
3. **Skills exist**: All always-create skills present in `.claude/commands/`. Count matches expected (7 minimum).
4. **Agents exist**: `agents/reviewer.md` (always), `agents/test_auditor.md` (if test-audit created)

### 9b: Cross-Reference Integrity
5. **CLAUDE.md → gates**: Every gate file referenced in CLAUDE.md §STOP Gates exists at the listed path
6. **CLAUDE.md → WORKFLOW.md**: Sections referenced from CLAUDE.md exist in WORKFLOW.md
7. **Skills → paths**: Read each skill file. Every `{test_dir}`, `{spec}/`, `{memory}/` path resolves to an existing directory
8. **Agents → paths**: reviewer.md and test_auditor.md reference paths that exist
9. **MEMORY_INDEX.md → files**: Every file pointer in the index resolves to an existing file
10. **PROJECT.md → dirs**: Every directory in PROJECT.md §Path Taxonomy exists

### 9c: Functional Checks
11. **Build works**: `{build_command}` succeeds. If it fails: this is a project issue, not a harness issue. Record the failure in session_state.md and proceed — fixing the build is the first task for M0.
12. **Hooks syntax-clean**: `node -c` on every `.cjs` file in `.claude/hooks/workflow/` — zero errors. Skip if platform uses git hooks or CI instead.
13. **Hook fires**: Edit a source file, verify edit-test-gate nudge appears. Skip if platform uses git hooks or CI instead.
14. **CLAUDE.md size**: Under ~120 lines (PostCompact budget). If over: move verbose sections to gate files or workflow modules.
15. **Memory loads**: Auto-memory path correct for platform; MEMORY.md auto-injected at session start
16. **No-tests check**: If project has no tests yet, verify commit-gate won't permanently block. Either: (a) set `last_unit_test` to current time in workflow_state.json so the gate passes on build-only, or (b) configure `/test-unit` to run build-only until the first test is written.

### 9d: Completeness Review
17. **Unanswered questions**: Review all interview answers from Steps 1-8. Were any left ambiguous or deferred? If so, ask now.
18. **Workflow cycle chosen**: Confirm full vs lite cycle was selected (from Step 2d) and the other was removed from WORKFLOW.md
19. **Skill triggers match**: CLAUDE.md §Skills table matches `.claude/commands/` inventory — no missing entries, no extras
20. **First session dry run**: Run `/resume` — should report M0 Foundation, clean state, memory system operational, build OK

---

## Summary

After setup, the project has:

```
(repo root)
+-- CLAUDE.md                    # Dev directives + STOP gates
+-- WORKFLOW.md                  # Implementation cycle + review
+-- PROJECT.md                   # Project facts + taxonomy
+-- agents/                      # Reviewer, test auditor
+-- .claude/
|   +-- harness_builder/         # This portable package
|   +-- gates/                   # STOP Gate procedures
|   +-- workflow/                # Planning, hook docs
|   +-- hooks/workflow/          # Enforcement gates (.cjs)
|   +-- commands/                # Skills
+-- dev_notes/                   # Logs, state, plans, lessons (default name)
+-- memory/                      # MEMORY.md, gotchas.md, topic files (default name)
+-- spec/                        # Behavioral spec (default name, if needed)
+-- design/                      # Design docs (default name, if needed)
+-- {implementation}/            # Source + ARCHITECTURE.md (user-named)
```

### Skill inventory at init

| Category | Always | Interview-driven |
|----------|--------|-----------------|
| Session | resume | — |
| Validation | test-unit, review | test-router, test-perf, test-audit, deploy |
| Harness | optimize-harness, extract-harness, lint-knowledge, sync-docs | — |
| Investigation | — | research, debugger, perf-diagnose |
| Optimization | — | perf-tune |

Expect 7 skills at init, growing to 10-15 as the project matures.

### What you get

1. **No knowledge loss** — files survive compaction; PostCompact re-injects directives
2. **No process drift** — hooks enforce test -> review -> commit
3. **No blind spots** — test audit catches weak assertions
4. **No guess-iterate** — STOP gates force research before complex fixes
5. **No stale docs** — `/sync-docs` propagates changes
6. **No dead knowledge** — `/optimize-harness` promotes insights
7. **Self-regenerating** — `/extract-harness` exports templates

For the full reasoning behind these patterns, see `PRINCIPLES.md`.
