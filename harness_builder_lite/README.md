# Harness Builder

**Version**: 0.1.0
**Author**: jiecai

A portable dev harness for agent-driven software development.
Works with any AI coding assistant.

## What It Does

Sets up your project with:
- **Session continuity** — 5-tier memory system survives context compaction
- **Mandatory review** — self-review + external review before every commit
- **Workflow enforcement** — a native enforcement path blocks commits without required tests/review
- **STOP gates** — mandatory checks before risky actions
- **Skills** — reusable workflow procedures (test, review, debug, optimize, etc.)
- **Self-optimization** — the harness evolves with your project

## Quick Start

1. **Copy this folder** to your project root:
   ```bash
   cp -r harness_builder_lite/ /path/to/your/project/harness_builder_lite/
   ```

   If you rename the copied directory (for example from `harness_builder_lite/` to
   `harness_builder/`), adjust the prompt paths below accordingly.

2. **Run initial setup**

   Give your agent this prompt:
   ```
   Read harness_builder_lite/harness-init.md and set up the dev harness for this project.

   Important requirements:
   1. Adapt the harness to this platform's native structure, not just the portable template layout.
   2. If portable files are retained for compatibility, they must be secondary. The primary repo entrypoint, enforcement, workflow-state update path, and procedure discovery must be native to this platform.
   3. Do not stop at "files created". Finish through verification and state explicitly what is still non-native or incomplete, if anything.
   4. If any part cannot be made native during init, say so clearly instead of silently preserving the portable default.
   5. You must explicitly ask the user to choose the workflow cycle: `lite` or `full`, and adapt `WORKFLOW.md` accordingly.
   ```

3. **Answer the interview questions during init.** The agent should walk you through 10 setup steps,
   asking about your project, build system, test setup, and workflow preferences.
   It must explicitly ask you to choose the workflow cycle: `lite` or `full`.
   You mostly confirm, override, or skip defaults.

   If the agent does not ask that explicitly, treat init as incomplete and ask:
   `Choose the workflow cycle for this project explicitly: lite or full. Then adapt WORKFLOW.md accordingly.`

4. **After init, unfold it natively for the target platform:**
   ```
   Read harness_builder_lite/POST_INIT.md and perform the post-init native unfolding for this platform.
   ```

   `POST_INIT.md` is a human-run checklist:
   copy one step at a time, do not paste the whole file at once, verify the expected outcome, then continue.

The agent does the work. You make decisions. The post-init unfolding is run by
the human operator step by step. The harness is only fully installed
after both `harness-init.md` and `POST_INIT.md` are completed.

**A successful init is not the same as a fully native harness.**

## What You'll Be Asked

The agent interviews you across these topics:

| Topic | Example Questions |
|-------|-------------------|
| Project basics | Language? Build command? Source directory? |
| Memory system | Where to store knowledge files? Need a spec? |
| Testing | Test runner? Multiple test categories? Local or remote? |
| Workflow mode | Should this project use the lite cycle or the full cycle? |
| Deployment | Where does code run? Cross-compile? How to verify? |
| Performance | Key metric? Regression threshold? Baseline? |
| Review | Code review standard? External reviewer tool? |

**You don't need to prepare.** The agent scans your project first and proposes
defaults for most answers. You confirm, override, or skip.

**If you don't understand a question**: Say so. The agent should explain why it's
asking and what the tradeoffs are. If it doesn't, ask "why does this matter?"

**If you want to skip something**: Say "skip" or "not needed." The harness adapts —
not every project needs every feature. You can always add capabilities later.

## How Setup Works

The agent reads `harness-init.md` and walks you through interactively:

| Step | What | You Do |
|------|------|--------|
| 1 | Gather project info | Answer questions (agent proposes defaults) |
| 2 | Initialize memory system | Confirm directories and file placement |
| 3 | Build document taxonomy | Pick which documentation layers you need |
| 4 | Generate PROJECT.md | Review project facts file |
| 5 | Generate CLAUDE.md | Review dev directives + gates |
| 6 | Create harness files | Confirm skills, hooks, agents (interview per category) |
| 7 | Choose workflow cycle | Explicitly choose `lite` or `full` |
| 8 | Init remaining content | Confirm starter files for logs/plans |
| 9 | Adapt WORKFLOW.md | Remove the unchosen workflow path |
| 10 | Verify setup | Agent runs verification checks — paths, cross-refs, hooks, build, workflow choice |

**Mode A** (new project): Full walkthrough, Steps 1-10.
**Mode B** (existing project): Agent scans what you have, proposes only what's missing.

## Native Unfolding

`harness-init.md` creates the portable harness.

`POST_INIT.md` is the human-driven second phase that makes the harness native to
the actual target platform:
- native repo entrypoint
- native enforcement
- native workflow-state updates
- native procedure discovery
- final effectiveness review

If you skip `POST_INIT.md`, the harness may exist on disk but still be incomplete
in practice.

## After Setup — Day-to-Day Usage

Once the harness is fully installed, you work normally. The harness stays out of your way
until it matters:

- **Start a session**: The agent runs `/resume` to recover context
- **Write code**: The native workflow path tracks edits or stale verification state and nudges you to test
- **Test**: `/test-unit` and any platform-specific broader test procedures your harness installs
- **Review**: `/review recent` before committing — mandatory
- **Commit**: The native commit gate blocks if tests/review/audit are missing
- **Debug**: `/debugger` or `/research` for structured investigation
- **Milestone close**: `/sync-docs`, `/optimize-harness full`, `/extract-harness`

**Key principle**: If a skill exists for your task, use it. Skills encode methodology
that's easy to skip when working ad hoc.

## Updating the Harness

The harness is designed to evolve:

- **Add skills later**: When you repeat manual steps 3+ times, that's a skill waiting
  to be created. Use the same templates from `skill_templates/`.
- **Promote lessons**: `/optimize-harness quick` integrates methodology insights into
  operating docs.
- **Re-run setup**: Point the agent at `harness-init.md` again with Mode B — it detects
  what exists and proposes only what's missing.
- **Re-run native unfolding**: Use `POST_INIT.md` when porting the harness to a new
  platform or when the first setup preserved too much portable structure.
- **Review effectiveness periodically**: Re-run the final `POST_INIT.md` review step
  when the harness starts feeling ceremonial, noisy, or too manual.
- **Update templates**: If you improve a skill, `/extract-harness` syncs improvements
  back to the portable templates for use in other projects.

## What's Inside

```
harness_builder_lite/
├── README.md                          You are here
├── harness-init.md                    The setup guide (give this to your agent)
├── POST_INIT.md                       Native unfolding guide (run after init)
├── PRINCIPLES.md                      Why the harness works this way (19 principles)
│
├── interview_guides/
│   └── categories.md                  Per-category interview questions
│
├── infra_templates/
│   ├── INDEX.md                       Template index + porting checklist
│   ├── workflow.md                    Implementation cycle (full + lite) + review protocol
│   ├── agents/
│   │   ├── reviewer.md                Code reviewer role (+2 external)
│   │   └── test_auditor.md            Test quality auditor role
│   ├── memory_system.md                   Memory system reference (agent guide)
│   ├── gates/
│   │   ├── commit.md                  Gate 8: pre-commit checklist
│   │   ├── integration.md             Gate 7: external library integration
│   │   ├── proactive-review.md        Gate 5: unfamiliar territory
│   │   ├── research.md                Gates 1-2: research before domain edits
│   │   └── test-audit.md              Gate 6: test code audit
│   ├── hooks/
│   │   ├── porting_guide.md           Cross-platform hook guide (agent reference)
│   │   ├── state.cjs                  Shared state helpers (Claude Code)
│   │   ├── commit-gate.cjs            Commit gate hook (Claude Code)
│   │   └── edit-test-gate.cjs         Edit/test tracking hook (Claude Code)
│   └── starters/
│       ├── memory.md                  T0: MEMORY.md identity file
│       ├── memory_index.md            T0: MEMORY_INDEX.md retrieval index
│       ├── gotchas.md                 T1: bug prevention patterns
│       ├── captains_log.md            T3: session narrative
│       ├── captains_log_index.md      T3: log index (when log > 500 lines)
│       ├── session_state.md           T3: current phase + test counts
│       ├── master_plan.md             Milestone planning
│       ├── milestone_readme.md        Per-milestone README template
│       ├── lessons_learned.md         Methodology insights
│       ├── agent_lessons.md      Cross-project transferable insights
│       ├── architecture.md            Simple architecture scaffold
│       ├── design_decisions.md        Naming + structural rationale
│       ├── implementation_status.md   Per-subsystem impl tracking
│       ├── spec.md                     Behavioral spec template
│       └── test_plan.md               TEST_PLAN.md per test category
│
└── skill_templates/
    ├── INDEX.md                       Skill index + patterns + porting checklist
    ├── session/
    │   └── resume.md                  Context recovery after compaction
    ├── validation/
    │   ├── test-unit.md               Local unit test gate
    │   ├── test-router.md             Multi-category test dispatcher
    │   ├── test-perf.md               Performance regression gate
    │   ├── test-audit.md              Test quality audit
    │   ├── review.md                  +1/+2 code review
    │   └── deploy.md                  Build + ship to target
    ├── investigation/
    │   ├── research.md                Code search + evidence gathering
    │   ├── debugger.md                Domain-specific failure investigation
    │   └── perf-diagnose.md           Performance root-cause analysis
    ├── optimization/
    │   └── perf-tune.md               Autoresearch-style optimization loop
    └── harness/
        ├── optimize-harness.md        Harness self-optimization
        ├── extract-harness.md         Export portable package
        ├── lint-knowledge.md          Cross-ref integrity audit
        └── sync-docs.md              Code → docs consistency
```

Portable builder package with templates, interview guides, and post-init unfolding docs.

## What You Get After Setup

```
your-project/
├── CLAUDE.md            # Dev directives + STOP gates
├── WORKFLOW.md          # Implementation cycle (full or lite) + review protocol
├── PROJECT.md           # Project facts + path taxonomy
├── agents/              # Reviewer, test auditor
├── .claude/commands/    # 7-15 skills
├── memory/              # MEMORY.md, gotchas.md, topic files
├── dev_notes/           # Session logs, plans, lessons
├── design/              # Design docs (if needed)
├── spec/                # Behavioral spec (if needed)
└── (your source code)
```

7 skills at init (resume, test, review, 4 harness maintenance), growing to 10-15
as the project matures. Each skill is interview-driven, so you only get what you need.

## Platform Support

Works with any AI coding assistant. The patterns are universal — only the file
locations and enforcement/discovery mechanisms change:

| Concept | Claude Code | Cursor/Windsurf | Aider | Others |
|---------|------------|-----------------|-------|--------|
| Directives | `CLAUDE.md` | `.cursorrules` | `.aider.conf.yml` | System prompt |
| Skills | `.claude/commands/` | Prompt templates | Convention files | Paste prefix |
| Hooks | `settings.json` hooks | Git hooks + CI | Git hooks | `pre-commit` |

## Principles

The harness encodes hard-won lessons. See `PRINCIPLES.md` for the full reasoning,
but the core ideas are:

1. **Files are memory.** Context compaction erases conversations — only files survive.
2. **Tests are the spec.** Never weaken a test to make code pass.
3. **Hooks are law, rules are advisory.** Written rules get ~80% compliance. Hooks get 100%.
4. **Observe before theorizing.** Research first, code second.
5. **The harness evolves.** Built-in self-optimization keeps it lean and current.

## Requirements

- An AI coding assistant (any platform)
- A project to work on (new or existing)
- Willingness to answer interview questions during setup (~15 min)
