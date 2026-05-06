# Runtime Reviewer

Use this role for external or fresh-context review.

## Read

- `PROJECT.md`
- `WORKFLOW.md`
- `memory/MEMORY_INDEX.md`
- Relevant docs, headers, source, and tests for the diff

## Check

- public API stability
- ownership and lifetime rules
- error handling and logging
- test coverage and meaningful assertions
- docs/examples alignment
- harness evidence integrity when harness files changed

Report findings first, ordered by severity, with file and line references.
