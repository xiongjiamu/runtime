# Gate Template: integration
#
# PORTING INSTRUCTIONS:
# 1. Replace {placeholder} variables
# 2. Adapt integration methods for your language (dlsym, FFI, npm, pip, etc.)
# 3. Remove steps that don't apply
#
# This template is NOT ready to use as-is. It must be adapted.

# Gate 7: External Library Integration

**Trigger**: Integrating a new external library (via dlsym, FFI, or direct linking).

## Pre-Integration Checklist

Before writing integration code:

1. **Spy the full API surface**
   - Use tracing tools (LD_PRELOAD, FFI inspection, package docs) to capture all API calls
   - Document: function names, parameter types, return values, call order
   - Save to `{investigations}/{library}_api_surface.md`

2. **Audit all discovered APIs**
   - For each API: what does it do? What are the side effects?
   - What error codes does it return? What happens on failure?
   - Are there ordering constraints? (must call A before B)

3. **Gap analysis**
   - Which APIs do we need vs which exist?
   - Which APIs have undocumented behavior we depend on?
   - What version constraints exist?

4. **Write integration design**
   - How will we call the library? (dlsym, link, FFI)
   - Error handling strategy
   - Cleanup/teardown requirements
   - Version compatibility approach

## Evidence Required

- API surface document with all discovered symbols
- Gap analysis (needed vs available)
- Integration design (how we'll use it)

## Exit Criteria

- All 3 documents written and reviewed
- Proceed with implementation
