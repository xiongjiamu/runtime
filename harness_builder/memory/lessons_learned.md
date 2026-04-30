<!--
Starter Template: Lessons Learned
Used by harness-init.md Step 7 to initialize remaining content files.
Replace ALL {placeholder} variables with project-specific values.
-->

# Lessons Learned

Methodology insights discovered during development. Stable patterns get promoted
to `{resident_rules}` directives, WORKFLOW.md rules, or skill updates via
`/optimize-harness quick`.

This file is the source material for `/optimize-harness quick`. When insights pass
the fact-check and effectiveness test gates, they get promoted to lean rules in
`{resident_rules}`/WORKFLOW.md. The full narrative (what happened, why, how it
was resolved) stays here for harness maintenance and retrospectives.

**Status convention**: Each entry should have a Status line:
- `**Status**: Active` — not yet promoted
- `**Status**: Promoted to WORKFLOW.md §X + {resident_rules} §Y` — rule created

---

## Example entry (worked — delete and replace with real lessons)

### {Lesson title: what was learned}

**What happened**: {Narrative — 2-4 sentences describing the situation that
produced this lesson. Include: what was being attempted, what went wrong or
right, and what the outcome revealed.}

**Why it matters**: {The underlying principle. Why does this keep mattering
in future sessions? What failure mode does it prevent?}

**Rule derived**: {The actionable standing rule in imperative form — matches
what would go in `{resident_rules}` or WORKFLOW.md if promoted. "Always X when Y."
"Before doing Z, check W."}

**Status**: Active
— or —
**Status**: Promoted to `{resident_rules} §Standing Directives` + `WORKFLOW.md §{section}`

---

*(Add real entries above as lessons emerge during project work.)*
