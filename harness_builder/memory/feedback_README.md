<!--
Starter Template: Feedback Files README
Explains the feedback_*.md convention, frontmatter contract, and lifecycle.
This file ships in memory/ so new project members understand the pattern.
-->

# Feedback Files — Convention + Lifecycle

`feedback_*.md` files are the agent's per-topic behavioral feedback store.
They live in the platform's per-project auto-memory directory
when AUTO-MEMORY mode is active; record that selected path in `MEMORY.md` and
`PROJECT.md`. In REPO-ONLY mode they live under repo `memory/` and are versioned
project content: do not store private, user-sensitive, secret, or machine-local
feedback there. Keep sensitive feedback in the current conversation or an
approved private store instead, and record only a non-sensitive policy summary
in repo memory when needed.

## What feedback files capture

Each file records BEHAVIORAL FEEDBACK on a single topic — a correction,
a confirmed approach, or a validated judgment call that the agent should
carry across sessions. The frontmatter follows the M+4 contract
(`name`, `description`, `type: feedback`).

Files are short (1-3 body paragraphs per file). If a file grows beyond
5-6 paragraphs, split by sub-topic.

## Naming convention

`feedback_<topic_slug>.md` — one topic per file. Use underscores, no spaces.
Examples: `feedback_review_loop_protocol.md`, `feedback_test_scope.md`.

## Lifecycle

1. **Written** — agent writes during session when feedback occurs
2. **Accumulated** — files pile up in the selected feedback location until compile runs
3. **Classified** — `/consolidate-memory compile feedback` groups files into clusters A–I
4. **Archived** — compiled files moved to `{memory}/memory_clusters/<cluster>/`; remove or retire the original source according to the selected memory mode
5. **Referenced** — `{memory}/MEMORY_INDEX.md §Feedback by Context` table points to cluster rules

## When to write a feedback file

- User gives a standing preference/directive or corrects a recurring behavior → write immediately
- An approach is confirmed ("yes, exactly" / accepting an unusual choice) → write to preserve it
- A non-obvious judgment call is validated → worth capturing for future sessions
- A one-time specific bug fix → prefer `{memory}/gotchas.md` instead

After writing a repo-visible feedback file, add or update its row in
`MEMORY_INDEX.md §Feedback by Context` so cold-start sessions can discover it.

## Frontmatter contract (M+4)

Every `feedback_*.md` must carry valid YAML frontmatter:

```yaml
---
name: Short descriptive name
description: One-line description used to decide relevance in future conversations
type: feedback
---
```

Missing or malformed frontmatter is flagged by `/lint-memory contracts`.

## Body structure (for feedback type)

Lead with the rule itself, then:
- **Why:** the reason the user gave — often a past incident or strong preference
- **How to apply:** when/where this guidance kicks in and how to apply it

Knowing WHY lets the agent judge edge cases rather than blindly following the rule.
