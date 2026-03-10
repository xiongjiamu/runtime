# M2 Phase 2: DavidStream Override Reduction — Execution Plan

**Date:** 2026-02-03  
**Status:** Ready for execution  
**Predecessor:** Phase 1 (dynamic_cast elimination + analysis)  
**Author:** claude_coder (OpenClaw)

---

## Guiding Principle

> "Limit blast radius. Accept optional/feature-based APIs on Stream when there's no better option, but don't add useless APIs. Zero overrides is ideal but not always practical." — Luke

---

## Phase 2A: Easy Wins (target: 10-14 overrides eliminated)

**Goal:** 39 → 25-29 overrides. Low risk, incremental commits.

**15 overrides are candidates** (9 hook, 4 delegate, 2 trivial/redundant). Realistically, some hooks (abort recovery, model abort, submit record) are already clean virtual patterns that don't need changing — we only eliminate the ones where the change is clearly simpler. **Conservative target: 10 eliminated (39→29). Stretch: 15 (39→24).**

### Group 1: REDUNDANT — Just Delete (1 override)

| # | Override | Action | Risk |
|---|----------|--------|------|
| 27 | `GetAbortStatus()` | **Delete override.** Base and David are identical: `return abortStatus_`. | None |

### Group 2: DELEGATE — Already Works Through Polymorphism (4 overrides)

| # | Override | Action | Risk |
|---|----------|--------|------|
| 8 | `IsTaskExcuted()` | David calls `IsWaitFinish()`. Base calls `TASK_ID_GEQ()`. Since `IsWaitFinish()` is virtual, base's `IsTaskExcuted` needs to call `IsWaitFinish()` instead of `TASK_ID_GEQ`. One-line change to base. | Low |
| 13 | `JudgeHeadTailPos()` | David calls `JudgeTaskFinish()`. Base has inline SQ logic. Since `JudgeTaskFinish()` is virtual, base's `JudgeHeadTailPos` needs to call `JudgeTaskFinish()` instead of inline SQ logic. | Low — verify base JudgeTaskFinish stub returns correct semantics |
| 29 | `StarsShowStmDfxInfo()` | David calls `taskResMang_->ShowDfxInfo()`. Base reads SQ head via driver. Already polymorphic through TaskResManage. Need to verify base can route through TaskResManage too. | Low |
| 32 | `PrintStmDfxAndCheckDevice()` | Base calls `ShowStmDfxInfo()`/`StmDfxCheck()`, David calls `StarsShowStmDfxInfo()`/`StarsStmDfxCheck()`. Structure is identical. Make base call the `Stars*` variants (they're virtual). | Low |

**⚠️ DELEGATE caution for IsTaskExcuted + JudgeHeadTailPos:**
- Base `IsTaskExcuted` currently uses `TASK_ID_GEQ(executeEndTaskid, taskId)` — an ID-based comparison
- David's `IsWaitFinish` uses circular buffer position check via `taskResMang_->GetHeadTail()`
- If we change base to call `IsWaitFinish()` (virtual), Stars will use `Stream::IsWaitFinish` (ID-based), David will use `DavidStream::IsWaitFinish` (position-based). This is correct — but verify no callers depend on `IsTaskExcuted` being non-virtual.

**Similarly for JudgeHeadTailPos:**
- Base currently has the SQ head/tail logic INLINE
- David delegates to `JudgeTaskFinish()` (virtual, currently a stub on base)
- To make this work: base `JudgeHeadTailPos` must call `JudgeTaskFinish()`, and base `JudgeTaskFinish()` must be promoted from stub to real implementation (move base's current JudgeHeadTailPos inline logic into JudgeTaskFinish)
- Stars: `JudgeTaskFinish()` gets real impl (from current JudgeHeadTailPos), `JudgeHeadTailPos()` delegates
- David: `JudgeTaskFinish()` override stays, `JudgeHeadTailPos()` override deleted

### Group 3: HOOK — Base Provides Extension Point (9 overrides)

| # | Override | Action | Risk |
|---|----------|--------|------|
| 18 | `CreateStreamTaskRes()` | Factory method. Add virtual factory hook or use existing polymorphic TaskResManage creation. | Low |
| 24 | `StreamRecoverAbort()` | Base is empty stub. David has 40 LOC recovery logic. Keep as virtual — base provides no-op default, David overrides. **But wait: this IS the current pattern.** The question is: can we make this a non-virtual hook? Only if David's data can be accessed via composition. Since it uses `taskResMang_`, `device_`, `sqId_` (all on base) + `cntNotifyId_` (David-only), a hook would need access to David-specific data. **Decision: keep as virtual override on Stream for now.** It's already clean — base is a no-op, David extends. Feature-based API on Stream is acceptable here. | Low — no change needed, it's already a clean hook pattern |
| 25 | `ModelAbortById()` | Same pattern as StreamRecoverAbort. Base is empty stub. David adds model-specific abort. Keep as virtual. | Low |
| 26 | `StreamTaskClean()` | Base has different impl (clears task buffer). David extends with SQ head/tail reset. **Change to: base calls a `PostTaskClean()` hook after its logic.** David implements the hook for SQ reset. | Medium — need to verify David doesn't skip base logic |
| 33 | `SubmitRecordTask()` | Base: 20+ LOC (creates TaskInfo, ProcRecordTask, submits, handles errors). David: 5 LOC (delegates to `ProcStreamRecordTask()`). Completely different impls. Keep as virtual — base default is the Stars path, David overrides with its own impl. | Low — already clean |
| 37 | `IsCntNotifyReachThreshold()` | Base returns false. David checks threshold. Feature-based: add `cntNotifyId_` to Stream (optional, initialized to MAX_UINT32), base checks it. Or keep as virtual. | Low |
| 38 | `ApplyCntNotifyId()` | Base returns error. David allocates notify ID. Feature-based API — only David uses it. Keep as virtual, or add optional counting notify data to Stream. | Low |
| 39 | `ApplyCntValue()`+`GetCntNotifyId()` | Base returns error/no-op. David has real impl using `cntNotifyId_`, `recordVersion_`. Feature-based. | Low |

**⚠️ HOOK reality check:** Overrides 24, 25, 26, 33, 37, 38, 39 are already "hooks" in the current code — base provides default (usually no-op), David overrides. The question is whether to:
(a) **Leave them as virtual overrides** — DavidStream still has 8 overrides but they're clean
(b) **Convert to composition** — move David-specific data to Stream, use flags
(c) **std::function callbacks** — registered at construction time

**Recommendation:** For Phase 2A, **leave hooks 24/25/33 as virtual overrides**. They're already clean and eliminating them would require moving David data to Stream. Focus on the ones where elimination is straightforward (18, 26, 37-39).

**Revised Phase 2A scope:**
- Delete GetAbortStatus (redundant)
- Convert IsTaskExcuted + JudgeHeadTailPos to delegate through virtual
- Convert StarsShowStmDfxInfo + PrintStmDfxAndCheckDevice to delegate through virtual
- Counting notify (37-39): move `cntNotifyId_`, `cntNotifyInfoLock_`, `recordVersion_` to Stream as optional feature, base checks `cntNotifyId_ != MAX_UINT32`. This moves 3 David-only data members to Stream but they're small and clearly feature-gated.
- CreateStreamTaskRes (18): evaluate — may already be handled by TaskResManage polymorphism

**Conservative Phase 2A target: eliminate 10 overrides (39 → 29). Stretch: 15 (39 → 24).**

### Group 4: TRIVIAL (1 override)

| # | Override | Action | Risk |
|---|----------|--------|------|
| 28 | `GetLastTaskIdFromRtsq()` | David returns `RT_ERROR_NONE` (no-op). Base reads SQ head via driver. Base could check a capability flag: `if (!hasRtsqAccess_) return RT_ERROR_NONE`. Or route through TaskResManage. | Low |

---

## Phase 2B: Runtime Branches (6 overrides → merged into base)

**Goal:** Eliminate 6 more overrides by routing through TaskResManage or adding runtime checks. Moderate risk — adds `if` checks to base.

| # | Override | Base vs David | Merge Strategy |
|---|----------|---------------|----------------|
| 1 | `GetTaskPosHead()` | `taskPosHead_` vs `taskResMang_->GetTaskPosHead()` | `return taskResMang_ ? taskResMang_->GetTaskPosHead() : taskPosHead_` |
| 2 | `GetTaskPosTail()` | `taskPosTail_` vs `taskResMang_->GetTaskPosTail()` | Same pattern |
| 3 | `GetCurSqPos()` | Returns `taskPosTail_` vs `taskResMang_->GetTaskPosTail()` | Follows GetTaskPosTail |
| 4 | `GetDelayRecycleTaskSqeNum()` | Same split | Follows GetTaskPosTail |
| 5 | `GetPendingNum()` | `pendingNum_` (Atomic) vs `taskResMang_->GetPendingNum()` | Same routing pattern |
| 36 | `IsSeparateSendAndRecycle()` | David adds AICPU/CP_PROCESS check | Add the flag check to base |

**⚠️ Performance concern:** Methods 1-5 are called in the sync hot path. Adding a branch adds ~2ns per call. Total: ~10ns per sync cycle for 5 methods. Acceptable (baseline sync is microseconds).

**Alternative to runtime branch for 1-5:** Make `TaskResManageStars` also implement `GetTaskPosHead()/GetTaskPosTail()` by reading Stream's atomics. Then base can always route through `taskResMang_`. This avoids the branch entirely but requires TaskResManageStars to hold a back-pointer to Stream. Trade-off evaluation needed.

---

## Phase 2B.5 (Optional): SQ Algorithm Unification

**Goal:** ~19 → ~16-17 overrides by sharing SQ head/tail comparison logic.

**Key insight from code verification:**
- `Stream::JudgeHeadTailPos()` and `DavidStream::JudgeTaskFinish()` have the EXACT SAME SQ head/tail comparison algorithm
- Only difference: data source (`taskPosTail_.Value()` vs `taskResMang_->GetTaskPosTail()`)
- `DavidStream::QueryWaitTask()` also uses the same SQ position comparison pattern

**If Phase 2B routes `GetTaskPosTail()` through TaskResManage:**
1. Move base `JudgeHeadTailPos()` inline logic → `JudgeTaskFinish()` base implementation
2. `JudgeHeadTailPos()` calls `JudgeTaskFinish()` on base (same as David already does)
3. `QueryWaitTask()` can potentially share the SQ comparison pattern

**Depends on:** Phase 2B completing the TaskResManage routing for position methods.

---

## Phase 2C: Evaluation

After Phase 2A + 2B, evaluate remaining ~17-19 overrides:

| Category | Count | Overrides | Disposition |
|---|---|---|---|
| Lifecycle | 4 | ~DavidStream, Setup, SetupByFlagAndCheck, TearDown | Platform-specific, inherently different. StreamPlatformOps candidate. |
| Task Management | 5 | AddTaskToList, StarsAddTaskToStream, StarsGetPublicTaskHead, DavidUpdatePublicQueue, ResClear | Coupled to David's public queue + position model. Accept. |
| Sync/Wait | 3-5 | SynchronizeDelayTime, QueryWaitTask, JudgeTaskFinish, GetTaskIdByPos, IsWaitFinish, StarsGetMaxTryCount | Core algorithms. 2-3 may unify in 2B.5. |
| Abort hooks | 2-3 | StreamRecoverAbort, ModelAbortById, (StreamTaskClean) | Feature-based. Already clean virtual hooks. |
| Arg Management | 2 | AddArgToRecycleList, ProcArgRecycleList | David has FUSION_KERNEL + own arg pool. Accept. |
| DFX | 2 | StarsShowPublicQueueDfxInfo, DebugDotPrintForModelStm | Display only. Low priority. |
| Submit | 1 | SubmitRecordTask | Feature-based hook. Already clean. |

**Decision framework for 2C:**
- If remaining overrides are all cleanly categorized and documented → **accept DavidStream with ~17-19 overrides**
- If natural seams emerge for StreamPlatformOps → **extract lifecycle + task management into strategy object**
- Don't force it — a well-organized 17-override DavidStream is better than a polluted Stream with 17 extra conditionals

---

## Commit Strategy

Each commit: ≤300 LOC production, ≤10 files, full UT pass.

**Tentative commits for Phase 2A:**
1. Delete GetAbortStatus override + convert IsTaskExcuted to delegate
2. Promote JudgeTaskFinish to real impl on base, convert JudgeHeadTailPos to delegate
3. Convert DFX delegates (StarsShowStmDfxInfo, PrintStmDfxAndCheckDevice)
4. GetLastTaskIdFromRtsq — capability flag or TaskResManage routing
5. Counting notify feature extraction (37-39) — move data to Stream, eliminate 3 overrides
6. CreateStreamTaskRes — evaluate + convert if clean
7. StreamTaskClean — PostTaskClean hook pattern

**Tentative commits for Phase 2B:**
1. Route GetTaskPosHead/Tail/CurSqPos/DelayRecycle through TaskResManage
2. Route GetPendingNum through TaskResManage
3. Merge IsSeparateSendAndRecycle
