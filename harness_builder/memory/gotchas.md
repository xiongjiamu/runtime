<!--
Starter Template: Gotchas
Used by harness-init.md Step 2b to initialize memory system.
Replace ALL {placeholder} variables with project-specific values.
The first entry below is a worked example showing the required structure.
Delete it and replace with real entries as bugs are discovered.
-->

# Gotchas — Bug Prevention Patterns

Patterns discovered during development. Check after implementing changes.
Canonical source for "don't do X because Y happened."

Cross-references to deeper docs use "See also:" lines.

**Entry format**: each section is a category; each `###` is one gotcha.
Use a **Keywords** line with grep-able terms (function names, error messages,
flag names) — the keyword line is what `/lint-memory` and runtime recall use
to retrieve this entry.

---

## {Category: e.g., "Init & Lifecycle", "API Calls", "Build & Test"}
**Keywords**: {keyword1}, {keyword2}, {keyword3}

### {Gotcha Title — describe what goes wrong if you forget this}

{Root cause}: {one sentence explaining the underlying constraint, invariant,
or surprising behavior that causes the bug.}

{Symptom}: {what you observe when you hit this bug — error message, test
failure, silent wrong result.}

**Rule**: {The preventive rule in imperative form. "Always X before Y."
"Never call Z without first calling W." "If you see error E, check for F."}

See also: [`{memory}/{relevant_file}.md §Section`]({memory}/{relevant_file}.md)

---

*(Replace the example above with real entries as bugs are found and root-caused.)*
