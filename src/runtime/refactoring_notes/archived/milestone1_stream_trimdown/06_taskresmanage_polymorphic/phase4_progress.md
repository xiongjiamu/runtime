# Phase 4: Progress Tracker

## Analysis Phase
- [x] Read all 39 DavidStream overrides (stream_david.cc: 1,179 LOC)
- [x] Read all 19 XpuStream overrides (stream_xpu.cc: 498 LOC)
- [x] Read TaskResManage base (task_res.hpp: 124 LOC, task_res.cc: 474 LOC)
- [x] Read TaskResManageDavid (task_res_da.hpp: 62 LOC, task_res_da.cc: 208 LOC)
- [x] Categorize all 39 DavidStream overrides (A: redirect, B: custom, C: feature, D: DFX)
- [x] Identify TaskResManage API gaps (6 methods to add)
- [x] Analyze XpuStream overlap (4 eliminable overrides)
- [x] Verify StreamWithDqs impact (zero)
- [x] Count MOCKER references (6 total, low risk)
- [x] Identify key risk: base Stream uses pendingNum_/taskPosHead_/taskPosTail_ directly, David uses TaskResManageDavid — DIFFERENT tracking
- [x] Write findings (phase4_findings.md)
- [ ] Update phase4_plan.md with revised approach based on findings

## Sub-Phase 4A: TaskResManage API Extension
- [ ] Add virtual `GetPendingNum()` to TaskResManage base
- [ ] Add virtual `GetTaskPosHead()` to TaskResManage base
- [ ] Add virtual `GetTaskPosTail()` to TaskResManage base
- [ ] Add virtual `GetHeadTail()` to TaskResManage base
- [ ] Add virtual `IsEmpty()` to TaskResManage base
- [ ] Override in TaskResManageDavid (methods already exist, just make virtual)
- [ ] Build + test (zero behavioral change expected)

## Sub-Phase 4B: Eliminate Trivial Overrides
- [ ] `GetCurSqPos()` — redirect to `taskResMang_->GetTaskPosTail()` in base when taskResMang_ is David
- [ ] `GetDelayRecycleTaskSqeNum()` — same pattern
- [ ] `GetTaskPosHead()` — redirect  
- [ ] `GetTaskPosTail()` — redirect
- [ ] `GetTaskIdByPos()` — redirect to `taskResMang_->GetTaskInfo(pos)->id`
- [ ] Build + test after each batch
- [ ] Apply same changes to XpuStream

## Sub-Phase 4C: Sync-Related Overrides (Evaluate after 4B)
- [ ] Evaluate `IsWaitFinish()` — circular buffer math with head/tail
- [ ] Evaluate `IsTaskExcuted()` — trivial delegate to IsWaitFinish
- [ ] Evaluate `JudgeTaskFinish()` — SQ head vs TaskResManage tail
- [ ] Evaluate `QueryWaitTask()` — SQ head vs TaskResManage tail
- [ ] Evaluate `StarsGetMaxTryCount()` — uses GetPendingNum()
- [ ] Evaluate `GetPendingNum()` — semantically different from base
- [ ] Decision: proceed or defer based on 4B experience

## Final
- [ ] Update session_state.md
- [ ] Update retrospective.md
- [ ] Update .claude/CLAUDE and .agent/skills if new lessons learned
- [ ] Commit
