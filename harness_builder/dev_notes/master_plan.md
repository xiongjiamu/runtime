<!--
Starter Template: Master Plan
Used by harness-init.md Step 7 to initialize remaining content files.
Replace ALL {placeholder} variables with project-specific values.
-->

# Master Plan

## End Goal

{What are you building and why? Value proposition vs alternatives.}

## Project Planning Structure

Work is organized in three levels (see `{workflow_doc_dir}/planning.md` if the
project keeps a separate planning workflow reference):

```
Master Plan (this file — strategic direction, milestone table)
  +-- Milestone (M{N}_{name}/README.md — scoped objective, phases, exit criteria)
        +-- Phase (within milestone — dependency-ordered, ~1-3 sessions each)
```

Each milestone has:
- **Why now**: Motivation and what it enables
- **Phases**: In dependency order (analysis -> design -> implementation -> verification)
- **Risk assessment**: Impact x likelihood x mitigation
- **Session estimate**: Per phase with confidence
- **Success criteria**: Measurable, testable

Key principles:
- Measure first, design second, implement last
- Final phase is always verification (tests + docs + review + commit)
- Exit criteria must be testable, not vague
- Replan explicitly — update the plan document, don't drift

## Milestones

| # | Name | Status | Sessions | Description |
|---|------|--------|----------|-------------|
| M0 | Foundation | IN PROGRESS | S1- | Build system, test harness, initial structure |

## Decision Log

| Date | Decision | Rationale |
|------|----------|-----------|
| {date} | Adopted dev harness | Proven workflow for agent-driven development |
