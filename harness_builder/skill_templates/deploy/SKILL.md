<!--
Skill Template: deploy
Pattern: Procedure

PORTING INSTRUCTIONS:
1. Replace ALL {placeholder} variables with project-specific values
2. Remove sections marked "if applicable" that don't apply
3. Add project-specific pitfalls from user interview
4. Rename to match your project's naming convention
5. Save to the selected native procedure directory.

This template is NOT ready to use as-is. It must be adapted.
-->

---
description: "Build, upload, and deploy to target environment. Shared infra for all remote tests."
---
# Deploy — Build + Deploy to Target Environment

Build, upload, and deploy to {target_description}.

## Arguments
$ARGUMENTS — What to deploy. Default: "build" (full build + deploy cycle).

## Environment
{connection_details — SSH host:port, Docker container name, k8s namespace, etc.}

## Shared Variables
```bash
{PROJECT_DIR=...}
{BUILD_DIR=...}
{TARGET_DIR=...}
{LIB_PATH=...}
```

## Step 1: Environment Init
```bash
{verify_connection_command}
{kill_stale_processes_if_needed}
{clean_old_artifacts_if_needed}
```

## Step 2: Build
```bash
{local_build_or_package_command}
{upload_if_remote}
{remote_build_if_cross_compile}
```

## Step 3: Deploy
```bash
{copy_artifacts_to_target_location}
{set_library_paths_or_env_vars}
```

## Step 4: Verify (MANDATORY)
```bash
{architecture_check — right platform?}
{version_check — our build, not stock/stale?}
{smoke_test — basic functionality works?}
```

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Uploading wrong-architecture binary | {Always build on target / use package+remote-build flow} |
| Stale deployment (old binary still loaded) | {Always verify version after deploy} |
| Missing dependencies at target | {List required libs/env vars} |
