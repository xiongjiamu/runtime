---
NOT_FOR_USER_DIRECT_INVOCATION: true
---
# Compile Gotcha — 7-Step Atomic Semantic Refactor Protocol

Absorb one gotcha entry (from `{memory}/gotchas.md` or a trailing
`## Gotchas (promoted)` bucket) into the correct subsection of the correct
target file, with all downstream references updated atomically.

**Not a program. A protocol.** Every step has a judgment call at the
accept/reject boundary — classification, subsection pick, merge strategy,
§-cite retarget, MEMORY_INDEX overlap, count-ledger filter, cross-ref retarget.
What this skill delivers is **structure + atomicity per entry**, not mechanization:
one entry gets all 7 steps in one pass, so downstream updates land together
instead of leaking out as one-defect-per-review-round.

<!--
PORTING INSTRUCTIONS:
1. Replace {memory}/ with your repo memory directory (default: memory/).
2. Replace {spec}/ with your spec directory. Replace {spec}/{invariant-catalog}
   with your pinned invariant catalog file (e.g., spec/06_invariants.md).
3. Replace {design}/ with your design docs directory.
4. Replace {dev_notes}/ with your dev notes directory.
5. Replace `{resident_rules}`, `{procedure_dir}`, and `{native_helper_dir}` with
   the selected platform surfaces.
6. If a gotcha compile CLI exists, set `{gotcha_compile_helper}` to its native
   path. The helper should handle journal + count-sweep with fixed schemas.
   If no helper exists, remove those command snippets and perform the journal
   and count-sweep manually. See §Journal schema for the required fields.
7. Remove the "trailing bucket" Phase B references if your project uses a
   different promotion scheme.
8. Save to the selected native procedure directory as a subskill
   (NOT_FOR_USER_DIRECT_INVOCATION).
-->

## Arguments

`<source-file>:<heading>` — required. The entry to compile. Examples:
- `{memory}/gotchas.md:SetDevice must run before memory alloc`
- `{spec}/09_task_dispatch.md:MIX context SVM coherency`

Optional second arg: `--target=<path>` pre-specifies target file, skipping the
Step 2 candidate search. Useful when target is obvious.

## Protocol — 7 Steps

Each step has an agent judgment call at the accept/reject boundary.
If installed, the supporting CLI at `{gotcha_compile_helper}` does two bounded
things (journal + count sweep); everything else is agent-native Grep/Read/Edit.

Each step has a **Mechanizable** line (what the agent can grep/extract)
and a **Judgment** line (what the agent must decide). Both are always present.

### Step 1 — Structural-encoding probe

Has this lesson already been encoded somewhere structural (helper / procedure /
resident rules / WORKFLOW.md / spec / platform-knowledge / design doc)?

```bash
# CRITICAL: exclude the source file itself from the probe. If the entry lives
# in {memory}/gotchas.md, grepping it will hit the entry's OWN text as a
# "match" — which the classification table treats as REFLECTED → deletion
# without promotion.
SRC_FILE=<source-file of the entry being compiled>
for layer in helpers:{native_helper_dir} procedures:{procedure_dir} \
             resident:{resident_rules} WORKFLOW:WORKFLOW.md \
             gotchas:{memory}/gotchas.md hardware:{memory}/hardware.md \
             spec:{spec} design:{design}; do
  label=${layer%%:*}; path=${layer#*:}
  # grep -rn --exclude="$(basename $SRC_FILE)" <or-pattern-of-terms> $path | head -5
done
```

**Mechanizable**: run grep across probe layers (minus source file).
**Judgment**: is each match actually about the entry's subject, or a coincidental
word collision? Classify:

| Classification | Signal | Action |
|---------------|--------|--------|
| **REFLECTED** | ≥1 hit that's actually about the entry's topic | Delete from source; no promotion. |
| **UNREFLECTED** | No hits, or all coincidental | Proceed to Step 2. |
| **STALE** | Entry references completed milestone/session + no live hits | Promote 1-line essence to `{dev_notes}/captains_log.md`; delete from source. |

**When in doubt prefer UNREFLECTED** — indexing is cheap; deletion is permanent.

### Step 2 — Pick target file AND subsection

#### Step 2a — Classify file-class FIRST (WHAT / HOW / Platform-fact)

**Do this even if `--target=` was specified.** Prior placement may be wrong.

| Entry describes... | File-class | Target |
|---|---|---|
| WHAT the system does — required behavior, upstream binary/API format | WHAT | `{spec}/*.md` |
| HOW your impl decomposes — subsystem/interface/pattern choice | HOW | `{design}/*.md` |
| Runtime-observable fact tied to specific HW register / ioctl / MMIO | Platform-fact | `{memory}/hardware.md` |
| One-time bug-fix record (symptom + fix, not generalizable) | Archive | `{memory}/gotchas_archive.md` |

Counter-check before locking in: write one sentence answering *"if the
underlying system changed tomorrow, would this entry need to change?"*
— Yes → WHAT (external behavior). No, it's about your code → HOW (design).
If the entry spans WHAT+HOW, **split it HERE** (before Step 2b) into two
sub-entries and run the rest of the protocol once per sub-entry.

Write your rubric decision into the journal (Step 7) as `classification_reason`.

#### Step 2b — Pick subsection within the chosen file

```bash
# Extract target file's ToC
grep -n '^#\+ ' <target-file>

# Grep target file for entry's keywords, show surrounding heading
grep -nB 20 '<keyword>' <target-file> | grep '^#\+ ' | tail -3  # per keyword
```

**Mechanizable**: extract ToC, grep for keywords, rank candidate subsections
by heading-level match + keyword density.
**Judgment**: which subsection actually fits the entry's topic? Keyword density
is a heuristic, not a verdict. If none fits, "create new subsection" is valid
(name the new heading AND parent `##` explicitly). "Keep as trailing bucket"
is a fallback that keeps promotion debt — only use when entry genuinely spans
multiple subsections.

### Step 3 — Merge-or-append with sibling content

Read the chosen subsection's current body (heading → next `^#+ `). Compare to
the entry being absorbed:

```bash
# Detect overlap — shared symbols, invariant labels, session refs
grep -oE '(INV-[0-9]+|[A-Z][a-zA-Z]+[A-Z][a-z]+)' <entry-body>
grep -oE '(INV-[0-9]+|[A-Z][a-zA-Z]+[A-Z][a-z]+)' <subsection-body>
# Intersect for overlap signal.
```

**Mechanizable**: detect overlap symbols.
**Judgment**: pick merge strategy:

| Situation | Strategy |
|-----------|----------|
| Entry IS a refinement of an existing bullet | inline-merge: edit the existing bullet in place |
| Entry is ADJACENT but distinct | append-bullet: new bullet after existing content |
| Entry rises to an invariant claim | append-INV: promote to `### INV-<N>: <Title>` form |
| Entry needs its own subsection | append-`###`: new sub-heading block |

Check for contradictions before merging. If the entry refutes an existing claim,
resolve the contradiction — don't append both versions.

### Step 4 — Retarget §-cites

The source entry may contain bare section-cites (`§4`, `§Kernel Launch`) that
referenced the source file's sections. After moving to the target file, these
cites must point to the target file's sections (or be made explicit).

**Mechanizable**: grep the entry body for `§` patterns.
**Judgment**: does each `§N` cite a source-file section, a target-file section,
or a third file? Check both the source file and target file before retargeting.
A bare cite that already exists in the target file is fine; one that only exists
in the source must be retargeted or made explicit.

### Step 5 — Sweep MEMORY_INDEX.md

The entry's keyword(s) may appear in MEMORY_INDEX.md pointers. After moving the
entry, index rows pointing to the old location need updating.

```bash
# Find MEMORY_INDEX.md rows containing the entry's source file or keywords
grep -n "$(basename <source-file>)" "{memory}/MEMORY_INDEX.md"
grep -n '<keyword>' "{memory}/MEMORY_INDEX.md"
```

**Mechanizable**: grep for source file basename and entry keywords.
**Judgment**: for each matching row, decide: update pointer to target file,
split the row (partial overlap — some content stayed, some moved), or leave
(the row's topic is broader and still covered by the source file).

### Step 6 — Count-ledger sweep

If using a CLI tool to track per-category counts:

```bash
# PORTING: if you have a gotcha compile helper, set {gotcha_compile_helper}
# to its native path and run it here. Otherwise delete this command and do the
# count-ledger sweep manually.
# It sweeps MEMORY_INDEX.md for count claims and flags stale numbers.
node "{gotcha_compile_helper}" sweep-counts
# Filter false positives (phase refs, round labels, spelled-out numbers) —
# the agent must judge whether each flagged count is actually a category count.
```

If no CLI tool: manually verify that any count claims in MEMORY_INDEX.md
(e.g., "N entries in §Kernel Launch") still match after absorption.

### Step 7 — Sweep cross-refs TO the source file

Other docs may cite the source file's section by path+heading. After absorption,
these cross-refs are stale.

```bash
# Find all cross-refs to the source file (excluding the source itself and audit logs)
grep -rn "$(basename <source-file>)" . \
  --include="*.md" --exclude="$(basename <source-file>)" | head -20
```

**Judgment**: exclude compile journal entries and historical promotion logs
(audit-trail files, not live cross-refs). Retarget live cross-refs to the
new location.

Then journal the run:

```bash
# PORTING: if you have a gotcha compile helper, use it here.
# Otherwise record the fields below in a structured note in captains_log.
node "{gotcha_compile_helper}" journal '<json>'
```

**Journal schema** (required fields):

| Field | Required | Notes |
|-------|----------|-------|
| `classification` | ✓ | REFLECTED / UNREFLECTED / STALE |
| `classification_reason` | ✓ | Which rubric row applied + counter-check answer |
| `source_file` | ✓ | Source gotchas file basename |
| `target_file` | If UNREFLECTED | Target file basename |
| `notes` | — | Merge strategy, contradictions resolved |
| `index_updates` | — | MEMORY_INDEX.md rows modified |
| `entries_absorbed` | — | Count of entries compiled in this run |

## Pitfalls

| Pitfall | Fix |
|---------|-----|
| Skipping the file-class rubric (Step 2a) | Prior placement is wrong ~25% of the time. Always classify from scratch. |
| "Keep as trailing bucket" as default | This is a last resort, not a shortcut. If you can't place it, the entry may need splitting (Step 2a) or the target file needs a new subsection (Step 2b). |
| Merging without checking for contradictions (Step 3) | Two bullets in the same subsection with opposite claims are worse than the original ambiguity. |
| Skipping the §-cite retarget (Step 4) | Bare §-cites in the absorbed entry now point nowhere. Future agents following the cite land in the wrong place or get a 404. |
| Partial MEMORY_INDEX sweep (Step 5) | Only updating the exact-match row leaves split-topic rows stale. Read the full topic block for each matching heading. |
| Forgetting cross-ref sweep (Step 7) | Other docs citing the source section now point at a heading that may no longer hold the content. |
| Omitting `classification_reason` from journal | The journal is the audit trail. "UNREFLECTED" alone tells you nothing about why in the future. |
