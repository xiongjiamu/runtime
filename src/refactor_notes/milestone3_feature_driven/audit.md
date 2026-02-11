# Milestone 3: Feature-Driven Factory — Platform Identity Audit

## Date: 2026-02-06

## Scope

Stream subsystem: 4 primary files (~6,600 lines total)

## Summary

| Category | Count |
|----------|-------|
| Platform identity checks (`IsStarsPlatform()`) | 20 |
| Feature capability checks (`IsSupportFeature()`) | 13 |
| TS feature checks (`CheckFeatureSupport()`) | 1 |
| **Total check sites** | **34** |

---

## 1. Platform Identity Check Inventory

### 1.1 Stars platform flags across all platforms

| Platform | isStars | Notes |
|----------|---------|-------|
| 950 | true | David 910_95 |
| 910_B_93 | true | Stars |
| 910_96 | true | Stars |
| mc62cm12a | true | David variant |
| mini_v3 | true | Embedded Stars |
| tiny | true | Embedded Stars |
| kirinx90 | true | Mobile Stars |
| kirin9030 | true | Mobile Stars |
| as31xm1 | true | Stars variant |
| cloud | false | DC (data center) |
| dc | false | DC |
| mini | false | Old embedded |
| nano | false | Old embedded |
| adc | false | ADC |
| 610_lite | false | Lite |
| xpu | N/A | Separate context, no dev_info_reg isStars |

### 1.2 Platform Identity Checks in stream.cc (13 checks)

| ID | Line | Method | Behavior Gated | Classification | Risk | Impact |
|----|------|--------|---------------|----------------|------|--------|
| P1 | 298 | CreateStreamTaskRes | Non-Stars + non-fast-launch: skip TaskResManage creation. Stars always creates it. | REPLACEABLE_NEW | MEDIUM | MEDIUM |
| P2 | 686 | Setup | Non-Stars: InitStreamRes (CQ shared mem). Stars: GetSqRegVirtualAddrBySqid (memory-mapped SQ). | GENUINE_PLATFORM | HIGH | LOW |
| P3 | 790 | Setup (persistent) | Stars vs non-Stars: different AllocLogicCq params and SQE buffer setup. | GENUINE_PLATFORM | HIGH | LOW |
| P4 | 1198 | TearDown | Non-Stars: re-alloc logic CQ. Stars: select primary stream for force recycle. | GENUINE_PLATFORM | HIGH | LOW |
| P5 | 1683 | Synchronize | Stars: StarsWaitForTask (direct SQ polling). Non-Stars: event-based wait. | REPLACEABLE_NEW | HIGH | HIGH |
| P6 | 1756 | Query | Stars: read SQ head/tail directly. Non-Stars: check pendingNum. | REPLACEABLE_NEW | MEDIUM | HIGH |
| P7 | 2511 | QueryWaitTask | Stars: GetLastTaskIdFromRtsq. Non-Stars: no-op. | REPLACEABLE_NEW | MEDIUM | HIGH |
| P8 | 2935 | ShowStmDfxInfo | Stars: StarsShowStmDfxInfo. Non-Stars: DcShowStmDfxInfo. | REPLACEABLE_NEW | LOW | LOW |
| P9 | 3124 | UpdateTaskPosHead | Non-Stars or bound: skip update. Stars+unbound: update task pos. | GENUINE_PLATFORM | MEDIUM | LOW |
| P10 | 3560 | GetLastFinishTaskId | Stars: StarsWaitForTask. Non-Stars: event record lookup. | REPLACEABLE_NEW | MEDIUM | HIGH |
| P11 | 3607 | SetFailMode | Stars: local mode set only. Non-Stars: submit maintenance task to TS. | REPLACEABLE_NEW | MEDIUM | MEDIUM |
| P12 | 3669 | IsSeparateSendAndRecycle | Stars + chip supports recycle thread + not DVPP + not SW SQ. | HYBRID | HIGH | HIGH |
| P13 | coprocessor_stream.cc:45 | Setup (coprocessor) | Stars + TS_FEATURE_MC2_ENHANCE: allocate MC2 logic CQ. | HYBRID | MEDIUM | MEDIUM |

### 1.3 Platform Identity Checks in stream_sqcq_manage.cc (6 checks)

| ID | Line | Method | Behavior Gated | Classification | Risk | Impact |
|----|------|--------|---------------|----------------|------|--------|
| S1 | 87 | AllocStreamSqCq | Non-Stars: allow CQ reuse (TSDRV_FLAG_REUSE_CQ). Stars: 1:1 SQ/CQ mapping. | GENUINE_PLATFORM | HIGH | LOW |
| S2 | 269 | AllocStreamSqCqRetry | Stars: no retry with SQ/CQ reuse on SQID_FULL. | GENUINE_PLATFORM | HIGH | LOW |
| S3 | 377 | FreeStreamSqCq | Stars: clear REUSE_CQ flag before free. | GENUINE_PLATFORM | HIGH | LOW |
| S4 | 506 | AllocLogicCq | Stars: LogicCqAllocateV2 API. Non-Stars: LogicCqAllocate API. | GENUINE_PLATFORM | HIGH | LOW |
| S5 | 589 | FreeLogicCq | Stars: StreamUnBindLogicCq API. Non-Stars: different free path. | GENUINE_PLATFORM | HIGH | LOW |
| S6 | 638 | FreeAllLogicCq | Stars: StreamUnBindLogicCq API (bulk). | GENUINE_PLATFORM | HIGH | LOW |

### 1.4 Platform Identity Checks in stream_david.cc (1 check)

| ID | Line | Method | Behavior Gated | Classification | Risk | Impact |
|----|------|--------|---------------|----------------|------|--------|
| D1 | 1059 | IsSeparateSendAndRecycle | Stars + chip recycle thread + not DVPP + not SW SQ + not AICPU/CP. | HYBRID | HIGH | HIGH |

---

## 2. Feature Capability Check Inventory

### 2.1 Feature checks in stream.cc (10 checks)

| ID | Line | Feature Flag | Behavior Gated |
|----|------|-------------|---------------|
| F1 | 344 | RT_FEATURE_STREAM_RECLAIM_ASYNC | Enable async reclaim fast-sync path |
| F2 | 468 | RT_FEATURE_TASK_MEMCOPY_RECLAIM_ASYNC_WITHOUR_PCIE_BAR | Filter memcpy types for async reclaim |
| F3 | 1149 | RT_FEATURE_DEVICE_CTRL_SQ | Use ctrl SQ for stream recycle instead of maintenance task |
| F4 | 2380 | RT_FEATURE_STREAM_PENGING_HALF_DEEPTH | Reduce max pending to half depth when not abort mode |
| F5 | 2455 | RT_FEATURE_TASK_ALLOC_FROM_STREAM_POOL | Task reclaim via stream pool vs device-level |
| F6 | 2558 | RT_FEATURE_STREAM_POLLING_TASK_POSITION_PREFER | Faster polling threshold for fast CQ streams |
| F7 | 3321 | RT_FEATURE_MODEL_STREAM_DOT_SYNC | Model sync behavior on bound streams |
| F8 | 3336 | RT_FEATURE_STREAM_DOT_RECORD_SYNC_TIMEOUT | Enable sync timeout recording |
| F9 | 3362 | RT_FEATURE_TASK_ALLOC_FROM_STREAM_POOL | Same as F5, in StarsWaitForTask path |
| F10 | 4001 | RT_FEATURE_DEVICE_GROUP_THREAD_LOCAL | Thread-local group ID lookup |

### 2.2 Feature checks in stream_sqcq_manage.cc (3 checks)

| ID | Line | Feature Flag | Behavior Gated |
|----|------|-------------|---------------|
| F11 | 25 | RT_FEATURE_DEVICE_SIMT | SIMT stream attribute fill |
| F12 | 55 | RT_FEATURE_STREAM_DQS_INTER_CHIP | DQS inter-chip stream attribute |
| F13 | 95 | RT_FEATURE_DRIVER_RESOURCE_SQCQ_ALLOC_EX | Extended SQ/CQ alloc with VFID |

### 2.3 TS Feature checks in coprocessor_stream.cc (1 check)

| ID | Line | Feature Flag | Behavior Gated |
|----|------|-------------|---------------|
| T1 | 46 | TS_FEATURE_MC2_ENHANCE | MC2 logic CQ allocation (combined with P13 IsStarsPlatform check) |

---

## 3. Classification Summary

| Classification | Count | IDs |
|---------------|-------|-----|
| GENUINE_PLATFORM | 11 | P2, P3, P4, P9, S1-S6 |
| REPLACEABLE_NEW | 7 | P1, P5, P6, P7, P8, P10, P11 |
| HYBRID | 3 | P12, D1, P13 |
| ALREADY_FEATURE | 13 | F1-F13 |

---

## 4. Cross-Reference: Proposed Feature Flags

### 4.1 Candidate feature flags for REPLACEABLE_NEW checks

| Proposed Flag | Replaces | Stars? | Cloud? | DC? | David? | Xpu? | Description |
|---------------|----------|--------|--------|-----|--------|------|-------------|
| RT_FEATURE_STREAM_ALWAYS_TASK_RES | P1 | true | false | false | true | N/A | Always create TaskResManage even without FAST_LAUNCH |
| RT_FEATURE_STREAM_DIRECT_SQ_SYNC | P5, P6, P7, P10 | true | false | false | true | N/A | Use direct SQ head/tail polling for sync/query instead of event-based |
| RT_FEATURE_STREAM_LOCAL_FAIL_MODE | P11 | true | false | false | true | N/A | Set fail mode locally without submitting maintenance task |
| RT_FEATURE_STREAM_STARS_DFX_FORMAT | P8 | true | false | false | true | N/A | Use Stars-format DFX output (low priority) |

**Key observation**: `isStars=true` platforms include BOTH Stars (910_B_93, 910_96) AND David (950, mc62cm12a). The platform flag name "isStars" is misleading — it means "uses HWTS/Stars-style SQ architecture" which is shared by David 950 chips.

### 4.2 Verification: isStars=true platforms all get same behavior

For P5 (Synchronize) which gates StarsWaitForTask vs event-based:
- 950 (David, isStars=true): Would use StarsWaitForTask via direct SQ polling — correct, David 950 has HWTS
- 910_B_93 (Stars, isStars=true): Same — correct
- cloud (DC, isStars=false): Would use event-based — correct, DC has different CQ architecture
- xpu: Separate context, has own Synchronize override — NOT affected by this check

**Conclusion**: A feature flag `RT_FEATURE_STREAM_DIRECT_SQ_SYNC` set on all `isStars=true` platforms would be equivalent to the current `IsStarsPlatform()` check.

### 4.3 HYBRID checks — analysis

**P12/D1 (IsSeparateSendAndRecycle)**:
- Current: `IsStarsPlatform() && GetIsChipSupportRecycleThread() && !IsBindDvppGrp() && !IsSoftwareSqEnable()`
- `GetIsChipSupportRecycleThread()` is set to true by BOTH stars_engine.cc AND direct_hwts_engine.cc (David HWTS)
- Therefore `IsStarsPlatform()` is NOT redundant — it genuinely restricts to Stars even though David HWTS also sets the recycle thread flag
- **Classification**: Keep as HYBRID. The `IsStarsPlatform()` check serves as an intentional platform restriction, not just a feature proxy.

**P13 (coprocessor MC2)**:
- `IsStarsPlatform() && CheckFeatureSupport(TS_FEATURE_MC2_ENHANCE)`
- The feature check already gates the behavior; the platform check may be redundant if MC2 is only registered for Stars platforms
- Needs verification: check which platforms register TS_FEATURE_MC2_ENHANCE

---

## 5. Prioritized Candidate List

### Tier 1: Safe, Demonstrable Pattern (Do First)

| Priority | ID | Check | Proposed Flag | Rationale |
|----------|-----|-------|---------------|-----------|
| 1 | P11 | SetFailMode (stream.cc:3607) | RT_FEATURE_STREAM_LOCAL_FAIL_MODE | Simple boolean gate, small blast radius, demonstrates the pattern |
| 2 | P1 | CreateStreamTaskRes (stream.cc:298) | RT_FEATURE_STREAM_ALWAYS_TASK_RES | Resource allocation gate, easy to verify |

### Tier 2: High Impact, Higher Risk (After Tier 1 proves safe)

| Priority | ID | Check | Proposed Flag | Rationale |
|----------|-----|-------|---------------|-----------|
| 3 | P5 | Synchronize (stream.cc:1683) | RT_FEATURE_STREAM_DIRECT_SQ_SYNC | Core sync path, high impact but correctness-critical |
| 4 | P6 | Query (stream.cc:1756) | (same flag) | Same architectural distinction as P5 |
| 5 | P7 | QueryWaitTask (stream.cc:2511) | (same flag) | Same family |
| 6 | P10 | GetLastFinishTaskId (stream.cc:3560) | (same flag) | Same family |

### Tier 3: Low Value or Genuine Platform (Defer or Skip)

| Priority | ID | Check | Rationale |
|----------|-----|-------|-----------|
| SKIP | P2, P3, P4 | Setup/TearDown SQ/CQ | Genuine hardware architecture: memory-mapped SQ registers vs shared CQ memory |
| SKIP | P9 | UpdateTaskPosHead | Genuine: tied to SQ position tracking architecture |
| SKIP | S1-S6 | SQ/CQ manage | Genuine hardware: 1:1 vs N:1 SQ/CQ mapping, driver API version |
| DEFER | P8 | ShowStmDfxInfo | Low impact: cosmetic DFX format difference |
| DEFER | P12/D1 | IsSeparateSendAndRecycle | Already partially capability-driven; IsStarsPlatform is intentional restriction |
| DEFER | P13 | Coprocessor MC2 | Already has feature check; needs TS_FEATURE_MC2_ENHANCE platform verification |

---

## 6. Recommendations

### Immediate next step

Implement Tier 1 candidates (P11 + P1) as a proof-of-concept:
1. Add 2 new feature flags to `feature_type.h`
2. Register them in all `isStars=true` platform dev_info_reg.cc files
3. Replace `IsStarsPlatform()` with `IsSupportFeature()` in the 2 methods
4. Regression test

This would:
- Establish the pattern for feature-driven replacement
- Validate bilateral equivalence (flag matches IsStarsPlatform on all platforms)
- Provide confidence for Tier 2 replacements
- Total: ~10 lines changed in stream.cc, ~17 lines added across platform files

### What NOT to do

1. **Do NOT replace SQ/CQ architecture checks** (S1-S6, P2-P4, P9) — these are genuine hardware architecture differences that feature flags cannot meaningfully represent without creating a 1:1 mapping of `isStars`.
2. **Do NOT touch IsSeparateSendAndRecycle** (P12/D1) — the `IsStarsPlatform()` check is an intentional restriction, not a feature proxy. `GetIsChipSupportRecycleThread()` is also true for David HWTS, but the separate send/recycle path is deliberately Stars-only.
3. **Do NOT merge stream classes** — the class hierarchy stays. Feature flags gate behavior WITHIN methods, not between classes.

### Long-term vision

After Tier 1+2 are done, 7 of 20 platform checks (35%) would be replaced with feature flags. The remaining 13 are genuine platform architecture checks that should stay as-is unless a hardware abstraction layer is created for SQ/CQ management.

---

## 7. Audit Methodology

- Searched all `IsStarsPlatform()` calls via Grep in stream subsystem files
- Read each call site with surrounding context (2-5 lines before/after)
- Classified based on whether the gated behavior represents a capability (replaceable) or hardware architecture (genuine)
- Cross-referenced `isStars` flag across all 15 platform dev_info_reg.cc files
- Verified `GetIsChipSupportRecycleThread()` setter locations to assess redundancy for P12/D1
- Checked existing `RT_FEATURE_STREAM_*` flags for overlap
