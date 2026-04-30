<!--
Starter Template: Memory Architecture

Name: Memory Architecture
Description: Canonical blueprint for memory data — what counts as memory, where
it lives, how it is retrieved, naming contracts, mirror rule, 3-axis taxonomy,
lifecycle transitions, dormancy audit, SSOT exit test. Authoritative reference
for MEMORY.md, MEMORY_INDEX.md, the canonical classifier, /lint-memory,
/optimize-harness, /consolidate-memory, /resume.

This file is the canonical blueprint for the memory system. It drives:
- architecture.md §1-§4: how lint-memory enforces conventions
- architecture.md §5: canonical classifier
- architecture.md §6-§7: how /consolidate-memory routes content
- architecture.md §8-§9: which files /lint-memory dormancy-audits

PORTING INSTRUCTIONS:
1. Replace {memory}/ with your repo memory directory (default: memory/).
2. Replace {spec}/ with your behavioral spec directory.
3. Replace {design}/ with your subsystem design docs directory.
4. Replace {dev_notes}/ with your dev notes directory.
5. Replace {implementation}/ with your implementation source directory.
6. Replace {native_harness_root}, {procedure_dir}, {native_helper_dir},
   {workflow_doc_dir}, {resident_rules}, and {auto_memory_path_or_none} with
   the selected platform surfaces.
7. Adapt §3 and §5 to the selected memory mode:
   - REPO-ONLY: repo {memory}/ is the sole source of truth; remove mirror-only
     language and auto-memory canonical-side rows.
   - AUTO-MEMORY: document the selected auto-memory path and classifier/helper
     paths.
8. §4 naming contracts: adapt category examples to your project's domain.
9. §9 SSOT whitelist: update paths to match your project layout.
10. Do NOT add this file to the {dev_notes}/ timeline whitelist —
   architecture.md describes WHAT memory IS, not WHEN pieces arrived.
   All timeline context belongs in captains_log.md or session_state.md.
-->

# Memory Architecture

Single source of truth for the memory-data layer. Every downstream skill, hook,
and doc should cite this file by § rather than re-specify rules. Changes to
memory layout, naming, mirror direction, or tier definitions MUST be made here
first; downstream files follow.

Companion: [`memory_consolidation.md`](memory_consolidation.md) defines HOW
memory is maintained over time (compile / promote / correct / retire). This
doc defines WHAT memory is and WHERE it lives.

---

## §1 Five categories — only one is Memory

The project's files fall into five mutually-exclusive categories. Naming them
draws the boundary memory must stop at; everything else is either spec,
work-in-progress, byproduct, or instrumentation.

| # | Category | Purpose | Examples | Root |
|---|----------|---------|----------|------|
| 1 | **Memory** | Retrieval-primary knowledge the agent has learned and re-uses across sessions | `MEMORY.md`, `MEMORY_INDEX.md`, `hardware.md`, `gotchas.md`, `feedback_*.md`, `memory_clusters/`, `project_*.md` (curated narratives) | `{memory}/` plus `$AUTO/{memory}/` only in AUTO-MEMORY mode |
| 2 | **Work artifact** | Actively edited as the substance of work; loaded on-demand for the specific task | Source under `{implementation}/{src,inc}/`, design docs, `master_plan/M*/README.md`, `session_state.md`, `captains_log.md`, `TEST_PLAN.md` | `{dev_notes}/` |
| 3 | **Process artifact** | Ephemeral byproducts of a skill/gate; bounded lifetime | `gate_evidence/`, `code_review/`, `test_audit/`, `{native_harness_root}/proofs/`, `{native_harness_root}/bypass/`, `lessons_learned.md` (pre-promotion) | scattered, usually gitignored |
| 4 | **Specification** | Behavioral truth cited on-demand by invariant number from code | `{spec}/` | `{spec}/` |
| 5 | **Harness** | Instrumentation — rules of conduct, not facts | `{procedure_dir}/`, `{native_helper_dir}/`, `{workflow_doc_dir}/`, `{resident_rules}`, `WORKFLOW.md`, `PROJECT.md`, top-level `ARCHITECTURE.md` | `{native_harness_root}/` + repo root |

### Membership test for Memory

A file is memory **iff ALL three hold**:

1. **Retrieval-primary** — dominant mode over the file's lifetime is READ, triggered by context (topic, hook, skill invocation). Not WRITE. Not cite-by-line-number.
2. **Agent-serving** — content tells the agent what it KNOWS (facts, platform behavior, hard-won rules). Not what the code does (→ spec). Not how to act (→ harness). Not what happened (→ work artifact).
3. **Compounds across sessions** — value comes from surviving session-end and compaction. Session-scoped or milestone-scoped content fails this and belongs in work/process categories.

### Boundary rule for overlaps

When a file weakly satisfies multiple categories, classify by **dominant mode
of interaction over the file's lifetime** — not by read frequency alone.

Worked examples:

| File | 1. Retrieval-primary? | 2. Agent-serving? | 3. Compounds? | Verdict |
|------|-----------------------|-------------------|---------------|---------|
| `hardware.md` | ✓ grep-on-HW-work | ✓ what agent knows about {hardware_platform} | ✓ | Memory |
| `captains_log.md` | ✗ write-append-per-session dominates | — | — | Work artifact |
| `session_state.md` | ✗ written every session | — | — | Work artifact |
| `lessons_learned.md` | ✗ staging buffer, drained by promotion | — | ✗ emptied | Process artifact |
| `TEST_PLAN.md` | ✗ edited alongside tests | — | — | Work artifact |
| `spec/*.md` | ✗ cited by INV-# from code | — | ✓ | Spec |
| `memory_clusters/I_tooling_scope/feedback_recall_on_signal.md` | ✓ | ✓ | ✓ | Memory |
| `{resident_rules}` | ✓ always-loaded | ✗ tells agent HOW to act | ✓ | Harness |
| `gate_evidence/*.md` | ✗ write-then-promote-or-archive | — | ✗ milestone-scoped | Process artifact |

Memory **cites** the other four categories liberally (MEMORY_INDEX.md rows point
at spec, work, reference) but the cited files are NOT memory — they're
retrieval pointers into their own category.

---

## §2 Tiers within Memory

Memory has two loading tiers:

| Tier | Role | Loading | Members |
|------|------|---------|---------|
| **T0** | Identity — always-loaded | Injected every session | `MEMORY.md`, `MEMORY_INDEX.md` |
| **T1** | Operational — context-triggered | Hook/skill/topic-grep triggers load | Topic rollups `hardware.md`, `gotchas.md`, `gotchas_archive.md`, `memory_consolidation.md`, `architecture.md` (this file); singleton-fragment families `hardware_*.md`, `gotcha_*.md`; prefix-triggered `feedback_*.md` + `memory_clusters/<cluster>/_RULE.md`; index-entry families `project_*.md` (curated narratives), `reference_*.md`, `user_*.md` |

**Retired**: the earlier 5-tier model (T0–T4) labeled *spec, captains_log,
production_analysis* as T2/T3/T4 memory. Per §1's membership test those files
are spec / work-artifact / reference respectively — memory *cites* them via
MEMORY_INDEX.md but does not *contain* them. Documented here to prevent
re-conflation.

MEMORY_INDEX.md topic rows continue to use T1–T4 labels as **retrieval-chain
ordering** (load memory first, spec next, episode for history, reference for
external comparison). That usage is consistent with §1: the T2–T4 rows
in MEMORY_INDEX point *out* of the memory category into other roots.

---

## §3 Canonical layout

### Rule: flat `{memory}/` plus sanctioned subdirs only

Every repo-visible memory file lives as a flat `.md` in `{memory}/`. In
AUTO-MEMORY mode, flat memory files may also mirror to `$AUTO/{memory}/`.
In REPO-ONLY mode, `{memory}/` is the sole memory source of truth.
Justification:

- **Grep locality** — one `grep -r {memory}/` is the primary retrieval path.
- **Classifier keys on `basename`** — the installed canonical classifier (§5) matches by
 filename, not path depth.
- **Mirror is flat-only when enabled** — the shipped sync helpers do not recurse
 into subdirs. New subdirs silently break mirror unless explicitly wired.
- **Hierarchy encodes taxonomy that decays** — compile/retire moves invalidate
 directory-encoded classification. a prior CR-6 violation ("do not bundle
 filesystem reorg with content ops") taught this the hard way.

### Sanctioned subdirs (allow-list)

| Subdir | Purpose | Wiring |
|--------|---------|--------|
| `{memory}/memory_clusters/<cluster>/` | Compiled cluster rule + archived source files (CR-1 information preservation) | Mirror gate explicitly skips this subdir; `/optimize-harness` + `/consolidate-memory` enumerate it by glob |

Adding a new subdir requires ALL of: (a) architecture doc edit here, (b)
mirror-gate exception, (c) lint Check 7 update, (d) retrieval path in
MEMORY_INDEX.md or skill literal-path.

### Creation-time rule: wire retrieval in the same change

A new memory file without a retrieval path is **born dormant** (§8). The
file sits on disk, mirrors mechanically side-to-side, passes broken-ref
lint, and the agent never knows it exists.

**Rule**: every new flat `.md` under `{memory}/` MUST land with at least one
live retrieval path from §8's five-path list in the same edit:

- Prefix contract (`feedback_*`) — auto-enlisted, no extra wiring.
- MEMORY.md citation — for always-loaded identity facts only.
- MEMORY_INDEX.md topic row — the default for ad-hoc/curated files.
- Literal path in a skill body — for skill-coupled files.
- Glob under a sanctioned subdir — enumerated by a skill.

Creating the file and "indexing later" is the failure mode the dormancy
audit exists to catch — don't rely on the audit to bail you out. This
rule is the §8 audit stated forward-looking at creation time.

**User-requested durable reference rule**: if the user explicitly asks the agent
to read a durable doc/ref/spec/reference because it matters to the work, add a
MEMORY_INDEX.md retrieval row in the same session unless the file is clearly
transient. This is a retrieval pointer, not a content copy. Use T2 for repo
spec/design/architecture/contracts, T4 for external/vendor/reference docs, and
T3 only for intentionally historical/session context. Do not index test run
logs, raw command output, generated build files, scratch notes, or temporary
reports unless the user explicitly promotes them.

**Enforcement status**: this is a written rule unless the selected platform
installs a memory-orphan guard. `/lint-memory` Check 2 (orphan knowledge) is the
detection layer, and `/consolidate-memory` plus `/optimize-harness`
milestone-close passes are the enforcement backstop. A dedicated post-write
guard is a future hardening option only on platforms with suitable hooks.

### Retrieval surface at a glance

The retrieval surface spans T0–T4: memory-category rows (T0–T1) are what
memory owns and writes; T2–T4 rows are cited-companion paths memory
*points at*. §2 retired T2–T4 as memory *tiers*; MEMORY_INDEX still uses
T1–T4 labels as retrieval-chain ordering.

| Pattern / folder | Tier | Category (§1) | Canonical location | Retrieval path |
|---|---|---|---|---|
| `MEMORY.md` | T0 | Memory | AUTO-MEMORY: `$AUTO/{memory}/`; REPO-ONLY: `{memory}/` | Always-loaded or manually loaded every session |
| `MEMORY_INDEX.md` | T1 | Memory | AUTO-MEMORY: selected canonical side per §5; REPO-ONLY: `{memory}/` | Topic-grep entry point |
| `architecture.md`, `memory_consolidation.md` | T1 | Memory | `{memory}/` | Literal path + index row |
| `hardware.md`, `hardware_*.md` | T1 | Memory | `{memory}/` | Topic-grep (HW work) + index row |
| `gotchas.md`, `gotchas_archive.md`, `gotcha_*.md` | T1 | Memory | `{memory}/` | Topic-grep (pre-HW / pre-change) + index row |
| `feedback_*.md` | T1 | Memory | AUTO-MEMORY: `$AUTO/{memory}/`; REPO-ONLY: `{memory}/` | Prefix contract + context hook/procedure |
| `memory_clusters/<cluster>/` (cluster `_RULE.md` + archived sources) | T1 | Memory (out-of-sync subdir) | `{memory}/` | Glob enumeration + index row |
| `project_*.md`, `reference_*.md` | T1 | Memory (curated) | `{memory}/` | Index row |
| `user_*.md` | T1 | Memory (curated, currently empty) | `{memory}/` | Index row — no live instances post §8 retire; pattern reserved for future user-scoped notes |
| `{spec}/*.md` | T2 | Spec (cited) | repo | Topic row → spec invariants |
| `{design}/*.md` | T2 | Work artifact (cited) | repo | Topic row → design rationale |
| `{dev_notes}/captains_log.md`, `captains_log_index.md`, `session_state.md` | T3 | Work artifact (cited) | repo | Topic row → session episode |
| `{dev_notes}/gate_evidence/*.md` | T3 | Process artifact (cited) | repo | Topic row → investigation state |
| `{dev_notes}/master_plan/M*/README.md` | T3 | Work artifact (cited) | repo | Topic row → milestone plan |
| `{reference}/*.md` | T4 | Reference (cited) | repo | Topic row → production/external comparison |
| `{memory}/README.md` | — | Memory (doc pointer) | `{memory}/` (repo-only, **not mirrored**) | Link from root; memory sync skip |

New flat `.md` under `{memory}/` must map to a Memory-category row above + a retrieval path per §3; cited rows are read-only from memory's perspective (authorship/lifecycle belong to the owning root).

### What does NOT live under `{memory}/`

- **Work artifacts** → `{dev_notes}/`, `{implementation}/{src,inc,design}/`, `master_plan/`, `TEST_PLAN.md`
- **Process artifacts** → `{dev_notes}/gate_evidence/`, `code_review/`, `{native_harness_root}/proofs/`, `{native_harness_root}/bypass/`, `{dev_notes}/lessons_learned.md`
- **Spec** → `{spec}/`
- **Harness** → `{native_harness_root}/`, `{resident_rules}`, `WORKFLOW.md`, `PROJECT.md`, top-level `ARCHITECTURE.md`

---

## §4 Naming contracts

Filename conventions carry different enforcement strengths. The contract level
determines how a new memory file gets wired into retrieval.

| Level | Examples | Enforcement | Rename cost |
|-------|----------|-------------|-------------|
| **Prefix** (hook-enforced) | `feedback_*.md` | Canonical classifier keys on `basename.startsWith('feedback_')` for sync direction, while support docs such as `feedback_README.md` are skip-listed; cadence hooks (project-specific) use `/^feedback_.*\.md$/` for staleness counter | Silent sync + cadence break; adding files auto-enlists |
| **Literal path** (skill-coupled) | `MEMORY.md`, `MEMORY_INDEX.md`, `architecture.md` (this file), `hardware.md`, `gotchas.md`, `gotchas_archive.md`, `memory_consolidation.md`, `lessons_learned.md`, `lessons_learned_promoted.md` | Skill bodies read these paths directly | Silent skill break; file must keep exact name |
| **Glob** (skill-enumerated) | `memory_clusters/*/_RULE.md`, `gate_evidence/*.md`, `master_plan/M*/README.md` | Skills iterate the glob; pattern-matching files auto-enlist | Misnamed file silently excluded |
| **Ad-hoc** (indexed-only) | `project_*.md`, `gotcha_*.md` singleton fragments, `reference_*.md`, `user_*.md`, curated narratives | Discovery only via MEMORY_INDEX.md citation | No automatic retrieval; becomes dormant if index entry decays (§8) |

**The prefix is the API.** Adding a `feedback_*.md` automatically enlists it in
sync + cadence. Adding an ad-hoc file requires an explicit MEMORY_INDEX row or
the file goes dormant.

---

## §5 Canonical side + mirror

Memory mode is selected during init:

- **REPO-ONLY** — `{memory}/` is the sole source of truth. No auto-memory
  mirror or sync procedure is active.
- **AUTO-MEMORY** — `$AUTO/{memory}/` points at the selected platform's
  per-project memory location (`{auto_memory_path_or_none}`). Repo `{memory}/`
  is the reviewable mirror for the files that should survive fresh clones.

In AUTO-MEMORY mode, each flat `.md` file has exactly **one canonical side**.
The selected canonical classifier helper is the SSOT, consumed by
the installed sync hook/procedure, `/resume` drift checks, and `/lint-memory`
Check 7. In REPO-ONLY mode, all canonical writes go to `{memory}/`.

### AUTO-MEMORY rule (do not restate; cite the canonical classifier)

| Pattern | AUTO-MEMORY canonical side | Rationale |
|---------|-----------------------------|-----------|
| `MEMORY.md` | auto | platform auto-memory may append identity/preferences |
| `MEMORY_INDEX.md` | auto | T0/T1 retrieval identity; co-located with `MEMORY.md` when auto-memory exists |
| `feedback_*.md` | auto | feedback capture is often agent-memory-native; support docs are skip-listed |
| everything else `.md` | repo | human/harness curated and reviewable |

**Partition scope** — §5 splits the filename space only two ways (which side
is canonical). §3's retrieval-surface inventory uses finer family granularity
(`hardware_*`, `gotcha_*`, `project_*`, `reference_*`) because it answers a
different question (how each family is reached). The two views are
consistent, not competing: all the §3 families except `MEMORY.md`,
`MEMORY_INDEX.md`, and `feedback_*` fall under §5's "everything else → repo" row.

Flow direction = canonical → mirror. Editing the non-canonical side is a
protocol violation; the next sync overwrites it silently. `/lint-memory`
Check 7 catches wrong-direction drift.

Subdirectories and non-`.md` files are out of scope for the classifier —
handled by callers via SKIP sets. `README.md` is NOT mirrored (repo-only).

---

## §6 3-axis taxonomy — category is computed

Category assignment is computed from three orthogonal axes. Publishing the
axes explicitly lets future additions derive their category rather than
memorize a list.

| Axis | Values |
|------|--------|
| **Access pattern** | always-loaded, topic-triggered, prefix-triggered, cited-by-#, edit-target, byproduct, instrumentation |
| **Writer** | platform auto-memory (prefix contract, when selected), specific skill (e.g. `/optimize-harness`), ambient-dev (runtime source), byproduct-of-skill, human-curated |
| **Lifetime** | session (transcript, scratch), milestone (gate_evidence, code_review, master_plan entry), project (MEMORY.md, gotchas, runtime source), cross-project (`agent_lessons.md`) |

### Category derivation rule (exhaustive)

1. access ∈ {always-loaded, topic-triggered, prefix-triggered} AND writer ∈ {auto-memory, curation-skill, human-curated} AND lifetime = project → **Memory**
2. access = cited-by-# AND writer = human-curated → **Spec**
3. access = edit-target AND writer ∈ {ambient-dev, specific skill} AND lifetime ∈ {project, milestone} → **Work artifact**
4. access = byproduct AND lifetime ∈ {session, milestone} → **Process artifact**
5. access = instrumentation → **Harness**

Per-file access/writer/lifetime attributes live in §3's inventory table; category for every memory-row there is **Memory** by the derivation rule above. Applying the rule to a new file class: map it onto the three axes, check which category line matches. No per-class restatement here.

---

## §7 Lifecycle transitions

Files move between categories only through **named, skill-owned promotion
events**. The taxonomy is evolvable but every transition is explicit and
auditable.

| Transition | Trigger | Owner skill |
|------------|---------|-------------|
| `lessons_learned.md` entry → `{resident_rules}` directive / WORKFLOW.md step / `gotchas.md §` | Validation across sessions + user approval | `/optimize-harness` Q3 |
| `gate_evidence/<topic>.md` → `spec/INV-*.md` | Investigation closes with verified invariant | Ambient-dev; commit-gate scans for stragglers |
| `feedback_X.md` → `memory_clusters/<cluster>/_RULE.md` + archive | Cluster recurrence threshold (compile op, §memory_consolidation) | `/optimize-harness` today → `/consolidate-memory` post |
| `gotchas.md §X` → `{spec}/` invariant | Recurrence threshold + stabilization (an earlier deliverable — threshold TBD) | `/consolidate-memory` |
| Memory file → `gotchas_archive.md` or delete | Superseded, inverted by later finding, or one-time fix | `/consolidate-memory` retire op |

**Scratch / design-mode artifacts** (considered but not built — verdict
"no /dev skill, defer-both"): when/if the need reactivates, an exploratory
tier under `{dev_notes}/scratch/<session>/` would sit in the **work
artifact** category with axis profile *access=edit-target, writer=agent-in-design-mode,
lifetime=session*. This doc reserves the slot; path creation + gate exemptions
are the next owner's job, not memory's.

---

## §8 Dormancy audit

### The failure mode

Every file on disk has a writer by definition. The pathology memory guards
against is not missing authorship — it is missing **retrieval**. A file's
value as memory is zero if no retrieval path activates it during normal work.
The file sits on disk, gets mirrored side-to-side mechanically, passes the
lint broken-ref check, and the agent never knows it exists. That's
**dormancy**: alive in the filesystem but dead in the retrieval system.

Dormant ≠ stale. Stale means the content is wrong (lint Check 3 territory).
Dormant means the content may be fine but unreachable.

### The test (five retrieval paths)

A file is **reached** iff at least one of these activates it in normal flow:

1. **Always-loaded** — cited in `MEMORY.md` (Tier 0 injected every session).
2. **Topic-grep** — cited in a `MEMORY_INDEX.md` topic section.
3. **Prefix contract** — filename matches a prefix a skill/hook keys on (e.g., `feedback_*` loaded by prefix-grep on signal, synced by the canonical classifier, counted by cadence hooks for staleness).
4. **Literal path** — a skill's body OR a hook's body reads the path directly (e.g., `{memory}/gotchas.md` in `/debug-hw`; `{memory}/MEMORY.md` in `plan-sync-gate.cjs`).
5. **Glob enumeration** — a skill enumerates a glob the file sits in (`memory_clusters/*/_RULE.md`).

A file reached by **none** is dormant. For each dormant file the verdict is
binary: **wake** (add a retrieval path, or absorb content into a live file)
or **retire** (delete, with audit trail in `gotchas_archive.md` or via the
supersede record here).

### Current findings

<!-- SETUP AGENT: This table starts empty. Run a dormancy audit after memory
     files accumulate (typically after 5+ sessions). Example format:

| File | Reached? | Verdict | Executed |
|------|----------|---------|----------|
| `{example}.md` | No | **retire** | DONE — absorbed into `{memory}/{target}.md` |

Each retire must verify absorption before deletion and follow `/lint-memory`
Check 2 dual-side-delete discipline. A future audit should start from an
empty table — any non-empty result is new dormancy to resolve.
-->

### Lint implication

`/lint-memory` Check 2 today tests retrieval path 2 only (MEMORY_INDEX
citation). The full five-path test lives here; Check 2 gets upgraded to
match during the next `/lint-memory` skill touch. Documented gap; not a
P2 blocker.

---

## §9 SSOT whitelist + exit-test grep

Downstream files MUST cite this architecture doc by § rather than **re-specify
the canonical-side rule** (the which-files-live-where table). The exit test
below is a manual lint-guidance tool run at P2 close and during memory-layer
audits — it surfaces candidate violations for human judgment, not a strict
pass/fail gate (the regex cannot cleanly distinguish "restates the rule" from
"operationally references a memory path").

### Whitelist (files allowed to restate memory paths — SSOT-internal)

The SSOT rule lives in §5 above. The following files are legitimate
operational consumers — they invoke the classifier or hard-code memory paths
because they are the machinery the rule runs on, not prose that re-derives it:

1. `{memory}/architecture.md` (this file — the SSOT)
2. `{native_helper_dir}/memory-canonical.*` or equivalent helper + tests (classifier + unit tests)
3. installed memory sync hook/procedure (AUTO-MEMORY mode only)
4. `{procedure_dir}/resume.md` drift check
5. `{procedure_dir}/lint-memory.md` Check 7 (Mirror Drift sync check, AUTO-MEMORY mode only)
6. `{workflow_doc_dir}/memory_sync_rule.md` (`sync_memory` helper body, AUTO-MEMORY mode only)
7. `{memory}/memory_clusters/*/` archive bodies (historical evidence)

Every other file — `{resident_rules}`, MEMORY.md, MEMORY_INDEX.md, skill bodies
beyond those above, workflow docs, and harness design docs — cites by § reference
or cross-references a specific feedback file by path (legitimate retrieval
pointer, distinct from re-stating the rule table).

Excluded from scan entirely:
- native pre-compact snapshot directories — auto-generated session snapshots
- historical design-note directories — historical narratives

### Exit-test grep

```bash
# grep -rn emits `path:line:text` — anchor whitelist at start-of-line with ^,
# and terminate with `:` (the colon before the line number) so each whitelisted
# path is matched exactly, not as a prefix.
grep -rnE '\$AUTO|{memory}/(MEMORY|MEMORY_INDEX|feedback_)' \
 {native_harness_root}/ {memory}/ {resident_rules} MEMORY.md WORKFLOW.md 2>/dev/null \
 | grep -vE '^({native_harness_root}/pre_compact_snapshot/|{native_harness_root}/design_notes/)' \
 | grep -vE '^({memory}/architecture\.md|{native_helper_dir}/memory-canonical\.(cjs|mjs|test\.cjs|test\.mjs)|{procedure_dir}/(resume|lint-memory)\.md|{workflow_doc_dir}/memory_sync_rule\.md|{memory}/memory_clusters/.+):'
```

Any residual hit is a candidate — read the line and decide: is this
re-stating the canonical-side rule (violation → fix by citing §5), or
operationally referencing a specific memory path (legitimate → leave)?
Judgment call, not mechanical verdict.

---

## §10 Out of scope

This doc owns memory-layer concerns only. The following are explicitly NOT
here (prevents re-creating the cross-layer SSOT ambiguity P2 removes):

| Concern | Lives at |
|---------|----------|
| Memory maintenance operations (compile / promote / correct / retire) | [`memory_consolidation.md`](memory_consolidation.md) |
| Classifier implementation | `{native_helper_dir}/memory-canonical.*` or equivalent |
| Sync-shell procedure | `{workflow_doc_dir}/memory_sync_rule.md §Memory Sync Rule` |
| Lint check bodies | `{procedure_dir}/lint-memory.md` |
| Proof-token format | selected native proof helper/design doc, if proofs are enabled |
| Harness layer paths | selected native harness architecture/design docs |
| Runtime code layout | `{implementation}/ARCHITECTURE.md` |

---

## Origin

Drafted (2026-04-20), superseding `project_memory_architecture.md` (a prior session,
2026-04-07). The 5-tier model from that doc is preserved in §2 (collapsed to
T0/T1, with the T2–T4 retirement explained). The design-choices discussion
(files-over-databases, index-over-embeddings, enforcement-over-recall) is
captured structurally throughout this doc rather than as a standalone
philosophy section — each design choice now manifests as a concrete rule
(§3 canonical layout, §5 mirror, §4 naming contracts).
