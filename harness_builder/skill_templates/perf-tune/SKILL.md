<!--
Skill Template: perf-tune
Pattern: Optimization

PORTING INSTRUCTIONS:
1. Replace ALL {placeholder} variables with project-specific values
   {test_dir} = where perf tests/benchmarks live (same as test-perf's {test_dir})
2. Remove sections marked "if applicable" that don't apply
3. Add project-specific pitfalls from user interview
4. Rename to match your project's naming convention
5. Save to the selected native procedure directory.

This template is NOT ready to use as-is. It must be adapted.
-->

---
description: "Autoresearch-style optimization loop. Edit → build → test → measure → keep/revert → repeat."
---
# Perf Tune — Autoresearch-Style Optimization

Rapid optimization loop: edit → build → test → measure → keep/revert → repeat.
Zero documentation during exploration. All docs deferred to consolidation.

## Arguments
$ARGUMENTS — setup | loop | status | consolidate

## The Metric
**{metric_name} ({unit}).** The single number that decides keep/revert (like Karpathy's `val_bpb`).
{Lower/Higher} = better. Internal breakdown metrics guide WHERE to optimize,
but keep/revert = {metric} ONLY.

Read current baseline from `{test_dir}/TEST_PLAN.md` §Baselines.

## Setup
1. Create experiment branch
2. Establish baseline: run `{bench_command}`, record in `{test_dir}/experiments.tsv`
3. Verify tests pass

## Loop
PROPOSE → IMPLEMENT → BUILD → TEST → MEASURE → DECIDE → RECORD → REPEAT
- ~{N} min per experiment
- ONE idea per experiment — isolate the variable
- Max 2 fix attempts per idea — if it fundamentally breaks, skip
- Simplicity criterion: improvement + complexity = not worth it.
  Improvement + simplification = definitely keep. Equal + less code = keep.

## Status
Read `{test_dir}/experiments.tsv`, show experiment history, win/loss ratio.

## Consolidate
1. End exploration, merge winning commits
2. Trigger full harness: `/test-unit` + `/review` + `/test-perf`
3. Update `{test_dir}/TEST_PLAN.md` §Baselines with new validated values
4. Update `{dev_notes}/session_state.md` §Perf status
5. Persist experiment log: copy `{test_dir}/experiments.tsv` summary to `{investigations}/perf_tune_<date>.md`

## Tracking
```
commit	{metric}	tests_pass	status	description
abc1234	{baseline}	yes	baseline	current master
def5678	{improved}	yes	keep	{what changed}
```

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Multiple changes per experiment | ONE idea per experiment — isolate the variable |
| Not reverting failed experiments | Revert immediately — failed experiments pollute baseline |
| Debug flags left on during measurement | Verify no verbose/debug env vars before measuring |
| Documenting during exploration | 95:5 doing:documenting — TSV only until consolidate |
| Skipping consolidation | Winning experiments without review/tests are unvalidated |

## Doing:Documenting Ratio
- Explore: 95:5 (TSV only, no narrative)
- Consolidate: 20:80 (full docs + review)
- Normal dev: ~50:50
