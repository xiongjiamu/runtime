# M3 Remaining Platform Casts

**Date:** 2026-02-06  
**After Phase 4:** 19 DavidStream casts remaining (down from 59)

## Eliminated (Phase 4)
- `GetArgPos()` — 42 casts eliminated via virtual method

## Remaining Casts by Method

### LoadArgsInfo (9 sites)
Template method for loading kernel arguments.
```
aicpu_c.cc: 4 sites
aix_c.cc: 3 sites  
fusion_c.cc: 1 site
sqe_builder_aicpu_multi.cc: 1 site
```
**Challenge:** Template method can't be virtual directly.
**Potential fix:** Virtual wrapper or type-erased interface.

### ArgRelease* (4 sites)
Arg pool cleanup methods.
```
davinci_task.cc: ArgReleaseMultipleTask, ArgReleaseSingleTask
task_manager_david.cc: ArgReleaseSingleTask
```
**Potential fix:** Virtual methods on Stream, like GetArgPos().

### ArgManagePtr / GetIsHasArgPool (3 sites)
```
task_recycle_common_base.cc: ArgManagePtr, GetIsHasArgPool
```
**Potential fix:** Virtual accessor or capability query.

### Internal/Self-cast (2 sites)
```
stream_david.cc: SubmitMaintenanceTask (self-cast, acceptable)
stream_c.cc: UseArgsPool template (requires DavidStream*)
```
**Status:** May be acceptable as-is (David-specific code paths).

### Memory task (1 site)
```
memory_task.cc: DavidStream* davidStm = ...
```
**Potential fix:** Same pattern as LoadArgsInfo.

## Priority

1. **High:** ArgRelease* methods (similar to GetArgPos, straightforward)
2. **Medium:** LoadArgsInfo (needs design for templates)
3. **Low:** Internal casts (David-specific code, acceptable coupling)

## Metrics

| Phase | Casts | Change |
|-------|-------|--------|
| Before M3 | 59 | - |
| After Phase 4 | 19 | -40 (68% reduction) |
| After Phase 5 | 16 | -3 (73% total reduction) |
