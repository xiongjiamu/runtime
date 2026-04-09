# Gate Template: proactive-review
#
# PORTING INSTRUCTIONS:
# 1. Adapt "unfamiliar territory" definition for your project
# 2. Add project-specific subsystem boundaries
#
# This template is NOT ready to use as-is. It must be adapted.

# Gate 5: Proactive Review Before Unfamiliar Territory

Triggered when implementing in a subsystem you haven't worked in recently.

## When This Fires

You are about to write code in a subsystem where:
- You haven't read the relevant spec section this session
- The subsystem has complex invariants or cross-cutting concerns
- You're not confident you understand the existing patterns

## Action Required

1. **READ** the spec section for this subsystem
2. **READ** the architecture doc for this subsystem's boundaries
3. **SEARCH** gotchas / known issues for relevant keywords
4. **UNDERSTAND** existing patterns before adding new code

Only proceed with implementation after completing all steps.

## Why This Gate Exists

Code written without understanding the surrounding context causes:
- Invariant violations caught only in integration tests (expensive)
- Architectural drift (new patterns that conflict with existing ones)
- Rework when review catches fundamental misunderstandings
