<!--
Starter Template: Memory Retrieval Index
Used by harness-init.md Step 2b to initialize memory system (T0).
Replace ALL {placeholder} variables with project-specific values.
Delete commented-out sections that don't apply to your project.
Default directories: memory/, dev_notes/, spec/, design/, investigations/, reference/
-->

# Memory Retrieval Index

> Topic-organized pointers into all memory tiers and companion roots. Load this when you
> need to find what to read before a task. Each entry points to a file — don't duplicate content here.
>
> If a recall hook/procedure is installed, it reads this file to emit keyword
> hints when your prompt or file path matches an indexed topic. To get useful
> hints: write entries with distinctive keywords (domain terms, API names, file
> basenames) — not generic phrases like "important stuff".

## How to Use

1. Find your topic below
2. Load the files listed under that topic
3. Tier markers: **(T0)** identity, **(T1)** operational, **(T2)** semantic, **(T3)** episodic, **(T4)** reference

## Maintaining This Index

When you create or update a memory file:
1. Add/update its entry under the relevant topic(s) — one file can appear under multiple topics
2. **For recall hooks/procedures**: use backtick-wrapped keywords and file refs
   in entries. The shipped recall implementation parses backticked identifiers
   (`\`DatabasePool\``, `\`config.yaml\``, `\`initCluster\``) and
   `grep <desc>: \`keyword1, keyword2\`` lines. Write domain terms, API names,
   and file basenames — generic words like "important" don't trigger hints.
3. If an active gotcha or feedback-derived rule affects a domain topic, include
   that memory file in the topic row, not only in the general catalog.
4. Keep entries under 150 chars — this is an index, not content
5. When retiring a memory file, remove its entries here too

When the user explicitly asks the agent to read a durable doc/ref/spec because
it matters beyond the current turn, add a retrieval row here. Store pointers,
not copied content. Use:
- **T2** for repo specs, design, architecture, contracts, and behavior docs
- **T4** for external/vendor/reference implementation docs
- **T3** only when the file is intentionally used as historical/session context

Do not index transient logs, generated outputs, raw command output, test run
logs, or scratch notes unless the user explicitly promotes them.

---

## Project Status
- [MEMORY.md](MEMORY.md) **(T0)** — identity, current status, skill table
- [session_state.md]({dev_notes}/session_state.md) **(T3)** — milestone tracking, latest sessions
- [captains_log.md]({dev_notes}/captains_log.md) **(T3)** — session narrative (large — search, don't load)

## Bug Patterns & Gotchas
- [gotchas.md](gotchas.md) **(T1)** — known bug patterns, prevention rules
- [gotchas_archive.md](gotchas_archive.md) **(T1)** — retired gotcha entries with preserved reasoning

## Memory System
- [architecture.md](architecture.md) **(T1)** — canonical memory blueprint: `categories`, `tiers`, `layout`, `naming contracts`, `canonical side`, `mirror rule`, `lifecycle`, `dormancy audit`
- [content_contracts.md](content_contracts.md) **(T1)** — per-file-kind grammar (`session_state`, `captains_log`, `master_plan`, `feedback_*`, `gotchas`, timeline rationing)
- [memory_consolidation.md](memory_consolidation.md) **(T1)** — maintenance ops: `compile`, `promote`, `correct`, `retire`, cadence thresholds, autonomy matrix

## Feedback System
- [feedback_README.md](feedback_README.md) **(T1)** — `feedback_*.md` convention, frontmatter contract (M+4), lifecycle (written → compiled → archived)

## Methodology & Process
- [lessons_learned.md](lessons_learned.md) **(Process artifact)** — unpromoted methodology insights; loaded by `/optimize-harness quick` Q2, not on general recall (see memory.md §Tier 1 Files)
- [agent_lessons.md](agent_lessons.md) **(T1)** — cross-project transferable dev insights (complements project-specific lessons_learned)

## Implementation Tracking
- [implementation_status.md](implementation_status.md) **(T1)** — subsystem status, test counts; updated by `/sync-docs`

<!--
SETUP AGENT: The sections below are TEMPLATES for project-specific topics.
Uncomment and populate sections accepted during Step 2d interview.
Delete sections that don't apply. These are NOT live references — they are
scaffolding for the init agent to fill in.

To add a domain topic section:
  ## [Your Topic Name]
  - [topic_file.md](topic_file.md) **(T1)** — description with `keyword1`, `keyword2`

To add spec/design pointers:
  ## Architecture & Design
  - [ARCHITECTURE.md]({implementation}/ARCHITECTURE.md) **(T2)** — subsystem boundaries
  - [{design}/]({design}/) **(T2)** — design docs

To add external references:
  ## External References
  - [{reference}/]({reference}/) **(T4)** — reference implementation analysis
-->

### Feedback by Context

<!-- NOTE: heading level MUST be ### (H3) — consumers grep for "### Feedback.*by Context"
to extract the feedback file table (memory_sync_rule.md, lint-memory Check 7).
Lifecycle and promotion gates are in memory_system.md §Feedback File Lifecycle.
Add rows as feedback files are written during sessions. -->

| Situation | Feedback file | One-line cue |
|-----------|---------------|--------------|
<!-- (populated during sessions as feedback is captured) -->
