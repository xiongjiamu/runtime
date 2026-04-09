# Stream Refactor Split Investigation

## Question

What is the safest first extraction that reduces `Stream` size without changing stream lifecycle behavior?

## Evidence

- `src/runtime/core/src/stream/stream.cc` contains a very large `Stream` implementation with setup, teardown, sync, task bookkeeping, capture, debug, and argument recycling all in one class.
- The argument-recycle logic is already a local subsystem:
  - `CreateArgRecycleList`
  - `DestroyArgRecycleList`
  - `AddArgToRecycleList`
  - `GetNextRecycleArg`
  - `ProcArgRecycleList`
- `DavidStream` duplicates part of this queue behavior with a different release policy, which confirms the queueing concern is separate from the release strategy.

## Conclusion

The first extraction should be the argument-recycle queue, not stream synchronization or abort handling.

Reasoning:
- it has a narrow state surface
- it is used by both `Stream` and `DavidStream`
- it does not own stream lifecycle decisions
- it reduces direct state in `Stream` without changing public behavior

## Initial Split

- Introduce `StreamArgRecycleQueue`
- Keep release-policy code in `Stream` and `DavidStream`
- Move queue storage and push/pop mechanics into the helper

## Follow-Up Candidates

1. Stream abort/recovery operations
2. Wait/synchronize path
3. Capture/task-group state
