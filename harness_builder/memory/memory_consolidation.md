---
name: Memory consolidation framework
description: How memory (T0/T1) is kept useful across project life. Four content ops (compile/promote/correct/retire), structural-signal scan, cadence split, autonomy matrix, trigger thresholds. Canonical reference for /consolidate-memory skill.
type: project
---

## Core Principle: Memory Is Maintained, Not Just Written

Memory accrues through use. Individual writes are local decisions; the global
consequence is predictable rot: redundant entries pile up, some claims become
wrong as understanding sharpens, observations that were once surprising become
specifications. **Without maintenance, load cost grows while signal-to-noise
falls.** The maintenance operations are the subject of this doc.

Companion to [`architecture.md`](architecture.md):
*that* file defines WHAT memory is and WHERE it lives (categories,
tiers, layout, naming contracts, mirror rule, dormancy audit); *this*
file defines HOW memory stays coherent over time.

---

## 1. Four Content Operations

| Op | What | Where | Archive trail | Risk if skipped |
|----|------|-------|---------------|-----------------|
| **compile** | Condense redundant/scattered content into a canonical form | IN PLACE (same tier, same/adjacent path) | Sources preserved alongside `_RULE.md` | Load cost grows; attention budget blown |
| **promote** | Move content to the tier where it belongs, possibly upgrading form | CROSS-TIER | Pointer-stub at source tier | Content stuck at wrong tier — rare facts loaded eagerly, canonical facts buried |
| **correct** | Rewrite content that's wrong or out-of-date | IN PLACE (edit existing) | Git history is the archive | Wrong knowledge propagates; future sessions act on stale assumptions |
| **retire** | Archive content that's dead (superseded, one-time-fix, inverted) | ARCHIVE with reason | Archive artifact with superseded-by line | Dead rules clutter the loaded context |

**All four are periodic and re-runnable, not one-shot.** New material keeps
arriving — each op has to keep pace.

**Brain analogues** (informal, for intuition):
- compile ↔ schema formation (Bartlett)
- promote ↔ systems consolidation (hippocampus → cortex)
- correct ↔ reconsolidation (Nader; memory updated on retrieval)
- retire ↔ synaptic pruning

**SOTA alignment**: Generative Agents' reflection ≈ promote; Voyager's skill-
library dedup ≈ compile; Reflexion's self-correction ≈ correct. MemoryBank's
Ebbinghaus decay is the one we **diverge** from — CR-1 says archive, don't drop.

### 1.1. Promote-gotcha-to-spec conventions

These execute the §1 `promote` row when the source is `{memory}/gotchas.md`
and the target is `{spec}/`. Skill body at
[`{procedure_dir}/consolidate-memory.md §Op: promote gotcha`]({procedure_dir}/consolidate-memory.md).

**Recurrence counter** (per §5 numeric trigger `recurrence ≥3`):
`recurrence` is the count of distinct **sessions** that observed the
issue. Grep `{dev_notes}/captains_log.md` for the gotcha's
distinctive keyword/phrase (case-insensitive) and count distinct `S\d+`
session headings that own the matching context. Count only sessions —
feedback files are a **separate** signal. `distinct_sessions ≥ 3` →
numeric trigger fires.

`feedback_*.md` presence in the selected feedback location is informational and
feeds the user-flag OR-branch, not the recurrence count — a feedback file is
user-flag evidence by nature (the user saved feedback about the topic). Folding
feedback files into the same sum as session observations would conflate
agent-observed recurrence with user-flag evidence, and could let
`feedback_files = 3 AND sessions = 0` fire the numeric trigger when no
recurrence has actually been observed.

User-flag path bypasses the numeric trigger (recurrence is a floor,
not a ceiling) and is fed by: explicit user request OR feedback-file
evidence. Grep-derived at op time, not a header field (per §5
rationale — discipline drift risk).

**Pointer-stub format** (in `{memory}/gotchas.md` after promotion):

```
### <HEADING — original gotcha heading kept verbatim>
**Promoted to spec <YYYY-MM-DD>**: canonical at [`{spec}/NN_<file>.md §INV-<N>`](<relative-path>#<anchor>). Keywords (CR-6): `<KEYWORD1>`, `<KEYWORD2>`, ….
```

`<anchor>` is the kebab-case slug GitHub renders for `### INV-<N>:
<Title>` — commonly `inv-<n>-<title-slug>` (e.g. `inv-12-child-thread-
setdevice`). Angle-bracket tokens are placeholder substitutions; the
emitted stub must be valid Markdown with a real URL inside the parens.

**Keyword retention** (CR-6): the `Keywords (CR-6):` line carries the
distinctive grep terms *explicitly*, separated by commas, backticked.
This guarantees the keyword survives even when (a) the heading text
didn't contain the grep term — headings are human-readable; keywords
often come from the body (API name, enum, symbol); and (b) future
heading rewrites drop a term. At minimum include the `$KEYWORD` used
in Step 1's recurrence count; add secondaries if the gotcha had
multiple indexing terms in its body. Step 5(a) verify then greps this
line and passes reliably.

Heading verbatim additionally preserves grep-landing on the heading
(CR-6, first defence). Single-line body avoids content duplication
(CR-2). Date + path + anchor gives the reader a jump target to
canonical.

**Invariant ID scheme**: flat `INV-<N>` in a **single central catalog**
pinned to `{spec}/06_invariants.md`. Subsystem axis is
carried by a cross-ref *from* the subsystem spec file back to the
canonical INV (e.g., `03_synchronization.md` cites `06_invariants.md
§INV-12`), not by splitting the namespace across files. Unqualified
references like "see INV-27" resolve unambiguously to the central
catalog. Do not introduce `INV-<SUBSYSTEM>-<N>` or per-file INV
sub-namespaces — both break the single-catalog invariant and
re-introduce cross-file collision risk that pinning eliminates.

**Heading format in spec files**: `### INV-<N>: <Title>` — colon-suffix
convention, matches the existing spec corpus (`### INV-1: SQ Ring
Ordering`, `### INV-6: Primary Context Persistence`, …). Absence of the
colon silently breaks the Step 5 verify-(b) grep in the skill.

**Next-ID computation** (to avoid collision): read target file at promote
time, extract the max in-use INV number, new entry uses `max+1`. Using
count+1 would silently collide with any retired INV whose number is
still cited elsewhere. Re-grep immediately before the edit — not from
loaded context (stale max = silent collision). Implementation in
`{procedure_dir}/consolidate-memory/lib/next_inv_id.sh`; skill body
calls it at Step 2 and again at Step 4 (re-grep across the user gate).

---

## 2. Structural-Signal Scan (Detect-Only, Advisory)

Distinct from the four content ops: a detect-only scan run at the end of
`/consolidate-memory` that surfaces **structural** reorganization signals —
findings the agent cannot safely auto-act on, but that accumulate as a
byproduct of content work.

**Why advisory, not action**:
1. Structural reorgs (filesystem moves, cross-cluster rebalancing, tier
 redefinitions) have blast radius beyond memory — they touch MEMORY_INDEX.md,
 path refs across repo, sync machinery.
2. a prior CR-6 violation was precisely this failure mode: bundling compile
 + filesystem reorg broke memory sync invariants.
3. Signals emerge from content work (compile / promote reveal cluster drift),
 so the scan belongs in /consolidate-memory's post-op phase, not in
 /lint-memory (which is health detection for current structure).
4. Cognitive analogue (Piaget accommodation, Schön reflection-on-action):
 surfaces during retrospectives, not day-to-day; mixing with content ops
 would muddle both.

**Signal catalog v1** (7 signals — thresholds are seeds, revised at M35 close):

| Signal | Detection rule | Threshold | Surface action |
|--------|----------------|-----------|----------------|
| Cluster migration | feedback file topic matches a non-home cluster better than its current cluster | ≥2 files suggest migration | "Consider moving `<file>` from cluster X to cluster Y" |
| Cross-cluster overlap | two `_RULE.md` files cite >30% shared source files | overlap ≥30% | "Review clusters X and Y — merge or split boundary" |
| Oversize canonical | `_RULE.md` or tier doc exceeds working ceiling | `_RULE.md` >400 lines; `{resident_rules}` >~120 lines | "Cluster X needs split or content push to sub-docs" |
| Undersize tier | tier has ≤2 active entries | ≤2 non-archived items | "Tier N appears thin — fold into Tier N±1?" |
| Path-ref drift | ≥5 path refs in indices became stale since last lint | stale refs ≥5 | "Path refs drifting en masse — investigate structural rename" |
| Directive ceiling breach | `{resident_rules}` standing directives growing past attention budget | >11 active directives OR >~120 lines | "Directive ceiling breach — fold or retire" |
| Name drift | Q1 op vocabulary (compile/promote/correct/retire) inconsistent across docs | ≥3 mismatches | "Sweep vocabulary drift (e.g., `/refine-memory` vs `/consolidate-memory`)" |

**Output shape**: a "Reorg Suggestion Report" at the end of `/consolidate-memory`
output, NOT inline action. User decides whether to schedule reorg work as a
separate milestone-phase task.

---

## 3. Cadence

Continuous discipline, not episodic cleanup. Every session is a candidate
refinement opportunity. The *act* is usually small; the *discipline* is
continuous (CR-8).

| Cadence | Ops | Mechanism |
|---------|-----|-----------|
| **per-session** (`/resume`) | mechanical correct (opportunistic — broken refs as encountered) | `/resume` Step 9 lint pass flags; agent fixes inline if cheap |
| **per-commit** | **nothing new** — commit-gate stays focused on blocking test/review/audit debts | No consolidation nudges added in v1 |
| **milestone-close** (via `/optimize-harness full`) | compile (trigger-gated §5), promote (trigger-gated §5), retire sweep, reorg-signal scan (§2), semantic correct sweep, orphan classification (existing /lint-memory F5) | `/optimize-harness` Quick Q6 (inherited by Full F1) prompts the user when feedback backlog exceeds the selected threshold in the chosen feedback location. Full detail (predicate rationale, prompt shape, fallback paths) in `/optimize-harness` Q6. See also "Why prompt-and-act" paragraph below. |
| **manual** `/consolidate-memory` | any op, any time | User-invoked |

**Why milestone-close concentrates heavy ops**: matches the retrospective
framing — accumulated signal is dense enough by milestone close to be worth
the token cost. Per-session compile would re-do work on minimal new input;
consolidation is token-heavy, want high confidence the work is worth doing.

**Why prompt-and-act, not silent auto-invocation**: §4's autonomy matrix
user-gates `compile feedback` (token-heavy + subagent-classifier decisions
warrant human-in-the-loop). A silent `/optimize-harness full` →
`/consolidate-memory compile feedback` call-chain would bypass that gate.
The Q6 structured user prompt IS the gate — the user's `Yes` is the
authorization, and the agent invokes same-turn so the work actually happens
(vs a passive-advisory "please invoke manually" message the user has to
remember to act on, which is where the prior-design rot lived).

---

## 4. Autonomy

**v1 posture: conservative binary** (auto-act vs user-gated). Most ops
user-gated — skill proposes, user confirms. Loosen later against evidence.

**"User-gated" has two implementation variants** — both are prompt-and-act
(skill body pauses and waits for the user's choice; the user's answer is
the gate), distinguished by prompt medium:

- **Prompt variant** (via the platform's structured user-question tool when
 available): the skill asks a structured choice, the agent resumes on the
 user's answer. Used when the prompt should be programmatically enforceable and
 when the decision is binary/low-state.
 **Reference implementation**: `/optimize-harness` Q6 compile-feedback
 prompt.
- **In-body variant** (text in the skill body that instructs the user to
 respond): the skill writes a structured proposal to its own output and
 the user responds in the next turn. Used for higher-context decisions
 where a free-text answer is more useful than a multiple-choice button.
 **Reference implementation**: `/lint-memory` Check 2 orphan
 classification, which enumerates orphans and their evidence and asks
 the user to classify each in prose.

Both variants are distinct from "user invokes manually with a reminder"
(passive advisory), where the skill emits a surface text asking the
user to run something themselves in a *later* turn. The rot failure mode
there is that the user doesn't, and the signal never gets acted on —
that's the pattern this framework deliberately does not use for any
user-gated op.

| Op / signal | v1 default |
|-------------|-----------|
| Mechanical correct (broken refs, mirror drift — the structural subset of `correct`) | **Auto-act** |
| All four content ops (compile / promote / correct / retire) — the semantic paths | **User-gated** (propose-then-confirm) |
| Orphan classification (`/lint-memory` Check 2) | **User-gated** (existing pattern) |
| Reorg signals (§2 scan) | **User-gated** (advisory report, no action) |

Naming: "mechanical correct" (used here and in §CR-7 verify table below) is
the structural-only subset of the `correct` content op — broken path refs,
sync-mirror drift, stale file pointers. The semantic subset of `correct`
(rewording, retargeting claims, reconciling contradictions) stays user-gated
with the other three content ops. Same op, two autonomy tiers keyed on
reversibility.

**Why conservative**: no observational data on skill firing frequency or error
rate; a prior CR-6 violation from bundled autonomous work; loosening auto-act
later is cheaper than walking back bad auto-actions.

**Verify-every-op post-step** (CR-7, universal regardless of tier):

| Op | Verify |
|----|--------|
| compile | re-read canonical `_RULE.md`; confirm archive trail lists all sources |
| promote | grep target for new rule; confirm `{resident_rules}` ≤~120-line ceiling held |
| correct (incl. mechanical) | re-read edited section; diff against pre-edit |
| retire | confirm archive has retired content + reason line; original no longer references it |
| reorg scan | confirm report written (no action → no action-verify) |

Verify is the same for both autonomy tiers of `correct` — mechanical correct
(auto-acted) and semantic correct (user-gated) share one verify procedure
because the post-edit check (re-read + diff) doesn't depend on who triggered
the edit. The autonomy split lives in the §4 matrix; it does not require a
separate verify row.

**Revisit trigger**: project milestone close. Three-state model + per-op
analysis may be preserved in the selected harness design-notes directory if the
project keeps one.

---

## 5. Trigger Thresholds (Frame C — Hybrid)

Numeric trigger forces agent *attention*; agent *judgment* decides at the gate.
Deterministic floor prevents rot; judgment ceiling prevents churn.

| Op | Numeric trigger (forces attention) | Agent decision at gate |
|----|-----------------------------------|------------------------|
| compile re-run | ≥3 new `feedback_*.md` in cluster **OR** >30 days since last compile **OR** `_RULE.md` >400 lines | Read delta → compile / no-op / split cluster |
| promote | recurrence ≥3 **OR** user-flagged explicitly | Read recurrences → `{resident_rules}` / gotchas.md / no-op |
| correct | surfaced at lint or during read | Mechanical: act; semantic: propose-then-act |
| retire | agent notices rule superseded/dead during any read | Propose retire + reason |

Thresholds are **seeds**, logged for revisit at M35 close alongside autonomy.
Recurrence counter is **grep-derived** at consolidation time (not per-save
header field — discipline drift risk, grep is more accurate and
consolidation is already token-heavy so one sweep doesn't shift the bill).

---

## 6. Invariants (CR-1…CR-8)

| # | Invariant | Why |
|---|-----------|-----|
| CR-1 | **Information preservation** | Lossy refinement = shelving your own work. Archive or fold-losslessly; never drop. |
| CR-2 | **One canonical per fact** | Rules in 3 places drift in 3 ways. Pointers allowed; duplication not. |
| CR-3 | **Load cost matches usage frequency** | Attention budget is finite. Frequent facts close, rare facts far. |
| CR-4 | **Re-runnable** | Memory keeps growing. Refinement has to keep pace. |
| CR-5 | **State-driven trigger** | Threshold-based (file count, recurrence count), not time-based. |
| CR-6 | **Preserves grep + sync machinery** | After any refinement, grep on original keywords still lands. Do not bundle filesystem reorg with content ops (lesson). |
| CR-7 | **Verify before declaring done** | Count/diff check before commit. P2 Step 0 caught 2/48 reassignment errors. |
| CR-8 | **Continuous, not episodic** | Every session is a candidate refinement opportunity. Saving for "milestone close" lets rot compound; the *act* is small, the *discipline* is continuous. |

---

## 7. Relationship to Other Skills

**`/lint-memory`** — detection-only, runs the 8 health checks (cross-refs,
orphans, staleness, gaps, contradictions, index, mirror, refinement). Output
is findings, not actions. When a finding warrants consolidation work, invoke
`/consolidate-memory` as the next step. Resident-rule directive refs are
`/lint-harness` territory, since `{resident_rules}` is a harness primitive, not
memory data.)

**`/lint-harness`** — sister detection-only skill for harness primitives
(`{native_harness_root}/`, `{resident_rules}`, `WORKFLOW.md`, `agents/`, and
other adopted native surfaces). Same advisory tier as `/lint-memory` —
findings flow to `/optimize-harness` Q3, not to a commit-gate. Per-file-kind
grammar lives in `{harness_contracts_path}` if the project keeps one.

*Exception*: `/lint-memory` Check 2 (orphan classify) takes action today with
its own post-delete audit (Check 2c). Leave as-is; refactor into /consolidate-
memory would have no gain.

**`/consolidate-memory`** (new skill, an earlier deliverable) — action layer for
the four content ops + end-of-run structural-signal scan. Independently
invocable; also invoked same-turn from `/optimize-harness` Q6 when the
user answers `Yes` to the backlog-prompt (§3, §4 prompt-and-act).

**`/optimize-harness full`** — milestone-level umbrella. Covers both harness
files (`{resident_rules}`, skills, hooks) AND memory files. It does NOT silently
sub-call `/consolidate-memory`; instead, Quick Q6 (inherited by Full F1)
prompts the user when `BACKLOG > 5`, and invokes
`/consolidate-memory compile feedback` same-turn only on user `Yes`.
This preserves the §4 user-gated autonomy boundary for semantic compile.

---

## Appendix: Design-note links

- If the project keeps harness design notes, store consolidation retrospectives,
  autonomy revisit notes, and SOTA grounding under the selected harness
  design-notes directory and index them from `MEMORY_INDEX.md` when durable.
