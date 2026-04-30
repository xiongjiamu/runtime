<!--
Starter Template: Memory Content Contracts
Per-file-kind grammar for memory-data surfaces.

PORTING INSTRUCTIONS:
1. Replace {memory}/ with your repo memory directory (default: memory/).
2. Replace {dev_notes}/ with your dev notes directory.
3. M+2 captains_log contract: set {SESSION_THRESHOLD} to your project's
   adoption-start session number (grandfather pre-adoption log entries).
   New projects: use 1 (all sessions apply, no grandfathering needed).
4. M+6 scan surface: update the file list to match your actual memory paths.
5. M+6 whitelist: update paths to match your project's directory layout.
6. Replace {harness_contracts_path}, {harness_design_doc},
   {bookkeeping_contract_path}, {workflow_doc_dir}, {resident_rules}, and
   {timeline_scan_helper} with selected native/project paths.
7. The bookkeeping_doc_contract.md reference in M+1/M+2/M+3 rows is a harness
   design-notes file. Replace the link target with the path selected for this
   project, or replace it with an in-file contract if no separate source exists.
-->

# Memory Content Contracts

Per-file-kind grammar for memory-data surfaces — the "what does THIS
file's body look like?" layer. Aggregates pointers to canonical rule
sources for contracts that live elsewhere, and holds new per-file-
kind rules in-place when no upstream home exists.

**Sibling file**: `{harness_contracts_path}` (created by the project if needed;
covers the harness side of the same authority split).
See [`{memory}/architecture.md §10`](architecture.md) for system-level
taxonomy. Primitive-construction rules live in `{harness_design_doc}` when the
project keeps a separate harness design document.

**Audited by**: `/lint-memory` (M+1..M+6).

## Contracts

| Kind | Canonical rule source | Enforcement |
|------|-----------------------|-------------|
| `session_state.md §Current Position` | [`bookkeeping_doc_contract.md §Templates`]({bookkeeping_contract_path}) | M+1 (rewrite-in-place, ≤3 sentences, single `P<p> DONE` token or single `P<q> IN PROGRESS` marker, never both) |
| `session_state.md §M{N} Phase snapshot` | `bookkeeping_doc_contract.md §Templates` | **Deferred** — grammar grounding requires more phase-snapshot data than currently exists; one source over-fits |
| `session_state.md §Pending` | `bookkeeping_doc_contract.md §Doc roles` | **Deferred** — prune-discipline is human-driven; automated check needs a "promoted vs stale" predicate the contract does not yet specify |
| `captains_log.md` trigger-prefix format | `bookkeeping_doc_contract.md §Replay-grade triggers` | M+2 (every `## S<N>` heading after S{SESSION_THRESHOLD} must match `## S<N> — \[triggers: [a-e]( *, *[a-e])*\]`; pre-{SESSION_THRESHOLD} grandfathered) |
| `master_plan/M{N}/README.md` Status line | [`{workflow_doc_dir}/planning.md §Doc Contract`]({workflow_doc_dir}/planning.md) | M+3 |
| Uncompiled `feedback_*.md` frontmatter | `{memory}/architecture.md §4` | M+4 |
| `gotchas.md` section + keyword-index | existing convention (this file pins it) | M+5 |
| Memory-origin timeline rationing | THIS FILE (new rule — shared with harness side) | M+6 |

## M+6 — Memory-side timeline rationing

Same rule as `/lint-harness` H9, applied to the memory-origin
surface. Files outside the whitelist must not cite `M<N>` or `S<N>`
except in the narrow "as recorded in captains_log S<N>" provenance
form or inside a verbatim quote block.

**Memory-side scan surface**: `{memory}/memory_clusters/<cluster>/_RULE.md`,
`{memory}/MEMORY.md`, `{memory}/MEMORY_INDEX.md`, `{memory}/architecture.md`,
`{memory}/memory_consolidation.md`, `{memory}/gotchas.md`, `{memory}/hardware.md`,
`{memory}/content_contracts.md` (this file), and any other `{memory}/*.md`
not in the whitelist.

**Whitelist** (shared with `/lint-harness` H9 — same lib, different
invocation):

1. `{dev_notes}/captains_log.md`
2. `{dev_notes}/session_state.md`
3. `{dev_notes}/master_plan/**/README.md`
4. `{memory}/lessons_learned.md` (or `{dev_notes}/lessons_learned.md` — whichever path the project chose)
5. `{memory}/lessons_learned_promoted.md` (or `{dev_notes}/lessons_learned_promoted.md`)
6. selected harness design-note files carrying a prose header
   `**Timeline-scoped**: yes` in its first 30 lines
7. `$AUTO/feedback_*.md` (pre-compile)

**Sanctioned-TODO exemption**: `TODO(S<N>):`, `// TODO(S<N>):`, and
`# TODO(S<N>):` markers are whitelisted regardless of file (per
`{resident_rules}` No Silent Deferrals rule's sanctioned mark form). Bare
`TODO:` (no S<N>) is still flagged.

**Library**: `{timeline_scan_helper}`
(single rule definition; both M+6 and H9 invoke it with different
surface lists).
