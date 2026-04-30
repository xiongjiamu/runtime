# Additional Hook Patterns — When to Add, How to Wire

The builder ships with a curated baseline of hooks that apply to almost any
project: state tracking, commit-gate, edit-test-gate, review-gate,
skill-presence-block, plan-sync-gate, pre-compact-save, skill-presence-nudge.
These are the universal
patterns — most projects benefit from all of them.

Beyond the baseline, a mature harness typically grows 5–10 more gates over
time, each tied to a specific kind of mistake the agent kept making. Add
them only when the corresponding mistake actually shows up in your project.
Generic hooks for problems you don't have are noise — they fire on irrelevant
state, train the agent to dismiss hook output, and weaken the gates that DO
matter.

This document catalogs additional hook patterns that proved valuable in the
reference harness, with decision criteria for when to add each one.

---

## audit-gate — test-quality audit pending

**What it tracks**: when remote tests run or test code is modified, set a
debt flag (`remote_test_pending_audit` or `test_code_pending_audit`). The
debt is paid by `/test-audit logs` (for log-side audit) or
`/test-audit review` (for code-side audit). Commit-gate refuses to commit
while either flag is true.

**Why it exists**: "ran the tests, they passed" is not enough — passing
tests can still be wrong tests (testing the wrong thing, missing edge cases,
or running against a stale binary). The audit is the catch.

**Add when**: your project has a meaningful distinction between "tests ran"
and "tests are trustworthy" — typically when remote/integration tests run
on a different environment than the unit tests, or when test code is
modified frequently enough that quality drift is a real risk.

**Skip when**: you only have local unit tests with simple assertions and the
test code is rarely modified.

**Wiring**: PostToolUse Bash + Skill events. Set debt flags after detection;
clear them when `/test-audit` runs.

---

## deploy-gate — fresh deployment required

**What it tracks**: when remote source changes, set `deploy_dirty`. Refuse
remote test commands if `deploy_dirty` is true and the runtime hasn't been
re-deployed.

**Why it exists**: stale deployments are the #1 source of "wrong" remote
test results that look right. The agent edits, forgets to redeploy, runs
the test against the OLD binary, sees the old behavior, and concludes the
edit didn't work.

**Add when**: your project deploys a built artifact to a remote target
(SSH, container, VM) before testing. The gate is most valuable when the
build–deploy–test cycle is non-trivial (multiple files, native arch
mismatch between dev and target, etc.).

**Skip when**: dev = test machine (no deployment step).

**Wiring**: PostToolUse Edit/Write to source paths sets `deploy_dirty`;
PreToolUse Bash checks for remote-test patterns and blocks unless a fresh
deploy timestamp clears the dirty bit.

---

## design-gate — plan grounding required

**What it tracks**: first Edit/Write to invariant-bearing source under a
plan must cite the relevant spec sections in the plan README.

**Why it exists**: implementation-without-grounding is how invariants get
silently broken. Forcing the plan to cite the contracts it touches makes
the violation visible at plan-time, before code lands.

**Add when**: your project has a written spec layer (e.g., `spec/`) that
codifies invariants the agent is expected to preserve. Without a spec
layer, this gate has nothing to check.

**Skip when**: the project doesn't have a separate spec layer — the code
itself is the spec.

**Wiring**: PreToolUse Edit/Write to guarded source paths. Read the active
plan README; check for citation keywords (`§`, `Cites:`, `Decisions
justified`); deny if absent and the plan didn't mark itself trivial.

---

## investigation-gate — stop-and-document after N failed hypotheses

**What it tracks**: a failure counter that increments per "tried X, didn't
work" iteration on the same investigation. When the count crosses a
threshold (typically 3), require the agent to write a `gate_evidence/<topic>.md`
file documenting tested hypotheses, remaining search space, and a focused
question — then escalate (fresh subagent, /resume, or user).

**Why it exists**: same approach with minor variations is the most common
waste pattern. Without a structural circuit-breaker, the agent will retry
the same hypothesis 8–12 times before stepping back. The accumulated
context can BE the problem.

**Add when**: you observe the agent burning multi-hour sessions on dead-end
hypothesis chains. This is most common in deep-systems work (HW,
distributed, kernel) where each attempt has a long round-trip.

**Skip when**: tasks are short (< 30 min) and failure modes are obvious.

**Wiring**: PostToolUse on test/build commands — increment counter on
non-zero exit, reset on success. PreToolUse blocks further edits when the
counter exceeds threshold without an evidence file written.

---

## memory-sync-gate — auto-memory ↔ repo drift detection

**What it tracks**: when a T1 memory file is edited, check that the
auto-memory and repo `memory/` copies are in sync per the canonical-ownership
rules from `memory_system.md §Canonical-Ownership Rule`.

**Why it exists**: memory split between auto-canonical (identity, feedback)
and repo-canonical (domain T1) is invisible — the agent edits the wrong
copy, the next sync overwrites it, the edit is silently lost.

**Add when**: AUTO-MEMORY MODE is in use (the platform supports persistent
auto-memory AND your project has adopted the dual-canonical split). On
REPO-ONLY platforms this gate is a no-op.

**Skip when**: REPO-ONLY MODE — the repo is the sole source of truth and
there's no second canonical location to drift against.

**Wiring**: PostToolUse Edit/Write on memory paths. Compare file contents
between auto and repo paths; warn (don't block) on detected drift; suggest
running `/sync-memory`.

---

## perf-gate — perf confirmation required after runtime source edit

**What it tracks**: when performance-critical source changes,
`perf_source_dirty` is set. Commit-gate blocks commit until `/test-perf
confirm` runs and clears the flag (or a `perf` bypass token covers it).

**Why it exists**: perf regressions are easy to introduce, hard to detect
in unit tests, and expensive to find weeks later. Forcing a perf-confirm
gate at commit-time catches regressions before they ship.

**Add when**: your project has measured performance baselines AND a
benchmark workflow that produces a pass/fail signal against those baselines.
Without baselines, the gate has nothing to compare against.

**Skip when**: your project doesn't have perf-critical code paths or
formal baselines.

**Wiring**: PostToolUse Edit/Write on perf-critical source paths sets the
dirty flag. PreToolUse on Bash `git commit` checks the flag (handled by
commit-gate; this is a debt-source, not a separate gate).

---

## recall-gate — push-based memory recall on triggers

**What it tracks**: certain conversation patterns (specific keywords,
unfamiliar subsystem mentions) should auto-trigger a memory recall — load
the relevant T1/T2 file into context, BEFORE the agent has a chance to
forget to look.

**Why it exists**: pull-based recall (agent decides to look) misses the
cases where the agent doesn't know what it doesn't know. Push-based recall
catches "you're about to enter <topic>, here's the load-bearing knowledge".

**Add when**: your project has well-defined topic boundaries with
correspondingly well-organized memory files, AND you observe the agent
repeatedly missing knowledge that exists in memory but wasn't loaded.

**Skip when**: your memory tier isn't large/organized enough to make
push-based recall meaningful — the noise outweighs the signal.

**Wiring**: UserPromptSubmit. Match prompt against trigger keywords;
load the matching memory file as additionalContext.

---

## research-gate — research before HW/driver/spec-cited code

**What it tracks**: edits to certain "you must look up authoritative
behavior before changing this" paths require a recent reference read in the
session — production source, vendor docs, or a spec file with the
relevant invariant.

**Why it exists**: HW/driver/protocol code has external sources of truth
(vendor docs, reference impls). Editing without consulting them produces
subtle wrong-but-passing-tests bugs that are extremely hard to debug.

**Add when**: your project interfaces with hardware, vendor SDKs, or any
external system whose behavior is documented but not obvious from source
inspection alone.

**Skip when**: pure application code with no external authority — reading
the existing source IS the research.

**Wiring**: PostToolUse Read tracks reads to authoritative sources
(production code, vendor includes, spec files). PreToolUse Edit on
guarded paths blocks unless a relevant read happened in the session.

---

## How to Add a New Hook

1. **Identify the mistake.** Don't add a gate for a hypothetical problem.
   Wait until you observe the same mistake category 3+ times in different
   sessions.
2. **Pick the smallest enforcement that catches it.** Often a written rule
   in CLAUDE.md is enough; only escalate to a hook if the written rule is
   structurally bypassable.
3. **Test before wiring.** Run `node -c hook.cjs` for syntax, then a
   functional test by piping a representative event JSON to it.
4. **Wire in `.claude/settings.json`.** Choose the right event
   (PreToolUse / PostToolUse / UserPromptSubmit / PreCompact / PostCompact).
5. **Document in `additional_patterns.md`** so future maintainers (or
   forks) know why the gate exists.

A hook is a permanent attentional cost. Add deliberately, remove when the
underlying mistake stops appearing.
