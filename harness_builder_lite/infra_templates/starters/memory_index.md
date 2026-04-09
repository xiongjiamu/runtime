# Starter Template: Memory Retrieval Index
#
# Used by harness-init.md Step 2b to initialize memory system (T0).
# Replace ALL {placeholder} variables with project-specific values.
# Delete commented-out sections that don't apply to your project.
# Default directories: memory/, dev_notes/, spec/, design/, investigations/, reference/

# Memory Retrieval Index

> Topic-organized pointers into all 5 tiers. Load this when you need to find
> what to read before a task. Each entry points to a file — don't duplicate content here.

## How to Use

1. Find your topic below
2. Load the files listed under that topic
3. Tier markers: **(T0)** identity, **(T1)** operational, **(T2)** semantic, **(T3)** episodic, **(T4)** reference

## Maintaining This Index

When you create or update a memory file:
1. Add/update its entry under the relevant topic(s) — one file can appear under multiple topics
2. For large files (200+ lines), add grep terms: `search: "keyword1", "keyword2"`
3. Keep entries under 150 chars — this is an index, not content
4. When retiring a memory file, remove its entries here too

---

## Project Status
- [MEMORY.md](MEMORY.md) **(T0)** — identity, current status, skill table
- [session_state.md](../{dev_notes}/session_state.md) **(T3)** — milestone tracking, latest sessions
- [captains_log.md](../{dev_notes}/captains_log.md) **(T3)** — session narrative (large — search, don't load)

## Bug Patterns & Gotchas
- [gotchas.md](gotchas.md) **(T1)** — known bug patterns, prevention rules

## Methodology & Process
<!-- SETUP AGENT: Add this entry after creating lessons_learned.md in Step 7:
- [lessons_learned.md](../{dev_notes}/lessons_learned.md) **(T3)** — methodology insights, pending promotion
-->

<!-- SETUP AGENT: The sections below are templates for tiers that emerge as the
     project grows. Uncomment and fill in sections accepted during Step 2d interview.
     Delete sections that don't apply. Add project-specific topics as work progresses. -->

<!-- ## [Domain Topic] — T1 operational + T2 semantic
- [{topic}.md]({topic}.md) **(T1)** — platform/domain facts (created when needed)
- [{spec}/README.md](../{spec}/README.md) **(T2)** — spec overview -->

<!-- ## Architecture & Design — T2 semantic
- [ARCHITECTURE.md]({implementation}/ARCHITECTURE.md) **(T2)** — subsystem boundaries
- [{design}/](../{design}/) **(T2)** — design docs (invariants, mechanisms, interfaces) -->

<!-- ## External References — T4 reference
- [{reference}/](../{reference}/) **(T4)** — reference implementation analysis -->
