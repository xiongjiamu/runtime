# Runtime UT Test Plan

## Test Inventory

Runtime UT modules are mapped in `tests/build_ut.sh` through `ut_path_map`.

Known module keys include:

- `acl`
- `runtime`
- `runtime_c`
- `platform`
- `queue_schedule`
- `aicpu_sched`
- `slog`
- `atrace`
- `msprof`
- `adump`
- `tsd`
- `error_manager`
- `mmpa`

Exact test count is recorded from each evidence log after a successful run.

## Default Command

```bash
CANN_3RD_LIB_PATH=output/third_party bash tests/build_ut.sh --ut=acl --target=ascendcl_utest -c --cann_3rd_lib_path=output/third_party
```

Adapt `--ut`, `--target`, and `CANN_3RD_LIB_PATH` to the changed module and local dependency location.

## Evidence

`/test-unit` writes logs under `dev_notes/test_runs/` and stamps `.codex/workflow_state.json` only after the command exits successfully and the evidence log matches the configured pass regex.
