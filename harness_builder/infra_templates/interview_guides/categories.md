# Skill Category Interview Guide

Deep interview guidance for each skill category. Referenced by `harness-init.md` Step 6a.
Use these questions to determine which interview-driven skills a project needs.

harness-init.md Step 6a groups the interview-driven skill choices into 3
super-categories (VALIDATION, INVESTIGATION, OPTIMIZATION). This guide breaks
them into 6 finer-grained topics (TEST / DEPLOY / RESEARCH & DEBUG / PERF /
QUALITY / INFRASTRUCTURE) for the actual interview conversation.

**Note on always-create skills**: `/resume`, `/workflow`, `/test-unit`,
`/review`, `/commit`, `/bypass-gate`, and `/optimize-harness` don't need
interview categories — they're always created. However, during porting
of `/review`, ask: "Do you have a specific code review standard to follow? (link or
reference file)" — this gets set as `{review_standard_link_or_path}` in the review skill.

---

## Category 1: TEST — "How do you test this project?"

### Interview Questions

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

### Key Category Design Questions

- "What are the different SPEEDS at which you need feedback?" — this reveals natural category boundaries.
- "What's the most expensive mistake each category would catch?" — this justifies each category's existence.
- "Which categories must pass before others run?" — this reveals the dependency chain (typically: fast gate -> environment verify -> end-to-end -> perf -> stress).

Not every project needs all 5 levels. A small library might have only unit + integration.
A deployed service might have unit + contract + e2e + load. Let the user's actual feedback
needs drive the categories, not a predetermined list.

### Decision Matrix

Each category the user defines should become a **sub-skill** with its own TEST_PLAN.md,
following the same structure: what tests exist, how to run them, what "pass" means.

**Always create: `/test-unit`** — Read template: `skill_templates/test-unit/SKILL.md`. Port following Skill Porting Protocol.

**If multiple test categories: create `/test` router** — Read template: `skill_templates/test-router/SKILL.md`. Port following Skill Porting Protocol.

### Sub-skill Reference

| Sub-skill | Create When | Key Questions to Ask | Template |
|-----------|-------------|---------------------|----------|
| `/test-integration` | Remote/target test infra exists | Connection method? Deploy steps? Test binaries? | Procedure pattern |
| `/test-system` | End-to-end application tests exist | Which applications? Data files? Expected output? | Procedure pattern |
| `/test-perf` | Performance benchmarks established | Metric? Baseline? Regression threshold? Workloads? | `skill_templates/test-perf/SKILL.md` |
| `/test-stress` | Reliability/endurance testing needed | Modes? Duration? Acceptance criteria? | Procedure pattern |

### Sub-skill Structure

Each sub-skill follows the same structure:
1. **Step 1**: Deploy + verify (if remote — uses `/deploy` skill, runs verify_deploy gate)
2. **Step 2**: Read TEST_PLAN.md for available tests, run commands, acceptance criteria
3. **Step 3**: Execute tests with mandatory timestamped log capture
4. **Step 4**: Report pass/fail against acceptance criteria

Each sub-skill should include a `TEST_PLAN.md` in its test directory — the skill
references the plan, not individual tests. This decouples test inventory from the skill.

---

## Category 2: DEPLOY — "How do you deploy to your target environment?"

> Deploy is part of the **validation** skill category (`skill_templates/deploy/SKILL.md`).
> It's a separate interview topic because deployment setup has its own questions.

### Interview Questions

1. **Where does code run?** (same machine / remote SSH / Docker container / k8s / CI runner)
2. **Is the build architecture the same?** (x86->x86, or cross-compile like x86->aarch64?)
3. **What are the deploy steps?** (copy binary? package source + remote build? container image?)
4. **How do you verify deployment?** (version banner? smoke test? library check?)

Skip this category if tests run locally only (answer to Test Q4 = local only).

**Create: `/deploy`** — Read template: `skill_templates/deploy/SKILL.md`. Port following Skill Porting Protocol.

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

### Remote Workspace Design Principles

- **Mirror repo structure on remote** — if repo has `test/unit/` and `test/perf/`,
  the remote should have `bin/unit/` and `bin/perf/`. Reduces confusion.
- **Config separates environment from methodology** — connection details (SSH host,
  Docker container, install paths) go in a config file. Methodology (build steps,
  verification logic) stays in the skill. When the environment changes, only config
  changes — skills stay stable.
- **Log naming convention** — `{category}/{test}_{variant}_{timestamp}.log`.
  Without a convention, logs become unsearchable within a week.

### Additional Remote Questions

- "What's your remote workspace root?"
- "Is build architecture the same as target?" (if no -> package source + remote build flow)
- "How many people/agents share this workspace?" (affects permissions, isolation)

---

## Category 3: RESEARCH & DEBUG — "How do you investigate and debug?"

### Interview Questions

1. Do you have **reference/production code** to compare against? (code search tools, local RAG, etc.)
2. Do you have **domain knowledge docs** (spec, reference code, API docs, design docs)?
3. Do failures involve **platform/external systems** that need domain-specific research?
4. Do you have **debugging/tracing tools**? (profilers, API intercept, log analyzers — may become a project-specific skill)
5. What are the **common failure categories**? (hang, crash, wrong result, performance)

### Decision Matrix

| Skill | Create When | Template |
|-------|-------------|----------|
| `/research` | Reference code or complex domain | `skill_templates/research/SKILL.md` |
| `/debugger` | Yes to Q3 (domain-specific failure investigation) | `skill_templates/debugger/SKILL.md` |

Port all following Skill Porting Protocol.

### Design Guidance

**`/research`** — The key insight: research requires structure. Without a skill, the agent
runs ad-hoc queries (broad dumps, unfocused web searches), drowns in data, and doesn't
save findings incrementally. The `/research` skill makes investigation STRUCTURAL:
narrow queries, one symbol at a time, write findings to evidence file after every
2-3 calls.

**`/debugger`** — When a domain-specific failure occurs (external system, platform issue),
the instinct is to fix immediately. This leads to guess->fail->guess->fail cycles.
`/debugger` loads domain-specific knowledge FIRST and uses `/research` for the
investigation step.

---

## Category 4: PERF — "Do you have performance requirements?"

### Interview Questions

1. What is your **single key metric**? (latency ms, throughput ops/s, memory MB, build time s)
2. How do you **measure** it? (benchmark binary, profiler, timing harness)
3. Do you need **root-cause diagnosis** (why is it slow) or **rapid optimization** (make it faster)?
4. What's the **regression threshold**? (e.g., no more than 5% slower than baseline)
5. What's your **baseline**? (previous build, reference implementation, published number)
6. How often should the **perf gate run**? (every commit? only runtime source changes? milestone only?)

### Decision Matrix

| Skill | Create When | Template |
|-------|-------------|----------|
| `/perf-diagnose` | Yes to Q3 "diagnosis" | `skill_templates/perf-diagnose/SKILL.md` |
| `/perf-tune` | Yes to Q3 "optimization" | `skill_templates/perf-tune/SKILL.md` |
| `/test-perf` | Project has a regression threshold | `skill_templates/test-perf/SKILL.md` |

Port all following Skill Porting Protocol.

### Design Guidance

The regression gate (`/test-perf`) is DISTINCT from `/perf-diagnose` (investigation)
and `/perf-tune` (optimization). It answers: "Did this change make things worse?" —
not "Why is it slow?"

`/perf-tune` is inspired by Karpathy's autoresearch — autonomous LLM-driven optimization loop.

---

## Category 5: QUALITY — "How do you assure test quality?"

The agent writes tests — but who reviews the tests? Tests with weak assertions,
tautological checks, or missing coverage gaps can give false confidence. Test auditing
is the answer: independent review of test CODE (not runtime code).

### Interview Questions

1. Do you have **multiple test categories** that accumulate over time?
2. Do tests run on a **remote/target environment** with output logs?
3. Is there a **spec** that defines what SHOULD be tested?
4. Will the **same agent** that writes the tests also audit them?

### Decision Matrix

| Skill | Create When | Template |
|-------|-------------|----------|
| `/test-audit` | Yes to Q1-Q3 | `skill_templates/test-audit/SKILL.md` |

Port following Skill Porting Protocol.

### Design Guidance

**Critical principle**: The agent that WROTE the tests MUST NOT audit them inline.
This is context pollution — the author's assumptions carry forward and blind them to
gaps. All audit work runs via **isolated subagents** (or separate sessions/conversations).

**Agent definition**: Create `agents/test_auditor.md` with the auditor role prompt.
This is loaded by subagents performing the audit — it gives them the review criteria,
severity guide, and project context loading instructions.

---

## Category 6: INFRASTRUCTURE — Test Plans, Log Capture, and Verification Gates

These aren't skills — they're structural patterns that make test infrastructure reliable.

### TEST_PLAN.md per Category

Each test directory owns a `TEST_PLAN.md` file. Skills reference the plan, not individual
tests. This decouples test inventory from skill logic.

See `test/test_plan.md` for the full starter template. Key sections:
Available Tests (inventory table), Prerequisites, How to Run, Acceptance Criteria, Baselines
(for perf categories), and Adding a New Test.

### Log Capture (Audit Trail)

Every remote test execution MUST capture output to a timestamped log file. This is a
hard requirement for third-party audit.

```bash
# Pattern: metadata header + captured output
LOG=$LOGS_DIR/<category>/<test>_<variant>_$(date +%Y%m%d_%H%M%S).log
{ echo "=== Test: <name> | Variant: <variant> | $(date -Iseconds) ==="; \
  <test_command>; } 2>&1 | tee $LOG
```

### Deployment Verification Gate

Before ANY test on a target environment, verify the correct build is loaded. Without
this, tests silently run against the wrong build.

**Verification checklist:**
1. **Architecture**: Right platform? (e.g., aarch64 vs x86_64)
2. **Identity**: Our build, not stock/stale? (marker symbol, version banner)
3. **Resolution**: Linker resolves to our directory, not system default?
4. **Freshness**: Built this session? (timestamp in banner or file)

Create a `verify_deploy.sh` script that checks all points and BLOCKS tests if any fail.

---

## After Category Walk-Through

For each skill created:
1. Write the skill file to the selected native procedure directory (`{procedure_dir}/{skill-name}.md`)
2. Add to the resident rules file Skills table: `| {trigger} | /{skill-name} |`
3. Add to MEMORY_INDEX.md retrieval index if the skill has domain knowledge prerequisites

## On-Demand Skills (don't create at init)

These emerge from project needs. Create when a manual workflow is repeated 3+ times.
Use the same category templates above — the pattern and questions are the same,
just triggered by project evolution rather than init.

Rule of thumb: if you catch yourself doing the same 5+ steps manually for the 3rd time,
that's a skill waiting to be created.
