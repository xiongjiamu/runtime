# Runtime Subsystem Map

Last updated: 2026-03-11

## High-Level Flow

Main flow observed during review:
- `Runtime -> Context -> Device/Engine -> Stream/Task`

## Key Notes

- `Engine::SubmitTask()` branches on `stream->taskResMang_`.
- `Stream` is a shared hub for:
  - submission state
  - recycle behavior
  - diagnostics/DFX state
  - synchronization state
  - capture-related behavior
- `DavidStream` preserves real platform/path differences, especially around:
  - arg management
  - fast-launch behavior
  - task-position handling

## Why This Matters For Review

- Helper extractions in `Stream` should be judged against the surrounding ownership boundaries.
- `Runtime`, `Context`, `Device`, and `Engine` do not directly own the extracted helper state.
- Regressions are more likely to show up in:
  - forwarding behavior on `Stream`
  - destructor/reset ordering
  - David override behavior
  - UT compatibility for private-member access
