# Gate Template: research
#
# PORTING INSTRUCTIONS:
# 1. Replace {placeholder} variables
# 2. Define what counts as "domain files" in your project
# 3. Adapt research sources for your project
#
# This template is NOT ready to use as-is. It must be adapted.

# Gates 1-2: Research Before Domain Edits

**Gate 1**: Triggered when editing {domain_critical_files} (e.g., driver interfaces,
protocol handlers, hardware-facing code, core algorithms).

**Gate 2**: Triggered when a fix doesn't work (second attempt at same problem).

## Action Required

### Gate 1: Before editing domain-critical code
1. **Research first** — Use `/research` to understand how the reference/production
   implementation handles this area
2. **Write evidence** — Create `{investigations}/<topic>.md` with findings
3. **Cite in code** — Every domain fix must cite its evidence:
   `// Fix: <what> — {spec}/<file>`

### Gate 2: Fix didn't work
1. **STOP guessing** — each retry must bring NEW data or a NEW method
2. **Re-read the spec** for the area under investigation
3. **Update the evidence file** with what you learned from the failed fix
4. **Form a new hypothesis** grounded in evidence, not intuition

## Why This Gate Exists

Domain-critical code requires understanding before action. Fixes based on
intuition or pattern-matching fail more often than fixes based on evidence.
Each failed fix wastes a debug cycle AND can mask the root cause.
