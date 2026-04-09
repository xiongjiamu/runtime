# Gate 7: External Library Integration

Trigger: adding a new external library or binding path to support runtime work.

## Before Writing Integration Code

1. Document the API surface you need in `investigations/<library>_api_surface.md`.
2. Record the failure and cleanup semantics you depend on.
3. Describe how the runtime will call or wrap the dependency.
4. Note version constraints and gaps before implementation.

## Exit Criteria

- API surface documented
- Integration assumptions written down
- Reviewable design rationale exists before code lands
