<!--
Skill Template: perf-diagnose
Pattern: Investigation

PORTING INSTRUCTIONS:
1. Replace ALL {placeholder} variables with project-specific values
   {test_dir} = where perf tests/benchmarks live (e.g., test/perf/)
2. Remove sections marked "if applicable" that don't apply
3. Add project-specific pitfalls from user interview
4. Rename to match your project's naming convention
5. Save to the selected native procedure directory.

This template is NOT ready to use as-is. It must be adapted.
-->

---
description: "Structured performance root-cause diagnosis. Observe → Hypothesize → Validate → Conclude."
---
# Perf Diagnose — Structured Root-Cause Diagnosis

Structured performance investigation. Observe → Hypothesize → Validate → Conclude.

## Arguments
$ARGUMENTS — start | status | conclude

## Step 0: Load Context
Read BEFORE measuring:
- `{test_dir}/TEST_PLAN.md` §Baselines — expected performance, thresholds
- `{spec}/` — relevant sections for the subsystem under investigation
- `{investigations}/` — check for prior perf investigations on this topic

Create/update evidence file: `{investigations}/perf_<topic>.md`

## The Metric
{metric_name}: {description}. {lower/higher} = better.

## Measurement Validation Checklist
Before analyzing any data, verify trustworthiness:
1. Correct build deployed? (not stale)
2. {Debug/verbose flags OFF?}
3. Sufficient warm runs? (≥{N}, CV < 5%)
4. Back-to-back comparison? (ours vs baseline, same session)
5. {project-specific checks}

## Step 1: Observe (BEFORE theorizing)
Measure current state. Collect {metric} for both current and baseline.
Record raw numbers in evidence file before interpreting.

## Step 2: Hypothesize
Form hypothesis with evidence. Track in evidence file:
| # | Hypothesis | Evidence For | Evidence Against | Status |

## Step 3: Validate
Test ONE hypothesis at a time. Measure before and after.
Record each result in evidence file.

## Step 4: Conclude
Only claims supported by data. Mark each as:
- [VERIFIED by data] — measurement directly shows this
- [INFERRED] — plausible but needs more evidence
- [SPECULATIVE] — remove or caveat

Update evidence file with conclusions. If findings are reusable, persist:
- Performance pattern → `{memory}/gotchas.md` or T1 topic file
- Baseline change → `{test_dir}/TEST_PLAN.md` §Baselines
- Update MEMORY_INDEX.md

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Theorizing before measuring | Step 1: observe FIRST, record raw numbers |
| Measuring with debug/verbose flags on | Checklist item 2: verify debug flags OFF |
| Changing two variables at once | Step 3: test ONE hypothesis at a time |
| Accepting inferred claims as proven | Step 4: mark [VERIFIED] vs [INFERRED] vs [SPECULATIVE] |
| Not persisting investigation | Evidence file in {investigations}/ — write after every 2-3 measurements |

## Escalation
- 2nd failed hypothesis → re-observe from scratch
- 3rd failed hypothesis → `/review perf` on your analysis
- 4th failed hypothesis → STOP, switch to `/perf-tune` (try everything systematically)
