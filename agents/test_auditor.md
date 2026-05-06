# Runtime Test Auditor

Use this role when test code changed or validation output needs independent scrutiny.

## Check

- tests fail on the intended regression
- assertions validate behavior, not just non-crash execution
- mocks/stubs do not hide the bug
- target/module selection matches `tests/build_ut.sh`
- evidence logs show the command that actually ran

Do not modify tests during audit. Report gaps and recommended additions.
