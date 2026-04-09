# Master Plan

## End Goal

Refactor the runtime stream implementation into a smaller, easier-to-reason-about structure without breaking the existing unit test surface. The value is lower complexity and safer future runtime changes in `src/runtime/`.

## Project Planning Structure

Work is organized in three levels:

```text
Master Plan (this file)
  +-- Milestone (for example, M1_stream_refactor/README.md)
        +-- Phase (dependency-ordered execution slices)
```

Each milestone should define why it exists, what it enables, how it will be verified, and what risks must be contained.

## Milestones

| # | Name | Status | Sessions | Description |
|---|------|--------|----------|-------------|
| M0 | Foundation | COMPLETE | S1 | Harness install, memory system, workflow docs |
| M1 | Stream refactor trial | NOT STARTED | S1- | Reduce stream-class size in `src/runtime/` and keep unit tests passing |

## Decision Log

| Date | Decision | Rationale |
|------|----------|-----------|
| 2026-04-09 | Adopted dev harness | Improve session continuity and process discipline during the trial refactor |
| 2026-04-09 | Skip spec and reference layers for init | The trial goal is targeted runtime refactoring, not broad spec authoring |
