# memory/ — Repo-visible Agent Memory

This directory stores the repo-visible memory files used by the harness.

In **REPO-ONLY** mode, this directory is the source of truth.
In **AUTO-MEMORY** mode, this directory mirrors the selected platform's
auto-memory location. Record the chosen mode, auto-memory path, and helper
paths in `MEMORY.md`, `MEMORY_INDEX.md`, and `PROJECT.md` during init.

**Read [`architecture.md`](architecture.md) first** — it is the single source
of truth for:

- §1 what counts as memory (category taxonomy + membership test)
- §3 canonical layout (flat `memory/` + sanctioned subdir allow-list)
- §4 naming contracts (prefix / literal / glob / ad-hoc)
- §5 canonical side + mirror rule (points at `memory-canonical.cjs`)
- §6 3-axis taxonomy + per-class table
- §7 lifecycle transitions between categories
- §8 dormancy audit (five retrieval paths)
- §9 SSOT whitelist + exit-test grep
- §10 what memory does NOT own

If AUTO-MEMORY mode is selected, the classifier, sync hook/procedure, and
wrong-direction drift recovery path live in the selected native harness surface.
If REPO-ONLY mode is selected, no auto-memory sync procedure should be active.

Do not re-specify layout, naming, or mirror rules in files other than the
whitelist in `architecture.md §9` — downstream files cite by § instead.
