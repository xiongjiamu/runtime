---
NOT_FOR_USER_DIRECT_INVOCATION: true
---
# Consolidate Memory — Four-Op Action Layer

Router for compile / promote / correct / retire (ops defined in
`memory/memory_consolidation.md §1`). Detect-only pair: `/lint-memory`.
This skill **dispatches**; canonical rules/thresholds/invariants live upstream.

**Extensible by design** — `compile` has two arms today (`feedback`, `gotcha`).
Add a new arm only when a memory type matures to a repeatable protocol.

<!--
PORTING INSTRUCTIONS:
1. Replace {memory_mode} with AUTO-MEMORY or REPO-ONLY.
2. Replace {native_helper_dir}/state.cjs with the selected native state helper path.
3. For AUTO-MEMORY mode, replace {auto_memory_print_command} with a command that
   prints the platform's auto-memory directory. For REPO-ONLY, leave it empty
   and source feedback from {memory}/.
4. Replace `memory/memory_clusters/<cluster>/` with your project's compiled-memory
   directory layout. Default builder naming: memory/memory_clusters/
5. Replace `{spec}/{invariant-catalog}.md` with your pinned invariant target file
   (e.g., spec/06_invariants.md). The target must be a SINGLE pinned catalog.
6. Replace {procedure_dir}/consolidate-memory/lib with the selected native
   procedure helper directory. Lib shell scripts must be installed separately —
   they are not shipped inline here. See §Lib scripts below.
7. Save to the selected native procedure directory as a subskill
   (NOT_FOR_USER_DIRECT_INVOCATION).
-->

## Arguments

`<op> [args]` — required.

| Op | Automated? | Usage |
|----|------------|-------|
| `compile feedback` | ✓ | Absorb new `feedback_*.md` → `{memory}/memory_clusters/<cluster>/_RULE.md`. |
| `compile gotcha <source>:<heading> [--target=<path>]` | ✓ (delegates) | Pass-through to `/compile-gotcha`. |
| `promote gotcha <section>` | ✓ (user-gated per §4) | Move recurring gotcha → spec invariant (`{memory}/gotchas.md` → `{spec}/{invariant-catalog}.md §INV-<N>`). |
| `promote` (other paths) / `correct` / `retire` | — | Manual — see §Non-automated ops. |

---

## Op: `compile feedback`

Resolve the feedback root from the selected memory mode. AUTO-MEMORY uses the
platform's agent-side memory directory. REPO-ONLY uses repo `{memory}/`.

```bash
MEMORY_MODE="{memory_mode}"
AUTO_MEMORY_PRINT="{auto_memory_print_command}"
if [ "$MEMORY_MODE" = "AUTO-MEMORY" ] && [ -n "$AUTO_MEMORY_PRINT" ]; then
  AUTO=$($AUTO_MEMORY_PRINT 2>/dev/null)
else
  AUTO=""
fi
if [ -n "$AUTO" ]; then
  FEEDBACK_ROOT="$AUTO"
else
  FEEDBACK_ROOT="{memory}"
fi
echo "FEEDBACK_ROOT=$FEEDBACK_ROOT"
```

### Step 0 — Threshold report (advisory)

```bash
MEMORY_MODE="{memory_mode}"
STATE_HELPER="{native_helper_dir}/state.cjs"
AUTO_MEMORY_PRINT="{auto_memory_print_command}"
if [ "$MEMORY_MODE" = "AUTO-MEMORY" ] && [ -n "$AUTO_MEMORY_PRINT" ]; then
  AUTO=$($AUTO_MEMORY_PRINT 2>/dev/null)
else
  AUTO=""
fi
FEEDBACK_ROOT=$([ -n "$AUTO" ] && echo "$AUTO" || echo "{memory}")
LAST=$(node -e "const s=require(process.argv[1]).readState(); console.log(s.last_consolidate_memory_compile_feedback || '1970-01-01')" "$STATE_HELPER")
LAST_MARKER=$(mktemp)
node -e "const fs=require('fs'),ts=new Date(process.argv[2]||'1970').getTime();fs.utimesSync(process.argv[1],ts/1000,ts/1000)" "$LAST_MARKER" "$LAST" 2>/dev/null || true
find "$FEEDBACK_ROOT" -maxdepth 1 -name 'feedback_*.md' -newer "$LAST_MARKER" -type f 2>/dev/null |
  while IFS= read -r f; do basename "$f"; done | sort
rm -f "$LAST_MARKER"
```

Report the count. Canonical thresholds in `memory_consolidation.md §5` —
this step is informational, not a gate.

### Step 1 — Delegate or perform classification

Bounded lookup against 9 fixed clusters. If the platform has a fresh-context
subagent/reviewer mechanism, delegate this classification there. Otherwise do
the classification manually in the current session and record that no external
classifier was available.

```
Thoroughness: quick

Question: Classify each file below into one of clusters A-I.

Files: <list from Step 0, one per line>

Clusters (full labels in {memory}/memory_clusters/<letter>_*/_RULE.md):
  A_review (audit), B_evidence (evidence not reasoning), C_truth (on disk),
  D_skill_harness (skill-first), E_test (taxonomy/coverage), F_hw_deploy,
  G_perf (observe first), H_philosophy (attention budget), I_tooling_scope.

Return format: JSON array [{file, cluster: A-I, confidence: high|medium|low, reason}]

Out of scope: synthesis, rule-writing. Classification only.
```

### Step 2 — Review classifications

For each `confidence: low` (or `high` that reads wrong on inspection): read
the feedback file (≤60 lines). Reassign if an A-I match is clear — judge by
the file's rule topic, not surface vocabulary. **If no A-I fits AND the theme
is recurring → STOP, surface to user** — a new cluster is a structural
decision, not a compile action. Do not create cluster J autonomously.

### Step 3 — Synthesize per cluster

For each cluster with new members:
1. Read existing `_RULE.md` + each new feedback file.
2. **Absorb, don't append** (`harness-design.md §Rule 4`):
   merge / sharpen / retire / add. Most feedback sharpens an existing line;
   new bullets only for genuinely new slots.
3. Update `## Archived sources` list at the bottom of `_RULE.md` with
   one-line entries for the new files.

### Step 4 — Archive source files (dual-side)

**Run once per touched cluster, with literal substitution.** Substitute
`<cluster>` with the full directory name (`A_review`, not `A`) and
`<absorbed files>` with **only the files absorbed into that cluster** —
batching across clusters corrupts the audit trail.

```bash
MEMORY_MODE="{memory_mode}"
AUTO_MEMORY_PRINT="{auto_memory_print_command}"
if [ "$MEMORY_MODE" = "AUTO-MEMORY" ] && [ -n "$AUTO_MEMORY_PRINT" ]; then
  AUTO=$($AUTO_MEMORY_PRINT 2>/dev/null)
else
  AUTO=""
fi
FEEDBACK_ROOT=$([ -n "$AUTO" ] && echo "$AUTO" || echo "{memory}")
for f in <absorbed files>; do
  mv "$FEEDBACK_ROOT/$f" "{memory}/memory_clusters/<cluster>/"
  [ -n "$AUTO" ] && rm -f "{memory}/$f"
done
```

In AUTO-MEMORY mode, sync hooks may mirror Edit/Write but not unlink; both sides
must be cleaned or the mirror can resurface on next sync. In REPO-ONLY mode,
`{memory}/` is the only source. The archived file lives
under `memory_clusters/<cluster>/` (audit trail, distinct from the `_RULE.md`
rule form).

### Step 5 — Update MEMORY.md + MEMORY_INDEX.md indices

1. **MEMORY.md** — update the `### Compiled feedback rules` count and
   re-read the 9-bullet cluster list; sharpen any tag-line that no longer
   matches its `_RULE.md`.
2. **MEMORY_INDEX.md §Uncompiled feedback** — prune rows for every absorbed
   file. After Step 4 moves them into `memory_clusters/<cluster>/`, those
   rows are stale and will trip `/lint-memory` Check 1 on next audit.

### Step 6 — Verify + stamp (CR-7)

Failures accumulate in `/tmp/consolidate_memory_verify_fail.log`, not a
shell variable — bash tool calls run in fresh subshells (vars don't persist),
so a shell-variable gate would always read empty and silently stamp over failures.

#### Step 6a — Initialize fail log (run at the start of EVERY verify pass)

```bash
rm -f /tmp/consolidate_memory_verify_fail.log
```

#### Step 6b — Per-cluster verify (run ONCE per touched cluster)

```bash
MEMORY_MODE="{memory_mode}"
AUTO_MEMORY_PRINT="{auto_memory_print_command}"
if [ "$MEMORY_MODE" = "AUTO-MEMORY" ] && [ -n "$AUTO_MEMORY_PRINT" ]; then
  AUTO=$($AUTO_MEMORY_PRINT 2>/dev/null)
else
  AUTO=""
fi
FAIL_LOG=/tmp/consolidate_memory_verify_fail.log
for f in <absorbed files>; do
  test -f "{memory}/memory_clusters/<cluster>/$f"  || echo "MISSING: $f" >> "$FAIL_LOG"
  [ -z "$AUTO" ] || test ! -f "$AUTO/$f"            || echo "LEAK(\$AUTO): $f" >> "$FAIL_LOG"
  test ! -f "{memory}/$f"                           || echo "LEAK({memory}/): $f" >> "$FAIL_LOG"
  grep -qF "$f" "{memory}/memory_clusters/<cluster>/_RULE.md" \
    || echo "UNCITED: $f" >> "$FAIL_LOG"
  grep -qF "\`$f\`" {memory}/MEMORY_INDEX.md \
    && echo "UNPRUNED_INDEX: $f" >> "$FAIL_LOG" || true
done
```

#### Step 6c — Global verify (run ONCE after all per-cluster blocks)

```bash
FAIL_LOG=/tmp/consolidate_memory_verify_fail.log

# MEMORY.md compiled-feedback count must match archived files on disk
ARCHIVED=$(find {memory}/memory_clusters -name 'feedback_*.md' -not -name '_RULE.md' | wc -l)
LEDGER=$(sed -n '/^### Compiled feedback rules/,/^### /p' {memory}/MEMORY.md | grep -oE '^[0-9]+' | head -1)
if [ -z "$LEDGER" ]; then
  echo "LEDGER_STALE: MEMORY.md §Compiled feedback rules ledger-line missing (filesystem has $ARCHIVED)" >> "$FAIL_LOG"
elif [ "$ARCHIVED" != "$LEDGER" ]; then
  echo "LEDGER_STALE: MEMORY.md says $LEDGER compiled, filesystem has $ARCHIVED" >> "$FAIL_LOG"
fi

wc -l {memory}/memory_clusters/*/_RULE.md   # >400 = oversize canonical
if [ -s "$FAIL_LOG" ]; then
  echo "=== VERIFY FAILED ==="
  cat "$FAIL_LOG"
  echo "Resolve above before stamping (CR-7)."
fi
```

#### Step 6d — Stamp (gated on empty fail log)

On any `MISSING` / `LEAK` / `UNCITED` / `UNPRUNED_INDEX` / `LEDGER_STALE`
line, fix the root cause and **re-run 6a → 6b → 6c** together. On clean pass:

```bash
FAIL_LOG=/tmp/consolidate_memory_verify_fail.log
if [ -s "$FAIL_LOG" ]; then
  echo "REFUSING to stamp — $FAIL_LOG non-empty; resolve failures first."
  cat "$FAIL_LOG"
else
  node -e "
  const { updateState } = require('{native_helper_dir}/state.cjs');
  let stamp = null;
  if (!updateState(s => {
    stamp = new Date().toISOString();
    s.last_consolidate_memory_compile_feedback = stamp;
  })) process.exit(1);
  console.log('last_consolidate_memory_compile_feedback ←', stamp);
  "
  rm -f "$FAIL_LOG"
fi
```

Report: clusters touched, files absorbed, `_RULE.md` line deltas.

---

## Op: `compile gotcha`

Pass-through to `/compile-gotcha <source>:<heading> [--target=<path>]`.
That skill owns the 7-step atomic semantic refactor. Do not re-implement here.

---

## Op: `promote gotcha <section>`

Move a recurring gotcha from `{memory}/gotchas.md` to a canonical invariant
in `{spec}/{invariant-catalog}.md` (single pinned catalog). Conventions
(recurrence counter, pointer-stub format, INV ID scheme) canonical in
`memory_consolidation.md §1.1` — skill body operationalizes; do not duplicate
conventions here.

**Scope note**: this Op covers the gotcha → spec-invariant path only.
Adjacent promotion flows:
- Raw `feedback_*.md` → resident rules / harness-design.md / WORKFLOW.md / pitfall tables
  → handled by `/optimize-harness quick` Q3.
- Raw `feedback_*.md` → `memory_clusters/<cluster>/_RULE.md`
  → handled by the `compile feedback` arm above.

Arg: `<section>` = the `### ` heading slug in `gotchas.md` (verbatim, without `### `).

### Step 1 — Verify recurrence

Read the gotcha entry. Pick ONE distinctive keyword/phrase.

```bash
HEADING="<paste the exact gotcha heading text, without the leading '### '>"
KEYWORD="<paste the distinctive keyword here>"
# PORTING: install count_recurrence.sh in {procedure_dir}/consolidate-memory/lib/
# It walks captain's log, handles both ## S<N> and legacy date-format headings,
# IGNORECASE for casing drift. Outputs SESSIONS and FEEDBACK shell vars.
eval "$(bash {procedure_dir}/consolidate-memory/lib/count_recurrence.sh "$KEYWORD")"
echo "distinct-sessions=$SESSIONS feedback-files=$FEEDBACK (informational)"
```

- `SESSIONS >= 3` → recurrence fires; proceed to Step 2.
- `SESSIONS < 3` AND `FEEDBACK == 0` AND user has NOT explicitly flagged → STOP.
- `SESSIONS < 3` AND (`FEEDBACK >= 1` OR user explicitly flagged) → user-flag
  path applies. Record bypass reason in the Step 3 proposal.

### Step 2 — Compute next INV

**Target is pinned to `{spec}/{invariant-catalog}.md`** — the single central
invariant catalog. Cross-file INV namespaces create ambiguous unqualified refs.
If the gotcha is subsystem-specific, land the canonical INV in the catalog and
add a cross-ref from the subsystem spec file.

```bash
# Max-in-use + 1 (not count+1 — retired IDs leave gaps; count+1 would collide)
# PORTING: install next_inv_id.sh in {procedure_dir}/consolidate-memory/lib/
# pointing at your {spec}/{invariant-catalog}.md
NEW_ID=$(bash {procedure_dir}/consolidate-memory/lib/next_inv_id.sh)
echo "next ID: $NEW_ID"
```

### Step 3 — Propose rewrite (user-gated)

Via `AskUserQuestion` — this skill is user-gated for semantic promote.

**`AskUserQuestion` is a deferred tool** — load its schema via ToolSearch
before calling it (`ToolSearch(query: "select:AskUserQuestion", max_results: 1)`).
If load fails, fall back to printing a visible `[promote-gotcha proposal]` block
and STOP for user reply on their next turn.

Show:
1. **Target file + new INV heading** — the canonical form to insert.
2. **Full INV body** — behavioral rewrite of the gotcha (WHAT must hold, WHY,
   violation mode). Gotcha prose is impl-flavored; spec form must be behavioral.
3. **Pointer-stub** — one-line replacement for `gotchas.md`.
4. **Recurrence evidence** — `distinct-sessions=<N>` OR "user-flagged bypass (reason: …)".

User answers `Yes` → Step 4. `No` → abort, leave gotcha in place.

### Step 4 — Apply edit

**Re-compute `NEW_ID` first** — the user-gate pause can be long enough that
another session has landed an INV, making the cached Step-2 value collide.

```bash
HEADING="<same literal as Step 1>"
KEYWORD="<same literal as Step 1>"
NEW_ID=$(bash {procedure_dir}/consolidate-memory/lib/next_inv_id.sh)
echo "inserting: $NEW_ID for heading '$HEADING'"
```

1. **Insert canonical invariant** into `{spec}/{invariant-catalog}.md`. Place
   after the last `### INV-<M>` in the most-related topic block. Heading format:
   `### $NEW_ID: <Title>` (colon-suffix). If gotcha is subsystem-specific, add
   cross-ref from subsystem spec file back to canonical INV.
2. **Replace gotcha body** in `{memory}/gotchas.md` with the pointer-stub format
   (heading verbatim, one-line body citing the new canonical). Do NOT delete heading.

### Step 5 — Verify (CR-7)

```bash
HEADING="<same literal>"
KEYWORD="<same literal>"
NEW_ID="<the value Step 4 actually inserted>"
# PORTING: install verify_promote.sh in {procedure_dir}/consolidate-memory/lib/
# Checks keyword retention in both files, new INV heading present exactly once,
# pointer + keyword-retention line scoped to THIS gotcha's section.
bash {procedure_dir}/consolidate-memory/lib/verify_promote.sh \
  "$HEADING" "$KEYWORD" "$NEW_ID"
```

Clean pass → stamp done. Any fail → revert or fix before declaring complete.

### Pitfalls

| Pitfall | Why it matters |
|---------|---------------|
| Deleting the gotcha heading instead of leaving a stub | Breaks grep-landing for keyword searches. Stub body collapses; heading stays verbatim. |
| Promoting on a single observation | First session = novelty, second = coincidence, third = pattern. Single-session gotchas stay as gotchas. |
| Introducing `INV-<SUBSYSTEM>-<N>` scheme | File path already carries subsystem; cross-file INV namespaces create ambiguous refs. |
| Computing `NEXT` from loaded context | Always re-grep immediately before Step 4 — another session may have landed an INV at the gate. |
| Writing the spec body in impl-prose | Spec is behavioral contract. If you can't state "must hold / violation mode", the gotcha isn't ready. |
| Grepping a non-distinctive keyword in Step 1 | Generic terms match dozens of sessions for unrelated reasons → false-positive recurrence. |
| Folding feedback-file count into recurrence | `recurrence` is agent-observed session count only. Feedback file is user-flag evidence (orthogonal OR-branch), NOT an extra tick. |

---

## Non-automated ops

| Op | Handler today |
|----|---------------|
| `promote` (non-gotcha paths) | Manual per `memory_consolidation.md §1 + §5`. Covers promotions NOT on the gotcha→spec path. |
| `correct` | Manual for semantic contradictions. Mechanical cases (broken refs, stale refs, mirror drift) are detected by `/lint-memory` Checks 1/3/7. |
| `retire` | Manual per `§1 + §6 CR-1`. `/lint-memory` Check 2 `STALE` classification covers orphans with completed-milestone refs and no live structural hits. |

---

## Cadence

Canonical cadence table + prompt-and-act rationale in `memory_consolidation.md §3`.
Canonical per-cluster compile triggers in `memory_consolidation.md §5`.
Invocation is manual or same-turn from `/optimize-harness` Q6 on user `Yes`.
The Step 6d state stamp is a self-observation clock, not a gate input.

Two threshold surfaces measure different things:

| Surface | Axis | Fires |
|---------|------|-------|
| Cadence hook threshold (`backlogCount=5`, project-specific) | Delta since last `/optimize-harness` | `/optimize-harness quick\|full` |
| `memory_consolidation.md §5` (≥3 new files in one cluster OR >30d OR `_RULE.md` >400 lines) | Per-cluster compile pressure | Step 0 threshold report (advisory) |

---

## Lib scripts

These scripts contain project-specific logic and **cannot be generically templated** in
the builder — they must be authored per-project. They are not shipped in the builder.

**Why not shipped**: each script encodes project decisions (captains_log format, INV ID
scheme, spec invariant catalog path) that vary across projects. A generic placeholder
would silently fail or produce wrong results. Port by writing project-specific implementations
under `{procedure_dir}/consolidate-memory/lib/` before using the `promote gotcha` op.

| Script | Location | Purpose | What to implement |
|--------|----------|---------|-------------------|
| `count_recurrence.sh` | `{procedure_dir}/consolidate-memory/lib/` | Walks captain's log, counts distinct sessions mentioning a keyword | Grep `{dev_notes}/captains_log.md` for the keyword (IGNORECASE); count distinct `## S<N>` / `## Session <N>` headings that contain a match; output `SESSIONS=<N> FEEDBACK=<N>` |
| `next_inv_id.sh` | `{procedure_dir}/consolidate-memory/lib/` | Greps `{spec}/{invariant-catalog}.md` for max INV-N, returns N+1 | Read the catalog, extract all `### INV-<N>:` headings, find max N, echo `INV-$(N+1)` |
| `verify_promote.sh` | `{procedure_dir}/consolidate-memory/lib/` | 4-check verification after promote gotcha (Step 5) | Args: `<heading> <keyword> <NEW_ID>`; check: keyword still in spec, keyword in gotchas stub, `$NEW_ID` heading appears exactly once in catalog, pointer-stub in gotchas cites `$NEW_ID` |

---

## Pitfalls

| Pitfall | Why it matters |
|---------|---------------|
| Bypassing `/subagent survey` — classifying in main context | Wastes main-context tokens on a bounded lookup AND biases classification with loaded priors. |
| `rm` archived `feedback_*.md` instead of `mv` to cluster dir | CR-1 (information preservation). Source file IS the audit trail — archive it, don't drop it. |
| Forgetting Step 6d stamp when Steps 1-5 completed cleanly | Step 0's `newermt "$LAST"` reads from 1970 forever — every subsequent run rescans every file. |
| Re-running only a subset of 6a/6b/6c after a fix | 6b and 6c both append to `$FAIL_LOG`, never clear. Skipping 6a means stale failures persist. Always re-run all three. |
| Two concurrent sessions running `compile feedback` against the same cluster | Step 3 is a read-modify-write with no lock — last writer wins, earlier absorption disappears silently. |
