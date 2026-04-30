<!--
Skill Template: test-perf
Pattern: Procedure

PORTING INSTRUCTIONS:
1. Replace ALL {placeholder} variables with project-specific values
   {test_dir} = where THIS category's tests live (e.g., test/perf/) — NOT shared with unit tests
2. Remove sections marked "if applicable" that don't apply
3. Add project-specific pitfalls from user interview
4. Rename to match your project's naming convention
5. Save to the selected native procedure directory.

This template is NOT ready to use as-is. It must be adapted.
-->

---
description: "A/B performance regression gate. Current build vs baseline, blocks commit if regression."
---
# Test Perf — Performance Regression Gate

A/B performance check: current build vs baseline. Blocks commit if regression detected.

## Arguments
$ARGUMENTS — `confirm` (standard gate) or `baseline` (establish new baseline)

## The Metric
**{metric_name} ({unit}).** {Lower/Higher} = better.

## Confirm (standard flow)
1. Read `{test_dir}/TEST_PLAN.md` §Baselines for current baseline and §Thresholds for regression limit
2. Build + deploy current code
3. Verify correct build loaded (deployment verification gate)
4. Run workload with current build → record median
5. Run SAME workload with baseline/stock immediately after → record median
6. Compare: current median vs baseline from TEST_PLAN.md
7. Report: metric, ratio, pass/fail, statistics (mean, stddev, CV)
8. If regression detected → **BLOCK commit**. Investigate with `/perf-diagnose` before proceeding.
9. Record in `{test_dir}/TEST_PLAN.md` §Performance History
10. Update `{dev_notes}/session_state.md` §Perf status

## Key Methodology Rules
- **Back-to-back**: current and baseline in same session, same conditions
- **Fresh build**: always rebuild before benchmarking (stale binary = phantom results)
- **Statistical stability**: CV < 5% on warm runs, or result is invalid
- **Two decision metrics**:
  - Regression gate: current vs baseline (the pass/fail decision)
  - Diagnostic: current/stock ratio (environmental factors cancel — use to distinguish
    real regression from noise)

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Stale binary | Always rebuild before benchmark |
| Debug flags left on | Verify no verbose/debug env vars set |
| Comparing different workloads | Same binary, same input, same conditions |
| Single-run comparison | Require N warm runs with CV < 5% |
