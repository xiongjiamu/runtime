# Gate 6: Test Audit

Triggered when test code changed or non-unit validation output needs scrutiny.

## Action

Use an isolated reviewer, fresh agent, external tool, or human review to check:

- assertions prove behavior rather than only execution
- expected values are not copied from buggy output
- failure path and edge cases are covered
- test count did not silently decrease

If no isolated reviewer is available, record the limitation and keep review pending.
