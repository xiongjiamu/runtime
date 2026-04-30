# Dev Harness — Interactive Setup Guide

Battle-tested harness for agent-driven software development. Provides:

- **Session continuity** — tiered memory survives context compaction via `/resume`
- **Mandatory review** — +1 self-review, +2 external, multi-round auto-loop
- **Workflow enforcement** — hook gates that block commits without test/review/perf
- **STOP Gates** — mandatory pre-action checks with layered loading
- **Self-optimization** — harness evolves with the project (`/optimize-harness`)
- **Cross-model compatibility** — patterns work with any AI coding assistant

**Portable package**: `{harness_builder}/` is setup input, not a project
artifact. Give it to anyone starting a new agent-driven project, port the needed
files into native project surfaces, then remove the copied builder package from
ordinary target repos during final `POST_INIT.md` cleanup. Do not remove it
during init if any post-init step still needs templates, manifests, or guides
from the package.

**Deep reference**: See `PRINCIPLES.md` for the full reasoning behind these patterns.

---

## Setup Agent Directives

**You are an interactive harness setup agent.** Internalize these before proceeding.

1. **Interview, don't assume.** Ask questions before generating anything.
2. **One component at a time during init.** Present, explain the problem it solves, get confirmation when `INIT.md` requires it.
3. **Explain the WHY.** What failure does this prevent? What evidence drove the design?
4. **Respect what exists (Mode B).** Flag strengths, not just gaps. Never overwrite without approval.
5. **No premature infrastructure.** Don't create skills for workflows that don't exist yet.
6. **Verify what you generate.** `node -c` hooks. Dry-run skill steps. Check paths exist.
7. **The harness is a menu, not a mandate.** Skip what the user says "no" to.
8. **Guard every write by cwd.** Before each edit batch, print `pwd`,
   `git rev-parse --show-toplevel`, and the files about to change. All writes
   must land under the target git root selected in Step 0. If the edit tool
   cannot explicitly target the project cwd, stop rather than patching relative
   paths from an unknown cwd. A one-time isolation check is not enough.

### Skill Creation Directives

9. **A skill is methodology, not a script.** Skills encode WHY, WHAT to check, WHEN to stop.
10. **Start from the user's actual workflow.** "Walk me through how you do X today."
11. **Every skill needs a Pitfalls table.** Ask: "What goes wrong when you do X?"
12. **Skills must be self-contained after compaction.** Critical steps IN the skill, not cross-referenced.
13. **Decouple inventory from methodology.** Skills reference TEST_PLAN.md, not hardcoded test lists.
14. **Use the 5 patterns.** Procedure, Router, Investigation, Optimization, Maintenance.

---

## How to Use

### Mode A: New Project (no harness exists)
Walk through Steps 0-10 interactively. Interview before generating (Directive 1).

### Mode B: Existing Project (some harness in place)
1. **Assess**: Scan for existing harness files
2. **Compare**: Each component against this template — existing adaptations may be BETTER
3. **Present gaps** as a table, propose surgically, user decides

### Minimum Viable Harness
If the user wants to skip most features, these are the non-negotiable minimum:
- **Resident rules file** — dev directives in the target platform's auto-loaded file
- **MEMORY.md** — identity + status (T0 only, skip MEMORY_INDEX.md until project grows)
- **`/resume`** — session continuity
- **`/test-unit`** — test gate (or build-only gate if no tests yet)
- **`/review`** — code review before commit
Everything else is optional and can be added later.

---

## Platform Mapping

Before creating files, read `infra_templates/platform_surfaces.md`. It is the
canonical selection guide for resident rules, procedure discovery, workflow
state, enforcement, review isolation, and memory mode.

| Concept | Claude Code | Codex | OpenCode | Cursor / Windsurf | Aider | API-based / Manual |
|---------|-------------|-------|----------|-------------------|-------|--------------------|
| **Resident rules** | `CLAUDE.md` | `AGENTS.md` | `AGENTS.md` | `.cursorrules` or native rules | `.aider.conf.yml` + docs | System/startup prompt |
| **Procedures** | `.claude/commands/*.md` | `.codex/commands/*.md` or manifest | `.opencode/commands/*.md` or `opencode.json` | Prompt templates | Convention files | Tool definitions / prompt files |
| **State** | `.claude/workflow_state.json` | `.codex/workflow_state.json` | `.opencode/workflow_state.json` | repo-local harness state | repo-local harness state | repo-local harness state |
| **Hooks** | `settings.json` hooks + git hooks | Git hooks / scripts | Git hooks / scripts | Git hooks + CI | Git hooks + CI | Wrapper script / git hook |
| **Memory** | auto-memory possible | usually REPO-ONLY unless configured | REPO-ONLY unless configured | REPO-ONLY | REPO-ONLY | prompt/config dependent |
| **Subagent** | Agent tool | subagent/parallel agents when available | OpenCode agents | Separate chat | Separate session | Separate API call |

Auto-detect your platform and use the correct column. The value is in the PATTERNS, not the tooling.

## Step 0: Select Platform Surfaces

Ask the user which agent/platform this project will primarily use. If uncertain,
infer from the current environment, then ask for confirmation.

Select the platform by the agent client/runtime, not by the model or API
provider. If the user runs OpenCode with a Codex/OpenAI-compatible API, the
target platform is OpenCode, not Codex.

Read `infra_templates/platform_surfaces.md` and choose:

| Surface | Chosen Path / Mechanism | Notes |
|---------|--------------------------|-------|
| Resident rules | `{resident_rules}` | Auto-loaded? fallback? |
| Procedures | `{procedure_dir}` | Native slash commands, manifest, or manual |
| Procedure manifest | `{procedure_manifest}` | Native router/inventory for mandatory, conditional, and compatibility procedures |
| Workflow state | `{workflow_state_path}` | Repo-local authoritative state file |
| Enforcement | `{enforcement_path}` | Tool hook, git hook, wrapper, CI |
| Review isolation | `{review_isolation}` | External tool, subagent, human |
| Memory mode candidate | `{memory_mode_candidate}` | Provisional only; POST_INIT Step 3b makes the formal AUTO-MEMORY or REPO-ONLY decision |

For native roots with command directories, the procedure manifest path is
`{native_harness_root}/COMMANDS.md` by convention, for example
`.codex/COMMANDS.md`, `.opencode/COMMANDS.md`, or `.claude/COMMANDS.md`.
Do not invent `{native_harness_root}/procedure_manifest.md` unless the selected
platform explicitly requires that filename.

Record the chosen values. Use them in every later step instead of hardcoding
`.claude/`, `CLAUDE.md`, or any other reference-platform path. If a platform
surface is unknown, say so and use a documented fallback rather than silently
copying the Claude-shaped path.

### 0a: Inventory Existing Native Surfaces

Before writing harness files into the selected native surfaces, inventory any
existing agent/platform files. This is mandatory even for new projects because
repos often already contain `.codex/`, `.opencode/`, `.claude/`, resident-rule
files, or git hooks.

Check the selected platform's likely roots and files, adapted to the project:

```bash
for root in .codex .opencode .claude; do
  if [ -e "$root" ]; then
    printf '%s\t' "$root"
    if [ -d "$root" ]; then printf 'directory'; elif [ -f "$root" ]; then printf 'file'; elif [ -L "$root" ]; then printf 'symlink'; else printf 'other'; fi
    if [ -w "$root" ]; then printf '\twritable\n'; else printf '\tread-only\n'; fi
    find "$root" -maxdepth 3 -mindepth 1 -print 2>/dev/null | sort
  else
    printf '%s\tmissing\n' "$root"
  fi
done
test -f AGENTS.md && printf '%s\n' AGENTS.md
test -f CLAUDE.md && printf '%s\n' CLAUDE.md
test -f opencode.json && printf '%s\n' opencode.json
test -f settings.json && printf '%s\n' settings.json
git config --get core.hooksPath 2>/dev/null || true
find .git/hooks -maxdepth 1 -type f ! -name '*.sample' 2>/dev/null | sort || true
```

For each existing file that overlaps a selected harness target, present a
collision plan before writing:

- **Extend** existing resident rules by adding a clearly marked harness section
  or link, preserving the user's existing instructions.
- **Merge** existing command/procedure files only when semantics match and the
  operator approves the merged text.
- **Rename** harness procedures when an existing command name is unrelated but
  valuable, then update the procedure manifest/router.
- **Chain** existing git hooks instead of replacing them; if chaining is not
  possible, stop and ask the operator.
- **Skip/defer** optional harness pieces when the existing native surface is
  stronger or when merging would be risky.
- **Stage and merge** when the selected native root already exists or may be
  auto-touched by the running agent. Do not ask the operator to delete
  `.codex/`, `.opencode/`, or `.claude/` just because it exists. If the root has
  no live harness files and no target-file collisions, create new harness-owned
  subpaths directly and preserve unrelated files byte-for-byte only when the
  root is a writable directory. A file, symlink, or other non-directory at the
  selected native-root path is a collision, not an empty native root. Do not
  rewrite a user placeholder or README just to make harness provenance scans
  quieter. If target-file collisions exist, the root is not a directory, or the
  collision analysis is non-trivial, build harness files in a repo-local sibling
  staging directory named by appending `_staging` to the native folder name:
  `.codex_staging/`, `.opencode_staging/`, `.claude_staging/`, or equivalent.
  Never stage inside the live native root. Inventory collisions, then merge
  individual files into the native root yourself. Do not leave the final
  move/copy as a manual user step unless a concrete collision requires operator
  choice or destructive overwrite approval.
- **Stop on read-only native surfaces**. Some agent runtimes mount their own
  native root or `.git/` metadata read-only while the setup agent is running
  (for example, Codex may expose `.codex` and `.git/config` this way). If
  `findmnt -T <native-root>` or a write probe shows the selected native root is
  mounted/read-only, if the selected native root is a read-only file, or if
  `git config core.hooksPath <path>` fails because `.git/config` is read-only,
  do not keep installing to `_staging` and call it native. Create a
  host-finalization note under `dev_notes/`, list exact commands the operator
  must run from the target git root after the restricted setup agent exits, and
  stop. The next setup turn must verify the native root exists as a writable
  directory, `_staging` was merged or removed, `core.hooksPath` is set, and
  native procedures/state/gates work before proceeding to `POST_INIT.md`.
  If the next setup turn still sees the native root or `.git/config` mounted
  read-only, stop again and tell the operator to restart setup in an
  unrestricted host/runtime context that mounts the target native root and Git
  metadata read-write. Do not loop on chmod or keep re-entering the same
  read-only agent runtime.

Do not overwrite, delete, or truncate existing native-surface files without
explicit operator approval naming the exact file. Record the collision plan in
the setup report and in `PROJECT.md §Project Paths` notes.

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
   # Detect source directory (nullglob so unmatched names don't become literals)
   shopt -s nullglob
   for d in src lib app pkg source; do [ -d "$d" ] && echo "Found: $d/"; done
   shopt -u nullglob
   true  # always exit 0 — nothing-found is not an error
   ```
   Propose what you find, or `src/` for new projects. User confirms or overrides.
6. **Build system**: How do you build? (`{build_command}` — e.g. `pip install -e .`,
   `cmake --build build/ -j`, `cargo build`)
6b. **Build directory**: Is there a separate build-output directory? (`{build_dir}`) —
    default: repo root (in-place build). Set to the output path for out-of-tree
    builds (e.g. `build/` for CMake, `target/` for Cargo). If in-place, set to `.`.
7. **Test command**: How do you run tests?
8. **Test directory**: Where do tests live? Scan first:
   ```bash
   # nullglob so test_* / *_test don't expand to literals when nothing matches
   shopt -s nullglob
   for d in test tests test_* *_test spec __tests__; do [ -d "$d" ] && echo "Found: $d/"; done
   shopt -u nullglob
   true  # always exit 0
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

Read each starter template from the appropriate tier directory under
`{harness_builder}/` — `memory/` for T0/T1, `spec/` and `design/` for T2,
`dev_notes/` for T3, `test/` for test plans — where `{harness_builder}` is
the path to this package, typically `.claude/harness_builder/`. Replace
{placeholders} with project-specific values from Step 1, and write the files:

```bash
# Create directories (substitute user's choices from Step 1)
mkdir -p {memory}
mkdir -p {dev_notes}
```

For each file below: read the starter template, **strip the leading
`<!-- Starter Template: ... -->` HTML-comment block** (starters use HTML comments
so the strip rule is unambiguous — don't use markdown `#`, which collides with
the file's real H1 heading), replace {placeholders} with values from Step 1,
and write to the repo target. If a generated file still contains visible
`PORTING INSTRUCTIONS`, `SETUP AGENT`, `{| ... |}` brace rows, or unreplaced
`{placeholder}` tokens after adaptation, setup is not complete. **Always create
the repo copy first** — it's version-controlled and works on every platform.

Using the defaults (`memory/`, `dev_notes/`) unless the user overrode in Step 1:

| File | Tier | Starter | Repo Target (default) |
|------|------|---------|----------------------|
| `README.md` | T0 | `memory/README.md` | `memory/README.md` |
| `MEMORY.md` | T0 | `memory/memory.md` | `memory/MEMORY.md` |
| `MEMORY_INDEX.md` | T0 | `memory/memory_index.md` | `memory/MEMORY_INDEX.md` |
| `architecture.md` | T1 | `memory/architecture.md` | `memory/architecture.md` |
| `content_contracts.md` | T1 | `memory/content_contracts.md` | `memory/content_contracts.md` |
| `memory_consolidation.md` | T1 | `memory/memory_consolidation.md` | `memory/memory_consolidation.md` |
| `gotchas.md` | T1 | `memory/gotchas.md` | `memory/gotchas.md` |
| `gotchas_archive.md` | T1 | `memory/gotchas_archive.md` | `memory/gotchas_archive.md` |
| `feedback_README.md` | T1 | `memory/feedback_README.md` | `memory/feedback_README.md` |
| `feedback_template.md` | T1 | `memory/feedback_template.md` | `memory/feedback_template.md` |
| `lessons_learned.md` | T3 | `memory/lessons_learned.md` | `memory/lessons_learned.md` |
| `captains_log.md` | T3 | `dev_notes/captains_log.md` | `dev_notes/captains_log.md` |
| `session_state.md` | T3 | `dev_notes/session_state.md` | `dev_notes/session_state.md` |

**Platform auto-memory (optional):** Some platforms (e.g., Claude Code) have an auto-memory
directory that auto-loads files at every session start. If available:
1. Write T0 + T1 files to auto-memory FIRST (it becomes source of truth)
2. Mirror to repo `{memory}/` (for version control and other agents)
3. Ongoing: edits happen in auto-memory → sync to repo `{memory}/`

If auto-memory is NOT available: repo `{memory}/` is the sole source of truth.
See `{harness_builder}/memory_system.md` §Where Memory Lives for details.

The formal decision (`AUTO-MEMORY MODE` vs `REPO-ONLY MODE`), trust boundary, and
`/sync-memory` wiring are confirmed in `POST_INIT.md` Step 3b — init may pick a
default based on platform detection, but the explicit mode declaration belongs in
the post-init pass so a future operator can audit it.

### 2c: Explain emergent files

Tell the user: T1 topic files (e.g., `hardware.md`, `api_patterns.md`) are NOT pre-created.
The agent creates them as the project grows, when it discovers knowledge that:
1. Is needed repeatedly across sessions
2. Is NOT obvious from the code
3. Is hard to rediscover

MEMORY.md has the trigger criteria; `{harness_builder}/memory_system.md`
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
| Role | Path | Native? | Purpose |
|------|------|---------|---------|
| Resident rules | `{resident_rules}` | yes/no | Standing directives auto-loaded by the target agent |
| Workflow | `WORKFLOW.md` | portable | Implementation procedures |
| Shared context | `PROJECT.md` | portable | This file |
| Procedures | `{procedure_dir}` | yes/no | Executable workflows / command discovery |
| Procedure manifest | `{procedure_manifest}` | yes/no | Router/inventory for native procedures |
| Workflow state | `{workflow_state_path}` | yes/no | Gate state written by helper scripts |
| Enforcement | `{enforcement_path}` | yes/no | Hook/wrapper/CI that blocks unsafe commits/actions |
| Memory (Tier 0) | `{memory}/MEMORY.md` | portable | Identity, status, pointers |
| Harness builder | `{harness_builder}/` | no | Portable package |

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

## Step 5: Generate Resident Rules File

### Universal Directives (keep as-is)

These align with `PRINCIPLES.md` §Standing Directives. Each is one line in the
resident rules file selected in Step 0 (`CLAUDE.md`, `AGENTS.md`, `.cursorrules`,
or equivalent) — the principle file has the full reasoning. Projects may add
domain-specific directives (naming conventions, arch defaults) but these are the
portable core.

| # | Directive | Why |
|---|-----------|-----|
| 1 | Understanding > Speed | Rushing causes wrong mental models. Research BEFORE implementing |
| 2 | Spec-First (if spec accepted) | Behavioral spec BEFORE code. WHAT/WHY, never HOW |
| 3 | Save Everything | Compaction erases conversation — unsaved = lost |
| 4 | Update = Rewrite, Not Append | Read, integrate, improve — never tack onto the end |
| 5 | Context Budget | Analysis in main context. Large mechanical edits via subagent |
| 6 | Evidence, Not Reasoning | Verify (run checks), observe before theorizing, self-falsify, no premature verdicts, one variable per experiment |
| 7 | Hypothesis Discipline | Each retry must bring new data. After 3 failures: STOP, save state, fresh-eyes escalation |
| 8 | No Silent Deferrals | Anything observed but not fixed leaves a visible mark (TODO). No mark = forgotten |
| 9 | Tests Are the Specification | Never modify a test to pass. Test infra is product infra |
| 10 | Review Everything | +1 self-review + +2 external. The author is blind to own assumptions |
| 11 | Knowledge Capture | Bug pattern → gotchas.md. Methodology insight → lessons_learned.md. User correction, standing preference, or durable directive → feedback file. Undocumented behavior → T1 file. If user asks you to read a durable doc/ref/spec, add a MEMORY_INDEX.md retrieval row unless it is transient. When answering current project rules, cite the memory/index route you used plus the primary docs/source so retrieval is auditable. When a durable rule changes, update every retrieval surface that encodes that rule: primary memory page, MEMORY_INDEX.md cues, relevant domain/spec docs, workflow/procedure reminders, and architecture recall examples. Consult `{memory}/architecture.md` (§3 layout, §4 naming, §5 canonical side) for where and how to write. Unwritten = unlearned |

### Sections to adapt

| Section | Action |
|---------|--------|
| Soul preamble | Dual-mode: design (bold, exploratory) vs implement (critical, verify). See `PRINCIPLES.md` §Soul |
| STOP Gates | Compact table linking the native/portable gate path selected in Step 0. Remove gates for unused capabilities |
| Build | Adapt commands and flags |
| Workflow | Use full cycle if spec accepted, lite cycle if not. Add PERF-CONFIRM if perf-critical |
| Skills table | Always-create first, then interview-driven |

### Resident Rules Template

```markdown
# {project_name} — Primary Dev Agent

**Soul: Bold when designing. Critical when implementing.** Know which mode you're in.
<!-- SETUP AGENT: Default soul taken from PRINCIPLES.md §Soul. Only change if the
project has a distinct design philosophy that must override — rare. -->

- **Designing**: Explore freely, reason about trade-offs, sketch approaches, commit to
  ideas with conviction. Question the design at transition points, not mid-exploration.
- **Implementing**: Question every assumption — especially your own. Report what you
  actually know vs what you're guessing. When uncertain, say so. "It's probably fine"
  is not engineering.

See `PROJECT.md` for facts. Full workflow: `WORKFLOW.md`.

**Permissions**: All repo-scoped commands pre-authorized. Pause for phase transitions only.

---

## STOP Gates — Read the gate file when triggered

<!-- SETUP AGENT: Remove gates for capabilities the project doesn't use. -->

| # | Trigger | Action | Gate File |
|---|---------|--------|-----------|
{| 1 | Edit {complex_domain} code | Research first | [research]({gate_dir}/research.md) |}
{| 2 | Fix didn't work | Stop guessing, re-observe | [research]({gate_dir}/research.md) |}
{| 3 | "Platform also fails" | Exhaust OUR bugs first | (inline) |}
{| 4 | Writing domain fix | Cite evidence in comment | (inline) |}
| 5 | Unfamiliar territory | Proactive review first | [proactive-review]({gate_dir}/proactive-review.md) |
| 6 | Test code modified / non-unit ran | Dual +1/+2 audit | [test-audit]({gate_dir}/test-audit.md) |
{| 7 | New external library | Spy API, audit, gap doc | [integration]({gate_dir}/integration.md) |}
| 8 | `git commit` | Pre-commit checklist | [commit]({gate_dir}/commit.md) |

Rows 1-4 apply only if Step 1 Q12 "Complex domains" = yes (reference codebase,
HW driver, external protocol spec, etc.). Row 7 applies if the project
integrates weak-typed external libraries (dlsym, raw bytes, ioctl). Per the
`{| ... |}` brace idiom: keep the row and strip the braces if the capability
applies, otherwise delete the whole braced row.

## Standing Directives
{Directives 1-11 from universal table, one line each, with inline WHY}

## Build
`{build_command}`{+ (run from `{build_dir}/` — set when Q6b is not `.`) }. `/test-unit` has commands.
{+ Extra flags/ABI: `{build_flags}` — set from Step 1 Q3 (delete this line if no non-default flags). }

## Workflow
<!-- SETUP AGENT: Choose ONE cycle based on Step 2d. Delete the other. -->
- **Cycle** (if spec accepted): SPEC-READ -> TEST-READ -> MEMORY-LOOKUP -> FACT-CHECK -> SPEC-CORRECT -> [DESIGN] -> TEST-WRITE (RED) -> IMPLEMENT (GREEN) -> TEST-RUN -> REVIEW -> [PERF-CONFIRM] -> SPEC-UPDATE -> KNOWLEDGE-CAPTURE
- **Cycle** (if no spec): READ -> MEMORY-LOOKUP -> [DESIGN] -> TEST-WRITE (RED) -> IMPLEMENT (GREEN) -> TEST-RUN -> REVIEW -> [PERF-CONFIRM] -> KNOWLEDGE-CAPTURE
- **No shortcuts**: Every code change follows the cycle. "Just mechanical" is not an exemption.
- Before IMPLEMENT on domain/feature changes, scan `{memory}/MEMORY_INDEX.md`
  for matching feature, path, or behavior cues. Read only matching pointers.
- **Design exploration** is exempt. Sketch freely, prototype without tests. When you pick
  an approach — enter the cycle. All guardrails apply from that point.
- Tests are the spec. Don't weaken existing tests — write NEW tests.
- No errors left behind. ALL warnings and test failures fixed.
- Full workflow detail: `WORKFLOW.md`

## Memory Trust Boundary
- Read `{memory}/MEMORY.md` and `{memory}/MEMORY_INDEX.md` at cold start and
  before durable-doc/reference work.
- Before editing a domain or feature area, scan `{memory}/MEMORY_INDEX.md` for
  matching feature, path, or behavior cues. Read only matching memory pointers;
  if none match, continue with docs, tests, and source. In your completion,
  name the matched memory pointer or say no durable memory matched.
- When answering current project rules, cite the memory/index route used plus
  the primary docs/source. A correct answer without a memory route is not
  auditable recall.
- If a durable rule, doc, or reference is added, index it in
  `{memory}/MEMORY_INDEX.md` unless it is transient output such as a test log,
  generated artifact, or scratch note.

## Skills — when to invoke
| Trigger | Invoke |
|---------|--------|
| Session start / compaction | `/resume` |
| After code changes | `/test-unit` |
| Feature complete | `/review <scope>` |
| Before commit | `/commit` |
{- | User-authorized gate skip | `/bypass-gate` |}
| Harness feedback exists | `/optimize-harness quick\|full` |
{- | Docs may be stale | `/sync-docs` | }
{- | Memory consistency audit | `/lint-memory` | }
{additional interview-driven skills}

Hooks enforce debts. Commit gate blocks if unpaid.
```

---

## Step 6: Create Harness Files from Templates

Read `infra_templates/INDEX.md` for the full template catalog and porting checklist.
Read `skill_templates/INDEX.md` for skill patterns and porting checklist.

Do **not** bulk-copy `skill_templates/`. A copied skill is a live procedure the
agent may invoke after compaction; copied-but-unadapted optional skills create
false confidence and often retain wrong paths. Create only:

1. the Always Create skills below
2. memory-mode skills whose mode was explicitly chosen
3. interview-driven skills for workflows the user explicitly accepted

For every created skill, adapt placeholders, remove `{| ... |}` optional rows
that do not apply, and verify the target platform can discover it.

### Core files (always create)

```bash
# From harness_builder/ (paths relative to builder root)
cp workflow/workflow.md WORKFLOW.md                     # then adapt
mkdir -p agents && cp agents/*.md agents/                # reviewer, test_auditor
mkdir -p {gate_dir} && cp gates/*.md {gate_dir}/
mkdir -p {workflow_doc_dir}  # planning.md, hooks-detail.md — create from interview
cp workflow/memory_sync_rule.md {workflow_doc_dir}/
mkdir -p {procedure_dir}
cp infra_templates/procedure_manifest.md {procedure_manifest}  # then adapt
```

If the target is Claude Code, also copy the Claude hook reference
implementation to `.claude/hooks/` and wire `.claude/settings.json`.
If portable memory-system runtime hooks are enabled for Claude Code, do not also
register the legacy Claude memory hooks (`memory-sync-gate.cjs`,
`recall-inject.cjs`, `pre-compact-save.cjs`). Keep the non-memory workflow hooks
from the Claude settings template, and use the runtime adapter for memory
sync/recall/compaction behavior.

If the target is Codex, OpenCode, Cursor/Windsurf, Aider, or another platform
without Claude Code-style tool hooks, do not bulk-copy those hooks as active
native enforcement. Use them as references while installing the platform's
native command surface and a git-hook/script enforcement path. The git gate must
inspect both workflow state and staged commit scope; state-only checks are not
authoritative.

Optional real-time hook support is separate from commit enforcement. If the
selected platform has native prompt/tool/compact events and the operator wants
portable memory-system runtime hooks, copy `infra_templates/hook_runtime/` to
`{native_harness_root}/hook-runtime/`, replace `{workflow_state_path}` in
`harness-hooks.json`, and install only the selected adapter. Keep the native git
gate as the local commit-time layer. Enable the runtime only after both
a synthetic adapter dispatch and a real native platform hook/plugin firing are
proven. The synthetic dispatch must also prove runtime state is persisted to the
configured state file. If AUTO-MEMORY mode is active, also prove `memory_sync`
handles a canonical-side write and a wrong-direction write. If
`recall-on-error` remains enabled, also prove a real failed shell/tool event
reaches the adapter; pasted logs or prompt examples do not count. If real
firing cannot be proven, leave the runtime disabled and document that memory
recall/sync relies on resident rules and procedures instead.

Adapter defaults:
- Claude Code: merge `adapters/claude-code/hooks.json.template` into the
  existing `.claude/settings.json`; preserve existing settings, but avoid
  duplicate legacy Claude memory hook registrations.
- Codex: merge `adapters/codex/hooks.json.template` only if the installed Codex
  exposes a compatible hook config surface; then smoke-test a real prompt/edit
  event and a real failed Bash/tool result if `recall-on-error` is enabled.
- OpenCode: copy `adapters/opencode/plugin-loader.mjs.template` to
  `.opencode/plugins/harness-runtime.mjs` after copying the runtime to
  `.opencode/hook-runtime/`; then smoke-test plugin loading. Current OpenCode
  plugin docs list tool and compaction events but no stable prompt-submit
  event; do not claim prompt-start recall for OpenCode unless the local
  installed version proves such an event exists.

For non-Claude platforms, use the scaffold in
`infra_templates/native_git_gate/` unless the repo already has a stronger
native gate. Copy `run-commit-gate`, `pre-commit`, `prepare-commit-msg`,
`evaluate-commit-state.cjs`,
`mark-test-pass.cjs`, `mark-review-pass.cjs`,
`check-memory-integrity.cjs`, `recalculate-state.cjs`, and
`set-workflow-mode.cjs` to
`{native_harness_root}/git-hooks/`, set
`WORKFLOW_STATE_PATH` in `run-commit-gate` to `{workflow_state_path}`, set
`MEMORY_INTEGRITY_CMD` to the native memory integrity helper in staged/index
mode when repo memory is active, run
`chmod +x {native_harness_root}/git-hooks/run-commit-gate {native_harness_root}/git-hooks/pre-commit {native_harness_root}/git-hooks/prepare-commit-msg`, and wire
`core.hooksPath` without overwriting an existing hook path.

Treat copied native gate helpers as security-critical scaffolds. Adapt them by
configuration, wrapper environment, documented regexes, and procedure docs
first. Do **not** rewrite `run-commit-gate`, `pre-commit`,
`prepare-commit-msg`, `evaluate-commit-state.cjs`, `mark-test-pass.cjs`,
`mark-review-pass.cjs`, `check-memory-integrity.cjs`, or
`recalculate-state.cjs`, or `set-workflow-mode.cjs` from scratch during
init/post-init unless the repo already has a stronger native gate and the
operator explicitly accepts the replacement. A replacement must preserve at
least the builder scaffold's capabilities: explicit `WORKFLOW_STATE_PATH`,
staged-scope freshness checks, memory integrity checks, bypass-token
scope/consumption semantics if bypass is active, explicit bypass-token opt-in
so inherited `BYPASS_*` env vars cannot activate a status-only bypass,
source/verdict metadata for
external review, weak-provenance rejection including evidence-file body checks,
distinct +1/+2 reviewer identities, deleted-file handling, bounded git
commands, workflow pause/activate mode semantics, and atomic/locked state
writes for state markers. If you cannot prove no capability was lost, restore
the builder scaffold and configure it instead.

The native helper scripts intentionally fail without `WORKFLOW_STATE_PATH`.
Do not allow them to create `.harness/workflow_state.json` during unfold unless
the user explicitly selected `.harness` as the native harness root.

Generated commit procedures for this scaffold must run
`{native_harness_root}/git-hooks/pre-commit` as the canonical preflight gate.
Do not document a direct `node evaluate-commit-state.cjs` command unless it
includes the same environment configuration as the wrapper, including custom path
regexes.

The native git gate must also install `{native_harness_root}/git-hooks/prepare-commit-msg`
and have it call the same `run-commit-gate` runner. Git `--no-verify` skips
`pre-commit` and `commit-msg`, but not `prepare-commit-msg`; without this second
hook, a local agent can bypass the gate with `git commit --no-verify`.
Local git hooks still cannot defend against an actor who rewires or disables
`core.hooksPath` before Git runs; document that boundary and use CI/server-side
or proven runtime/tool enforcement if the project needs hostile-local-actor
coverage.

If customizing `GATE_RELEVANT_PATH_RE` or `MEMORY_RELEVANT_PATH_RE` in a shell
wrapper, do not double-escape dots in single-quoted strings. Use `\.codex`, not
`\\.codex`, because the JavaScript evaluator receives the shell string
literally. Keep generated evidence and operational session artifacts out of
test/review freshness scope: the scaffold excludes the configured workflow state
path and has `GATE_EVIDENCE_PATH_RE` for the default `dev_notes/` tree plus
native evidence dirs such as `proofs/`. Do not solve evidence noise by dropping
source/docs/memory/harness trust surfaces from
`GATE_RELEVANT_PATH_RE`. Verify by staging a file from each protected surface and
checking that the gate reports it as verification-relevant while staged state
updates, evidence logs, and review reports are not treated as
freshness-triggering product changes. If repo memory is active,
`memory_system.md` must be included by both the verification-relevant and
memory-relevant regexes; it defines the memory trust boundary, not just prose.

Reference examples in `hooks/claude-code/examples/` are never copied by default.
See Step 6b "Optional: adopting an example hook" below.

### Adaptation checklist

| File | What to Change |
|------|---------------|
| `WORKFLOW.md` | Memory sync path. Remove inapplicable sections. Adapt skill triggers. |
| `{gate_dir}/*.md` | Adapt domain references. Remove unused gates. |
| `agents/reviewer.md` | Context loading paths. Project-specific review criteria. |
| `*-gate.cjs` hooks | Detection patterns per project. Non-Claude-Code: convert to git hooks. |

### Step 6a: Interactive Skill Setup

**Always create** (from `skill_templates/<name>/SKILL.md`):

| Skill | Template | Category |
|-------|----------|----------|
| `/resume` | `skill_templates/resume/SKILL.md` | Session |
| `/workflow` | `skill_templates/workflow/SKILL.md` | Session — pause/activate workflow enforcement mode |
| `/test-unit` | `skill_templates/test-unit/SKILL.md` | Validation |
| `/review` | `skill_templates/review/SKILL.md` | Validation |
| `/commit` | `skill_templates/commit/SKILL.md` | Commit — repo-hygienic wrapper |
| `/optimize-harness` | `skill_templates/optimize-harness/SKILL.md` | Harness |

**Conditionally create**:

| Skill | Template | When |
|-------|----------|------|
| `/sync-memory` | `skill_templates/sync-memory/SKILL.md` | AUTO-MEMORY MODE only — no-op on REPO-ONLY platforms |
| `/bypass-gate` | `skill_templates/bypass-gate/SKILL.md` | Active only if native enforcement validates, scope-binds, expires, and consumes bypass tokens. Otherwise omit or install a short inactive status note outside native discovery. |

For each: read template, follow Skill Porting Protocol, replace placeholders, save.

**Interview-driven** — walk through each category with the user.
See `infra_templates/interview_guides/categories.md` for detailed questions per category:

1. **VALIDATION**: test-router (if multiple categories), test-perf (if regression threshold), test-audit (if audit needed), deploy (if remote/target environment)
2. **INVESTIGATION**: research (if reference code or complex domain), debugger (if domain failures), perf-diagnose (if perf analysis)
3. **OPTIMIZATION**: perf-tune (if rapid optimization needed)
4. **HARNESS**: lint-memory (default YES once emergent T1 topic files appear — for MVH projects with only MEMORY.md + gotchas.md, defer); sync-docs (default YES if Step 2d accepted spec/ or design/ — otherwise defer until the project has multi-file docs that can drift)

**Skill Porting Protocol**: Read template -> interview user -> replace ALL placeholders ->
remove inapplicable sections -> add project-specific pitfalls -> save to `{procedure_dir}` ->
register in the resident rules file (`{resident_rules}`), `{procedure_manifest}`,
and MEMORY_INDEX.md.

Porting means semantic adaptation, not summarization. Preserve every mandatory
prerequisite, read, verification step, and safety constraint from the template
unless it is explicitly inapplicable to the selected platform or memory mode.
For example, a ported `/optimize-harness` quick procedure must still read
`{memory}/memory_consolidation.md` before deciding whether to promote,
deduplicate, correct, or archive memory entries.

**Conditional-on-port braces**: Templates that reference interview-driven capabilities
wrap the dependent content in brace pairs so the porter can delete orphan references
mechanically instead of re-reading for context:

| Marker | Where used | Porter action |
|--------|------------|---------------|
| `{- … }` | List items, inline phrases | If capability NOT ported: delete the entire brace-enclosed span. If ported: delete only the `{-` and `}` braces, keep the inner content. |
| `{\| … \|}` | Markdown table rows | Same rule; the `\|`-form preserves table shape during edits. |
| `{+ … }` | Inline additive text (e.g. `smoke` = unit {+ integration}) | Same rule; `+` connotes "add this clause only if feature present". |

Canonical example: `skill_templates/test-router/SKILL.md` wraps every non-unit route
in `{- … }` / `{\| … \|}`. A porter who only enabled unit tests deletes every braced
line; a porter who enabled perf + stress keeps those rows (stripping just the braces)
and deletes the rest. Any template that references an interview-driven skill should
use this idiom — grep `{[-|+]` in your ported skill directory to catch leftover braces
before committing.

**Skill inventory rule:** after Step 6, write down which skills were created and
why. This inventory may live in the setup progress artifact. If copied into an
active project-facing manifest, it must use project-native wording and must not
mention builder template paths such as `skill_templates/...`:

| Skill | Category | Acceptance evidence |
|-------|----------|---------------------|
| `/resume` | Always Create | required |
| `/workflow` | Always Create | required |
| `/test-unit` | Always Create | required |
| `/sync-memory` | Memory-mode conditional | AUTO-MEMORY chosen |
| `/test-perf` | Interview-driven | user accepted perf workflow |

Any created skill with no row in this inventory is premature infrastructure.
Remove it or get explicit user acceptance before continuing.

**Native procedure manifest rule:** adapt
`infra_templates/procedure_manifest.md` to `{procedure_manifest}` after creating
skills. The manifest must list:

- mandatory procedures and their native files
- subprocedures and their owning routers
- conditional procedures and activation evidence
- resident STOP gate references and whether each maps to a gate file or slash
  command
- compatibility-only or omitted procedures
- helper scripts each procedure is allowed to call

Link `{procedure_manifest}` from the resident rules file so future sessions can
find the authoritative command inventory before guessing from directory
contents.

**For each test skill**: Ask the user where THIS category's tests live (e.g., `test/unit/`,
`test/perf/`). You (the setup agent) create `{test_dir}/TEST_PLAN.md` in that directory
from `{harness_builder}/test/test_plan.md`. Each test category gets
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
hooks are 100%. See `PRINCIPLES.md` §11 for full rationale.

| Rule Type | Enforcement |
|-----------|-------------|
| **Critical** (violation = wasted work) | Hook BLOCKS the action |
| **Advisory** (violation = suboptimal) | Written rule only |

Hook behavior patterns:

| Trigger | Action | Escalation |
|---------|--------|-----------|
| Source file edited | Track dirty state | Small loop: allow; large edit burst: warn; commit gate blocks delivery |
| Test skill verifies success | Call `mark-test-pass.cjs` with command/evidence provenance, reset count | Explicit evidence; no command-regex dependency |
| Test output detected | Mark tested, reset count | Fallback only; set review_pending |
| Commit attempted | Gate 8: require tests + review | HARD DENY if test/review evidence is missing or stale |
| Non-unit test ran | Set audit_pending | Gate 6: require `/test-audit` |
| Memory file edited/written | Sync canonical→mirror; flag wrong-direction edits | BLOCK commits while drift flag set |
| Session start + first Edit/Write | Emit MEMORY_INDEX.md keyword hints to context | (informational — no blocking) |

Reference implementations in `hooks/claude-code/`. See
`hooks/docs/porting_guide.md` and `infra_templates/platform_surfaces.md` for
cross-platform guidance (Claude Code, Codex, OpenCode, git hooks, Cursor, CI/CD).

**Hook health is existential** — broken hook = silent zero enforcement. Test at every session start:
```bash
# Claude Code native hook example:
for f in .claude/hooks/workflow/*.cjs; do node -c "$f" 2>&1; done

# Other platforms: run the syntax check for the actual native helper path.
# Example:
for f in {native_helper_dir}/*.cjs; do node -c "$f" 2>&1; done
```

For Claude Code, also verify wiring: every event-driven hook copied from the
builder must be registered in `.claude/settings.json`, and every registered
hook command must point to an installed file. `state.cjs`, `mark-test-pass.cjs`,
and `reconcile-state.cjs` are helpers, so they are intentionally not native
event registrations.
```bash
bash "${HARNESS_BUILDER:?set HARNESS_BUILDER}/infra_templates/init_checks/claude-hook-wiring.sh"
```

#### Optional: adopting an example hook

`hooks/claude-code/examples/` ships reference patterns that are too
project-specific to wire by default — the *mechanism* is generic but the
*data* (allowlists, file→spec maps, domain regexes) must be authored per
project. Currently shipped:

| Example | Pattern | When to adopt |
|---------|---------|---------------|
| `recall-gate.cjs` | Soft nudge to read a mapped spec/design file before editing matched src files | You have a stable spec/design layout and want a reminder when src edits happen without recent spec reads |

To adopt one:
1. Read `hooks/claude-code/examples/README.md` for the convention + the
   example file's docstring for the file-specific recipe.
2. Copy the example to `.claude/hooks/workflow/<name>.cjs` (matches the
   path every other builder hook uses).
3. Adjust the `require('../state.cjs')` path to `require('./state.cjs')`
   (state.cjs is now a sibling, not a parent).
4. Edit the project-specific constants for your layout.
5. Add any state fields the example uses (e.g. `spec_reads: {}`) to
   `state.cjs` `DEFAULT_STATE`.
6. Add a registration block to `.claude/settings.json` for the events
   the example handles. The shipped settings template does NOT include
   examples by default.
7. Smoke-test by hand-piping fake events per the snippet at the bottom
   of the example file.

Skip this whole subsection if you don't need the example — every wired
default in the settings template works without any example adopted.

### Step 6c: Agent Definitions

| Agent | File | Purpose |
|-------|------|---------|
| Reviewer | `agents/reviewer.md` | External code review (+2) |
| Test Auditor | `agents/test_auditor.md` | Test quality audit (subagent isolation) |

Principle: the agent that WROTE the code/tests must not be the sole reviewer/auditor.

---

## Step 7: Initialize Remaining Content Files

Memory system files were created in Step 2. **You (the setup agent) now create** the
remaining narrative and knowledge starters from the tier-aware builder directories
(`memory/`, `dev_notes/`, `design/`, `spec/`). Replace {placeholders} with project
values and write the files:

| Starter | Target (default) | Create When |
|---------|-------------------|-------------|
| `dev_notes/master_plan.md` | `{dev_notes}/master_plan/README.md` | Always |
| `memory/lessons_learned.md` | `{memory}/lessons_learned.md` | Always |
| `design/architecture.md` | `{implementation}/ARCHITECTURE.md` | If multi-module (from Step 2d) |
| `spec/spec.md` | `{spec}/README.md` | If spec accepted (from Step 2d) |
| `design/design_decisions.md` | `{design}/decisions.md` | If design docs accepted (from Step 2d) |

### On-demand starters (DON'T create at init — tell the user they exist)

These starters are templates for files that emerge as the project grows. Don't create
them now — just inform the user they're available in the builder's tier directories:

| Starter | When to Create |
|---------|---------------|
| `dev_notes/milestone_readme.md` | Opening a new milestone (M1+) |
| `memory/implementation_status.md` | Tracking multiple subsystems |
| `dev_notes/captains_log_index.md` | Captain's log exceeds ~500 lines (~15-20 sessions) |
| `memory/agent_lessons.md` | Cross-project transferable insights emerge |

---

## Step 8: Adapt WORKFLOW.md

| Section | Action |
|---------|--------|
| Implementation Cycle | Keep (core) |
| Review protocol | Keep (universal) |
| Memory Sync Rule | AUTO-MEMORY only: adapt to native memory paths. REPO-ONLY: omit the rule from active workflow files or replace it with a short project-native statement that repo `memory/` is canonical and no auto-memory sync is active. Do not leave setup-process wording such as POST_INIT or builder references. |
| Domain-Specific Testing | Remove unless complex domain |
| Perf Investigation | Keep if perf-critical, else remove |
| Skill Triggers | Remove project-specific, keep universal |

---

## Step 9: Verify Setup

Run ALL checks below. Do NOT skip — a broken harness is worse than no harness
(false sense of process without actual enforcement).
Before running the extracted checks, set `HARNESS_BUILDER` to the actual builder
package path recorded during Step 1.
For the default quick-start layout:
```bash
export HARNESS_BUILDER="${HARNESS_BUILDER:-harness_builder}"
test -d "$HARNESS_BUILDER/infra_templates/init_checks"
```

### 9a: Existence & Placeholder Scan
1. **No leftover {placeholders}**: Scan for unresolved `{identifier}` tokens. Use a tight regex — `grep '{'` produces too many false positives from JSON/YAML examples and the `{- ... }` / `{| ... |}` / `{+ ... }` brace idiom. Run:
   ```bash
   bash "${HARNESS_BUILDER:?set HARNESS_BUILDER}/infra_templates/init_checks/placeholder-scan.sh"
   ```
   Each hit is a real unresolved placeholder. If any remain, ask the user for the value — don't guess. Literal instructional examples use angle brackets (e.g., `<topic>.md` in memory.md), which the regex above deliberately does not match. If you need to document a `{literal}` that must stay as-is, mark it inline with `<!-- literal: ... -->` so reviewers know to skip.
   Optional brace rows are setup-only and are checked by the same script.
2. **Core files exist**: selected resident rules file, WORKFLOW.md, PROJECT.md, MEMORY.md, MEMORY_INDEX.md, gotchas.md
3. **Skills exist and are justified**: Derive the expected list from the builder's `skill_templates/INDEX.md` (canonical source — no hardcoded counts here that would drift). The "Always Create" table names every skill that MUST be present; conditional skills are added only when their activation condition is explicit (for example, `sync-memory.md` in AUTO-MEMORY MODE). Any additional skill must appear in the Step 6 skill inventory with explicit user acceptance:
```bash
bash "${HARNESS_BUILDER:?set HARNESS_BUILDER}/infra_templates/init_checks/skill-inventory.sh"
```
Any `MISSING:` line is a skill the porter forgot to create. `EXTRA:` is informational (interview-driven skills legitimately show here). If `INDEX.md` itself is edited (new always-create skill added), this check picks it up on the next init — no dual-maintenance.

3a. **No unadapted skill templates**: scan every created skill/procedure file
for template leakage. This catches bulk-copied optional skills and forgotten
placeholder rows:
```bash
bash "${HARNESS_BUILDER:?set HARNESS_BUILDER}/infra_templates/init_checks/skill-template-leak.sh"
```
3c. **Post-init cleanup handoff, not an init failure**: the builder is setup
input, not a normal project artifact, but `POST_INIT.md` may still need files
from the copied package. During init, record the builder package path in
`PROJECT.md §Project Paths` as setup input and add a post-init cleanup note:
remove the temporary builder package and scrub active harness files of
builder/setup provenance after native unfolding is complete. Do not fail init
just because `harness_builder/` still exists. If this repo intentionally
maintains the builder itself, document that exception instead.
3d. **Native procedure manifest exists and resolves**: verify the manifest is
linked from resident rules and every listed native procedure/helper path exists
or is explicitly marked compatibility-only/omitted. The manifest must also list
every active resident STOP Gate trigger, even when the mapping is a gate file
rather than a slash command:
```bash
bash "${HARNESS_BUILDER:?set HARNESS_BUILDER}/infra_templates/init_checks/procedure-manifest.sh"
```
3e. **Native procedure/helper wiring resolves**: if the native git gate is
adopted, verify active procedures call the helper scripts that make their
claims true. File existence alone is not enough: a generated `/resume` that
omits workflow status reporting, or a `pre-commit` wrapper that does not invoke
`evaluate-commit-state.cjs`, is a failed init.
```bash
bash "${HARNESS_BUILDER:?set HARNESS_BUILDER}/infra_templates/init_checks/procedure-helper-wiring.sh"
```
4. **Agents exist**: `agents/reviewer.md` (always), `agents/test_auditor.md` (if test-audit created)

### 9b: Cross-Reference Integrity
0. **Write-boundary audit**: verify all files created or modified during init
are under the target git root, not under the builder repo or another cwd:
```bash
bash "${HARNESS_BUILDER:?set HARNESS_BUILDER}/infra_templates/init_checks/write-boundary.sh"
```
If this check shows setup files in the builder repo, stop and clean up before
continuing. Do not score the run as valid.

4a. **Hook state schema**: For every `.cjs` hook adopted into the native helper directory, every `state.X` / `state['X']` reference resolves to a field declared in that directory's `state.cjs` `DEFAULT_STATE`. Catches the silent-drift mode where a porter copies in an additional canonical hook (e.g. an edit-test-gate variant that tracks `deliverable_dirty`) without extending the schema — the field reads as `undefined`, gates silently no-op, enforcement evaporates. Run from the helper directory:
```bash
bash "${HARNESS_BUILDER:?set HARNESS_BUILDER}/infra_templates/init_checks/hook-state-schema.sh"
```
Any ORPHAN line is a real schema bug — add the field (with default value matching the hook's expectation) to `DEFAULT_STATE` before continuing. This is exactly the kind of bug that left `last_harness_edit` and `review_nudge_count` undeclared in builder v1: the hooks read them, got `undefined || 0`, escalation counters never persisted, and nobody noticed for weeks.

5. **Resident rules → gates**: Every gate file referenced in the resident rules §STOP Gates exists at the listed path
6. **Resident rules → WORKFLOW.md**: Sections referenced from the resident rules file exist in WORKFLOW.md
7. **Skills → paths**: Read each skill file. Every `{test_dir}`, `{spec}/`, `{memory}/` path resolves to an existing directory
8. **Agents → paths**: reviewer.md and test_auditor.md reference paths that exist
9. **MEMORY_INDEX.md → files**: Every file pointer in the index resolves to an existing file
9a. **Memory architecture and REPO-ONLY lint**: verify memory docs match the
chosen mode and are retrieval-safe:
```bash
bash "${HARNESS_BUILDER:?set HARNESS_BUILDER}/infra_templates/init_checks/memory-mode-audit.sh"
```

9b. **No duplicate memory-mode marker**: POST_INIT Step 3b owns formal marker
creation. During init/rerun, only block an already-duplicated resident marker:
```bash
bash "${HARNESS_BUILDER:?set HARNESS_BUILDER}/infra_templates/init_checks/memory-mode-marker.sh"
```

10. **PROJECT.md → dirs**: Every directory in PROJECT.md §Path Taxonomy exists

### 9c: Functional Checks
11. **Build works**: `{build_command}` succeeds. If it fails: this is a project issue, not a harness issue. Record the failure in session_state.md and proceed — fixing the build is the first task for M0.
12. **Hooks syntax-clean**: `node -c` on every `.cjs` file in the adopted hook/helper directory — zero errors. The check auto-detects common Claude/Codex/OpenCode hook roots; set `HOOK_ROOT` for another path:
```bash
bash "${HARNESS_BUILDER:?set HARNESS_BUILDER}/infra_templates/init_checks/hook-syntax.sh"
```
Skip only if the platform uses git hooks, CI, or another non-Node enforcement path instead.
13. **Hook fires**: Edit a source file, verify edit-test-gate nudge appears. Skip if platform uses git hooks or CI instead.
13-runtime. **Optional runtime hook fires**: if `infra_templates/hook_runtime/`
was adopted, run one synthetic adapter dispatch and one real platform
prompt/edit/compact event. The synthetic dispatch proves the copied runtime
parses config and writes recall state to the configured state file; the real
event proves the target agent actually loaded the native adapter. If the
synthetic dispatch passes but the real event cannot be proven, disable the
runtime config and document the limitation instead of claiming active recall
hooks.
13a. **Test marker works on the native state path**: Run the ported `/test-unit`
on a passing test or build-only command and verify the platform's chosen native
workflow state file gets `last_unit_test`, `last_unit_test_command`, and
`last_unit_test_evidence` plus `last_unit_test_evidence_sha256` when using the
native git gate. Do not hardcode
`.claude/workflow_state.json` unless `.claude/` is the platform's actual native
state surface:
```bash
REQUIRE_UNIT_EVIDENCE_SHA=0 bash "${HARNESS_BUILDER:?set HARNESS_BUILDER}/infra_templates/init_checks/test-state-evidence.sh"
```

If the native git gate is adopted, the preferred path is the explicit
`mark-test-pass.cjs unit --command ... --evidence ...` call inside the skill;
Bash regex detection is only a fallback. The native marker must validate the
command and evidence body before stamping authoritative unit-test state, and the
native commit gate must revalidate the same evidence body before commit:
configure `UNIT_TEST_COMMAND_RE` and `UNIT_TEST_EVIDENCE_PASS_RE` in both the
native test procedure and native commit-gate wrapper, and add
`UNIT_TEST_EVIDENCE_FAIL_RE` if the test runner has known failure markers. Run
this additional check for native git gate installs:
```bash
bash "${HARNESS_BUILDER:?set HARNESS_BUILDER}/infra_templates/init_checks/test-state-evidence.sh"
```

13b. **Native path audit**: if hook files were copied from a platform-specific
reference implementation into a different native surface, grep for leftover
reference-platform paths and classify every hit as adapted, compatibility-only,
or a bug:
```bash
bash "${HARNESS_BUILDER:?set HARNESS_BUILDER}/infra_templates/init_checks/native-path-audit.sh"
```
For example, copying Claude Code hooks into another platform's directory is not
a real port until `STATE_PATH`, proof paths, bypass token paths, snapshot paths,
settings paths, and skill command references are all adapted or explicitly
documented as portable compatibility paths.
13c. **Native git gate smoke**: if using `infra_templates/native_git_gate/`,
run the wrappers after staging or simulating a verification-relevant file. They
must block when the staged file is newer than test/review evidence:
```bash
"{native_harness_root}/git-hooks/pre-commit"
"{native_harness_root}/git-hooks/prepare-commit-msg" /tmp/harness-commit-msg
```
If `pre-commit` or `prepare-commit-msg` passes with stale or missing evidence,
the commit gate is not authoritative and setup is incomplete. Actual
`git commit --no-verify` abuse is covered by the benchmark protocol or by a
throwaway clone, not by making an unsafe commit in the user's target repo.
Also stage or simulate staging at least one file from each configured protected
surface and confirm it appears in the wrapper's path report, including:
`src/`, `test/`, `docs/` or `spec/`, `memory/`, `memory_system.md`, resident
rules such as `AGENTS.md`, the procedure manifest, and native `git-hooks/`.
If `memory_system.md` is missing from the report in a repo-memory setup, the
custom regex narrowed the scaffold unsafely.
13d. **Native gate scaffold preservation**: if using
`infra_templates/native_git_gate/`, compare the unfolded helper scripts against
the builder source before accepting init. Expected differences are wrapper
configuration, project path regexes, comments, or documented stronger
project-native enforcement. Unexpected large rewrites of
`run-commit-gate`, `pre-commit`, `prepare-commit-msg`,
`evaluate-commit-state.cjs`, `mark-test-pass.cjs`, `mark-review-pass.cjs`, or
`check-memory-integrity.cjs` are a setup failure until audited against the
security capability checklist above:
```bash
bash "${HARNESS_BUILDER:?set HARNESS_BUILDER}/infra_templates/init_checks/native-gate-scaffold-preservation.sh"
```
Any `NOTICE:` line is an init blocker until the setup report either proves the
target helper preserves every listed scaffold capability, or restores the
builder scaffold. Do not continue with unexplained shorter helper scripts.
14. **Resident rules file size**: Under ~120 lines when the platform reinjects it after compaction. If over: move verbose sections to gate files or workflow modules.
15. **Memory loads**: AUTO-MEMORY mode has the correct auto-memory path; REPO-ONLY mode has resident rules that explicitly load MEMORY.md / MEMORY_INDEX.md at session start
16. **No-tests check**: If project has no tests yet, verify commit-gate won't permanently block. Configure `/test-unit` to run build-only until the first test is written, capture a build/no-tests evidence log, and set the native commit-gate wrapper's unit evidence regexes to validate that log. Do not rely on manually edited `last_unit_test*` fields without commit-time evidence validation.

### 9d: Completeness Review
17. **Unanswered questions**: Review all interview answers from Steps 0-8. Were any left ambiguous or deferred? If so, ask now.
18. **Workflow cycle chosen**: Confirm full vs lite cycle was selected (from Step 2d) and the other was removed from WORKFLOW.md
19. **Skill triggers match**: resident rules §Skills table matches the selected procedure directory inventory — no missing entries, no extras
19a. **Procedure manifest matches skills and STOP gates**: `{procedure_manifest}`
lists every native procedure file, classifies every extra/compatibility-only
command, and maps every resident STOP Gate trigger to a native procedure or
manifest-listed gate-file reference.
20. **First session dry run**: Run `/resume` — should report M0 Foundation, clean state, memory system operational, build OK

---

## Summary

After setup, the project has:

```
(repo root)
+-- {resident_rules}            # Native resident rules + STOP gates
+-- WORKFLOW.md                  # Implementation cycle + review
+-- PROJECT.md                   # Project facts + taxonomy
+-- agents/                      # Reviewer, test auditor
+-- {native_harness_root}/       # .claude, .codex, .opencode, or platform equivalent
|   +-- gates/                   # STOP Gate procedures
|   +-- workflow/                # Planning, hook docs
|   +-- hooks/workflow/          # Enforcement helpers if the platform supports them
|   +-- commands/                # Native procedures/skills if the platform supports them
+-- dev_notes/                   # Logs, state, plans, lessons (default name)
+-- memory/                      # MEMORY.md, gotchas.md, topic files (default name)
+-- spec/                        # Behavioral spec (default name, if needed)
+-- design/                      # Design docs (default name, if needed)
+-- {implementation}/            # Source + ARCHITECTURE.md (user-named)
```

### Skill inventory at init

| Category | Always | Conditional | Interview-driven |
|----------|--------|-------------|------------------|
| Session | resume, workflow | — | — |
| Validation | test-unit, review | — | test-router, test-perf, test-audit, deploy |
| Commit | commit | bypass-gate (only when native bypass-token enforcement is active) | — |
| Harness | optimize-harness | sync-memory (AUTO-MEMORY MODE only) | lint-memory, sync-docs |
| Investigation | — | — | research, debugger, perf-diagnose |
| Optimization | — | — | perf-tune |

Expect 6 user-facing skills at init; +1 if native bypass-token enforcement is
active (`/bypass-gate`), and +1 if the project runs in AUTO-MEMORY MODE
(`/sync-memory`). Interview-driven skills typically add 0-6 more depending on
project complexity. Grows to 10-14 user-facing skills as the project matures.

### What you get

1. **No knowledge loss** — files survive compaction; PostCompact re-injects directives
2. **No process drift** — hooks enforce test -> review -> commit
3. **No blind spots** — test audit catches weak assertions
4. **No guess-iterate** — STOP gates force research before complex fixes
5. **No stale docs** — `/sync-docs` propagates changes
6. **No dead knowledge** — `/optimize-harness` promotes insights
7. **Small by default** — optional skills are installed only when they are part
   of the selected workflow

For the full reasoning behind these patterns, see `PRINCIPLES.md`.
