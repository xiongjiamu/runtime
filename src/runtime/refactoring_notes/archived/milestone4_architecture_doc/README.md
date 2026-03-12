# Milestone 4: Architecture Documentation & Cleanup

**Started:** 2026-02-08  
**Goal:** Document the dual-path architecture, categorize overrides, clean up safely

---

## Why This Milestone

David Path Unification was **deferred** due to:
- SQE format compatibility unanswered
- CreateSubmitPipeline bug (ignores isDavidPlatform)
- Risk/reward unfavorable without clarity

But the **end goal remains valid**: single unified kernel launch path.

This milestone prepares for future unification by:
1. Documenting what we have
2. Categorizing what needs to change
3. Cleaning up what we safely can
4. Defining what we need to know before resuming

---

## Phases

### Phase 4A: Document Dual-Path Architecture

**Goal:** Create clear documentation of the two kernel launch paths.

**Deliverables:**
- [ ] Architecture diagram showing both paths
- [ ] Flow documentation: when is each path used?
- [ ] File/function map for each path
- [ ] Why the bypass exists (historical context if available)

**Files to create:**
- `phase4a_architecture_diagram.md`
- `phase4a_path_comparison.md`

---

### Phase 4B: Categorize ApiImplDavid Overrides

**Goal:** Complete audit of all 88 overrides with categorization.

**Categories:**
| Category | Description | Action |
|----------|-------------|--------|
| GENUINE | David-specific hardware/feature | Keep |
| ROUTING | Falls through to same logic | Delete when safe |
| NOT_SUPPORTED | Returns feature not supported | Keep (intentional) |
| NEEDS_INVESTIGATION | Unclear | Analyze further |

**Deliverables:**
- [ ] Complete override categorization table
- [ ] Justification for each category assignment
- [ ] Estimate of "easy wins" if unification proceeds

**Files to create:**
- `phase4b_override_audit.md`

---

### Phase 4C: Opportunistic Cleanup

**Goal:** Clean up anything that's clearly safe.

**Candidates:**
- Unused code paths
- Dead code behind feature flags
- Documentation/comment cleanup
- Any override that's truly identical to base class

**Constraints:**
- NO changes to kernel launch path
- NO changes that require SQE format knowledge
- Full UT pass required

**Deliverables:**
- [ ] List of cleanup candidates
- [ ] Commits for safe cleanups

---

### Phase 4D: Prepare Unification Re-entry Plan

**Goal:** Define exactly what we need to know before resuming David unification.

**Questions to answer:**
1. Does David hardware accept Stars SQE format?
2. Who can answer this? (hardware team contact?)
3. What tests would validate SQE compatibility?
4. What's the minimal change to test the pipeline path on David?

**Deliverables:**
- [ ] Re-entry criteria checklist
- [ ] Questions for hardware team
- [ ] Test plan for validation

**Files to create:**
- `phase4d_reentry_plan.md`

---

## Success Criteria

- [ ] Clear documentation exists for both paths
- [ ] All 88 overrides categorized with justification
- [ ] Any safe cleanups committed
- [ ] Re-entry plan ready for when blockers clear
- [ ] Zero regressions

---

## Relationship to End Goal

```
END GOAL: Single unified kernel launch path
                    │
                    ▼
    ┌───────────────────────────────────┐
    │  M4: Document & Prepare           │ ← WE ARE HERE
    │  - Understand current state       │
    │  - Categorize what needs to change│
    │  - Define what we need to know    │
    └───────────────────────────────────┘
                    │
                    ▼ (when blockers clear)
    ┌───────────────────────────────────┐
    │  David Unification (Resumed)      │
    │  - Fix CreateSubmitPipeline       │
    │  - Enable RT_USE_SUBMIT_PIPELINE  │
    │  - Delete routing overrides       │
    └───────────────────────────────────┘
                    │
                    ▼
              END GOAL ACHIEVED
```

---

## Files in This Milestone

```
milestone4_architecture_doc/
├── README.md                      ← this file
├── phase4a_architecture_diagram.md
├── phase4a_path_comparison.md
├── phase4b_override_audit.md
├── phase4c_cleanup_candidates.md
└── phase4d_reentry_plan.md
```
