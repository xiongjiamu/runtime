# M3 Phase 5: Virtual ArgRelease Methods

**Date:** 2026-02-06  
**Status:** ✅ COMPLETE

## Goal

Eliminate 4 ArgRelease casts by making them virtual on Stream base.

## Current Casts

```
davinci_task.cc:26   static_cast<DavidStream *>(stm)->ArgReleaseMultipleTask(taskInfo);
davinci_task.cc:50   static_cast<DavidStream *>(taskInfo->stream)->ArgReleaseSingleTask(taskInfo, true);
task_manager_david.cc:429  static_cast<DavidStream *>(taskInfo->stream)->ArgReleaseSingleTask(taskInfo, true);
```

## Analysis

### DavidStream Methods
```cpp
void ArgReleaseSingleTask(TaskInfo * const taskInfo, bool freeStmPool);
void ArgReleaseStmPool(TaskInfo * const taskInfo);
void ArgReleaseMultipleTask(TaskInfo * const taskInfo);
```

### XpuStream Methods
```cpp
void ArgRelease(TaskInfo * const taskInfo, bool freeStmPool) const;
void ArgReleaseStmPool(TaskInfo * const taskInfo) const;
void ArgReleaseSingleTask(TaskInfo * const taskInfo, bool freeStmPool) const;
```

**Note:** XPU methods are `const`, David methods are not. Need to check if David can be const.

### Default Behavior (for Stars)

Stars/other platforms don't have arg pools. Safe defaults:
- `ArgReleaseSingleTask`: Reset stmArgPos to UINT32_MAX (no-op effect)
- `ArgReleaseStmPool`: Reset stmArgPos to UINT32_MAX
- `ArgReleaseMultipleTask`: No-op

## Implementation Plan

### Step 1: Add virtual methods to Stream base
```cpp
// Default: just reset stmArgPos (safe for Stars)
virtual void ArgReleaseSingleTask(TaskInfo * const taskInfo, bool freeStmPool)
{
    if (freeStmPool) {
        taskInfo->stmArgPos = UINT32_MAX;
    }
}

virtual void ArgReleaseStmPool(TaskInfo * const taskInfo)
{
    taskInfo->stmArgPos = UINT32_MAX;
}

virtual void ArgReleaseMultipleTask(TaskInfo * const taskInfo)
{
    UNUSED(taskInfo);  // No-op for Stars
}
```

### Step 2: Add override to DavidStream
Change declarations to `override`.

### Step 3: Add override to XpuStream
Change declarations to `override`. May need to remove `const` for compatibility.

### Step 4: Update call sites
Remove casts in davinci_task.cc and task_manager_david.cc.

### Step 5: Verify
- Build + test
- Grep confirms no remaining casts

## Risk Assessment

**Medium risk:**
- Default must be safe for Stars (just reset stmArgPos)
- const mismatch between David/XPU needs resolution
