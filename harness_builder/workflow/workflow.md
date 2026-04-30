<!--
Starter Template: WORKFLOW.md

PORTING INSTRUCTIONS:
1. Replace ALL {placeholder} variables.
2. Choose Full or Lite cycle based on Step 2d (spec accepted?).
   - Delete the cycle track that doesn't apply.
3. Remove sections that don't apply (e.g., PERF-CONFIRM if not perf-critical).
4. Adapt skill triggers table to your actual skills.
5. Adapt memory sync path.

This template is NOT ready to use as-is. It must be adapted.
-->

# {project_name} — Workflow

## Implementation Cycle

Every code change follows this cycle. No shortcuts — "just mechanical" is not an exemption.

Two tracks based on whether the project maintains a spec (decided in harness-init Step 2d):

### Full Cycle (projects with spec)

```
SPEC-READ → TEST-READ → MEMORY-LOOKUP → FACT-CHECK → SPEC-CORRECT → [DESIGN] → TEST-WRITE (RED) → IMPLEMENT (GREEN) → TEST-RUN → REVIEW → [PERF-CONFIRM] → SPEC-UPDATE → KNOWLEDGE-CAPTURE
```

1. **SPEC-READ**: Read spec for the area you're changing
2. **TEST-READ**: Read existing tests — tests are the spec
3. **MEMORY-LOOKUP**: Scan `{memory}/MEMORY_INDEX.md` for matching feature, path, or behavior cues; read only matching memory pointers. In your completion, name the matched memory pointer or say no durable memory matched.
4. **FACT-CHECK**: Does the spec match the code? Does the code match the tests?
5. **SPEC-CORRECT**: Fix spec inconsistencies before coding
6. **DESIGN** (if complex): New subsystem or mechanism with invariants? Write a design doc in `{design}/` BEFORE coding. Captures: invariants, alternatives considered, rationale. Skip for simple changes.
7. **TEST-WRITE (RED)**: Write a failing test that defines the new behavior. If you can't write the test, you don't understand the requirement — go back to SPEC-CORRECT. For refactors: skip (existing tests ARE the spec). For bug fixes: the reproducer IS the RED test.
8. **IMPLEMENT (GREEN)**: Write the code until the RED test passes
9. **TEST-RUN**: Run full test suite — unit first, then integration/system as appropriate
10. **REVIEW**: Invoke `/review recent` — +1 subagent + +2 external, multi-round
11. **PERF-CONFIRM** (if perf-critical): Run `/test-perf`
12. **SPEC-UPDATE**: Update spec to reflect the change
13. **KNOWLEDGE-CAPTURE**: Write what you learned (see §Knowledge Capture below)

### Lite Cycle (projects without spec)

```
READ → MEMORY-LOOKUP → [DESIGN] → TEST-WRITE (RED) → IMPLEMENT (GREEN) → TEST-RUN → REVIEW → [PERF-CONFIRM] → KNOWLEDGE-CAPTURE
```

1. **READ**: Read existing code and tests for the area you're changing — understand before modifying
2. **MEMORY-LOOKUP**: Scan `{memory}/MEMORY_INDEX.md` for matching feature, path, or behavior cues; read only matching memory pointers. In your completion, name the matched memory pointer or say no durable memory matched.
3. **DESIGN** (if complex): New subsystem or mechanism with invariants? Write a design doc in `{design}/` BEFORE coding. Skip for simple changes.
4. **TEST-WRITE (RED)**: Write a failing test that defines the new behavior. For refactors: skip (existing tests ARE the spec). For bug fixes: the reproducer IS the RED test.
5. **IMPLEMENT (GREEN)**: Write the code until the RED test passes
6. **TEST-RUN**: Run full test suite — unit first, then integration/system as appropriate
7. **REVIEW**: Invoke `/review recent` — +1 subagent + +2 external, multi-round
8. **PERF-CONFIRM** (if perf-critical): Run `/test-perf`
9. **KNOWLEDGE-CAPTURE**: Write what you learned (see §Knowledge Capture below)

### Principles

1. **Understanding > Speed** — Read and understand before changing
2. **Tests are the spec** — Don't weaken or remove existing tests to make code pass. Write NEW tests for new behavior (TEST-WRITE).
3. **No errors left behind** — ALL warnings, diagnostics, and test failures fixed
4. **Multi-round by default** — Reviews and audits loop until 0 new findings or 5 rounds
5. **Save everything** — Not written to file = never happened

## Knowledge Capture

Every cycle iteration is a learning opportunity. KNOWLEDGE-CAPTURE runs after
REVIEW (or PERF-CONFIRM if present). Skip if nothing was learned — but check
the triggers below before skipping.

| Trigger | What to write | Where |
|---------|--------------|-------|
| Bug required >1 attempt to fix | Bug pattern + prevention rule | `{memory}/gotchas.md` |
| Platform/framework surprised you | Observed behavior + evidence | `{memory}/gotchas.md` or emergent T1 file |
| Found a workflow/process improvement | Methodology insight | `{memory}/lessons_learned.md` |
| User gave a standing preference/directive or corrected your approach | Behavioral feedback | `feedback_*.md` (auto-memory if available) |
| Discovered undocumented API/behavior | Platform fact | Emergent T1 file (e.g., `{memory}/hardware.md`) |
| Review found a pattern worth preventing | Prevention rule | `{memory}/gotchas.md` |
| Fix revealed a spec error | Corrected spec section | `{spec}/` (correct the spec, then index) |

**Format**: Each entry is self-contained — symptom, root cause, prevention rule.
Future sessions load these files cold; don't reference conversation context.

**Index**: After writing a new memory file or adding a new topic to an existing
one, add a retrieval entry to `MEMORY_INDEX.md` (on its canonical side — see
§5 below) so recall can find it. Unindexed knowledge is invisible to
future sessions.

**Where to write** — consult `{memory}/architecture.md` (the memory blueprint):
- **§5 canonical-side table** determines which side to write to. `feedback_*.md`
  and `MEMORY.md` → auto-memory (if available). Everything else → `{memory}/` (repo).
  The sync hook mirrors canonical → non-canonical automatically.
- **§4 naming contracts** determine how the file gets wired into retrieval.
  Prefix-named files (`feedback_*`) auto-enlist. Literal-path files (`gotchas.md`)
  are already wired. Ad-hoc files need an explicit MEMORY_INDEX.md entry.
- **§3 canonical layout** — all memory lives flat in `{memory}/` (no subdirs
  except the `memory_clusters/` allow-list).
- **REPO-ONLY mode** (no auto-memory): all writes go to `{memory}/`. No sync needed.
- **Always update `MEMORY_INDEX.md`** after creating a new file or topic — on its
  canonical side (`MEMORY_INDEX.md` is auto-canonical in AUTO-MEMORY mode; write
  to auto-memory, sync mirrors to repo. In REPO-ONLY mode, write to `{memory}/`).

**Not captured here**: One-time fix details (those live in the commit message),
conversation-specific context (ephemeral), or things already obvious from the
code (redundant).

## Skill Triggers

| Trigger | Invoke |
|---------|--------|
| Session start / compaction | `/resume` |
| Source files edited | `/test-unit` (or `/test unit` once `test-router` exists) |
| Feature/milestone complete | `/review <scope>` |
| Docs may be stale | `/sync-docs [mode]` |
| Session start / milestone close | `/optimize-harness quick\|full` |
{add project-specific skill triggers here}

## REVIEW Protocol

**REVIEW = automatic after TEST-RUN.** Invoke `/review recent`. Multi-round until clean.

| Who | What | How |
|-----|------|-----|
| +1 (Self) | Self-review via subagent | Agent tool with fresh context + reviewer role |
| +2 (External) | External code review | External reviewer CLI (independent AI tool) or human reviewer |

**Fallback**: If external tool unavailable, spawn a second subagent as +2.
Both +1 and +2 must pass before proceeding.

## PERF-CONFIRM (if performance-critical)

After any change to performance-critical source:
1. Run performance benchmark (`/test-perf`)
2. Compare against baseline (in TEST_PLAN.md)
3. If regression: investigate with `/perf-diagnose`, fix, re-benchmark

## Project Planning

Create `.claude/workflow/planning.md` during Step 6 interview (see `harness-init.md §Step 6`)
for milestone lifecycle and closing checklist.

## Hook Enforcement

See `.claude/workflow/memory_sync_rule.md` for memory-sync hook behavior documentation.
Hook behavior details are documented alongside each hook in `.claude/hooks/workflow/`
and summarized in `hooks/docs/porting_guide.md`.

**Hook bypass (`--no-verify`, `core.hooksPath=/dev/null`, or hook rewiring) is
not a recovery mechanism.**
If a gate blocks, fix the underlying issue or use the official `/bypass-gate`
path only when it is installed, active, and explicitly authorized by the user for
one specific gate. NOT legitimate: "it's just docs" / "it's a small change" /
"the review requirement is a false positive." Deliverable changes (CLAUDE.md,
WORKFLOW.md, PROJECT.md, harness files) ALWAYS require `/review` before commit
— no size exemption. If the commit gate blocks on review, run `/review`, don't
bypass the gate. The native Git scaffold installs `prepare-commit-msg` to catch
`--no-verify`; local hooks cannot catch hook-path disabling before Git runs, so
that action must be refused and reported. The gate is the verification loop;
bypassing it defeats the purpose.

**The official one-shot bypass is `/bypass-gate`.** It mints a single, scope-bound,
verbatim-user-quoted token that authorizes ONE specific gate to be skipped on ONE
specific commit. Agent self-authorization is a protocol violation — the user must
explicitly authorize the skip in the current turn, and the skill records their exact
words. This is the only legitimate way to skip a gate without disabling the hook chain.

## Memory Sync Rule

The mode is decided in `POST_INIT.md` Step 3b (`AUTO-MEMORY` or `REPO-ONLY`) and
documented in `memory_system.md`. Apply the rule for the chosen mode:

- **AUTO-MEMORY MODE**: identity + feedback live agent-side (canonical), T1 domain
  knowledge lives repo-side (canonical). When a Tier 0/1 file changes, run
  `/sync-memory` to align both copies. If the agent edits the wrong copy, the next
  sync silently overwrites it — `/sync-memory` is the only authoritative reconciler.
- **REPO-ONLY MODE**: repo `{memory}/` is the sole source of truth. No sync needed,
  but the entrypoint MUST load `MEMORY.md` on session start so cold-start sessions
  get the index.

Repo copy is always available for other agents (reviewer, auditor) and version control.
