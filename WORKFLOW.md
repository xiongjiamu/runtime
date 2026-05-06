# CANN Runtime - Workflow

Every code change follows the full cycle. "Just mechanical" is not an exemption once implementation starts.

## Implementation Cycle

```text
SPEC-READ -> TEST-READ -> MEMORY-LOOKUP -> FACT-CHECK -> SPEC-CORRECT -> DESIGN -> TEST-WRITE (RED) -> IMPLEMENT (GREEN) -> TEST-RUN -> REVIEW -> SPEC-UPDATE -> KNOWLEDGE-CAPTURE
```

1. **SPEC-READ**: Read the relevant public docs in `docs/`, API declarations in `include/`, and existing examples.
2. **TEST-READ**: Read related tests under `tests/ut/`; tests are executable specification.
3. **MEMORY-LOOKUP**: Scan `memory/MEMORY_INDEX.md` for matching feature, path, behavior, or gotcha cues. Read only matching pointers.
4. **FACT-CHECK**: Compare docs, headers, implementation, examples, and tests. Record mismatches before coding.
5. **SPEC-CORRECT**: If docs/spec are wrong, fix or explicitly defer them before implementation.
6. **DESIGN**: For cross-module Runtime behavior, opaque handle ownership, ACL API stability, memory semantics, stream/event/task scheduling, or packaging changes, write design rationale in `design/` before coding.
7. **TEST-WRITE (RED)**: Add or identify a failing regression test where practical. For pure refactors, existing tests are the RED baseline.
8. **IMPLEMENT (GREEN)**: Make the minimal implementation change that satisfies the behavior.
9. **TEST-RUN**: Run the relevant UT command through `/test-unit`; broaden scope when shared contracts changed.
10. **REVIEW**: Run `/review <scope>` and complete both self-review and external review evidence.
11. **SPEC-UPDATE**: Update `docs/`, `example/`, `PROJECT.md`, or design notes when behavior or workflow changed.
12. **KNOWLEDGE-CAPTURE**: Write reusable lessons to `memory/gotchas.md`, `memory/lessons_learned.md`, or an indexed topic file.

## Knowledge Capture

| Trigger | What To Write | Where |
|---------|---------------|-------|
| A bug took more than one attempt | Symptom, root cause, prevention rule | `memory/gotchas.md` |
| Runtime API behavior was non-obvious | Durable fact with evidence path | `memory/architecture.md` or a new indexed topic file |
| User gave a standing correction | Repo-visible feedback entry | `memory/feedback_README.md` convention |
| Review found a repeatable pattern | Prevention rule and affected paths | `memory/gotchas.md` |
| Docs/spec were corrected | Updated doc and retrieval pointer | `docs/` and `memory/MEMORY_INDEX.md` |

Repo-only memory is the single source of truth. There is no active auto-memory sync procedure in this Codex install.

## Procedure Triggers

| Trigger | Invoke |
|---------|--------|
| Session start or context compaction | `/resume` |
| Code, docs, tests, or harness files changed | `/test-unit` with the relevant command |
| Feature complete or before commit | `/review <scope>` |
| User explicitly pauses or resumes workflow enforcement | `/workflow pause` or `/workflow activate` |
| Before commit | `/commit` |
| Harness feedback or memory drift is discovered | `/optimize-harness quick` |

## Review Protocol

Review is mandatory after test evidence and before commit for verification-relevant changes.

| Layer | Requirement | Evidence |
|-------|-------------|----------|
| Self review | Fresh self-review pass outside the immediate edit flow when possible | `dev_notes/review_evidence/` or equivalent |
| External review | Human, external tool, fresh subagent, or CI review with distinct identity | Evidence path plus `--source` and clean verdict |

Do not stamp external review evidence for helper plumbing, benchmark confirmation, or same-context self-review.

## Hook Enforcement

The active local enforcement path is `.codex/git-hooks/`, wired through `core.hooksPath`.

- `pre-commit` and `prepare-commit-msg` both route to `.codex/git-hooks/run-commit-gate`.
- `prepare-commit-msg` catches `git commit --no-verify`; local hooks still cannot defend against a user who rewires hooks before Git runs.
- If a gate blocks, fix the missing test, review, or memory evidence. Do not bypass by disabling hooks.
- No active `/bypass-gate` procedure is installed.

## Memory Boundary

`memory/` is canonical for all durable memory in this Codex configuration. Cold-start sessions must read `memory/MEMORY.md` and `memory/MEMORY_INDEX.md` through `AGENTS.md` and `/resume`.
