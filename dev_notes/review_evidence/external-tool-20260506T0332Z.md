# External Tool Review Evidence

source: external-tool
reviewer: codex-static-suite
scope: scope:v1:73fab8282be62c5e6d3ddd140c0673a253a2795af59e335ca404a350083d80ab
verdict: clean

tool command: `git diff --cached --check -- . ':(exclude)dev_notes/test_runs/**'`
result: pass

tool command: `PATH=/home/developer/codearts:$PATH; for f in .codex/git-hooks/*.cjs; do node -c "$f" || exit 1; done`
result: pass

tool command: `PATH=/home/developer/codearts:$PATH MEMORY_SUPPORT_FILES='memory/README.md,memory/feedback_template.md,memory/gotchas_archive.md,memory/feedback_README.md,memory/content_contracts.md,memory/memory_consolidation.md,memory/lessons_learned.md' RESIDENT_RULES=AGENTS.md node .codex/git-hooks/check-memory-integrity.cjs`
result: pass

tool command: active-surface provenance scan with generated test logs excluded
result: pass

tool command: `.codex/git-hooks/pre-commit`
result: unit and memory checks passed; command stopped only because review stamps had not yet been recorded.

tool command: `bash tests/build_ut.sh --ut=acl --target=ascendcl_utest -c --cann_3rd_lib_path=/mnt/workspace/gitCode/cann/runtime2/output/third_party`
result: pass; GoogleTest reported 956 plus 55 passed tests, and line coverage was 84.2%.
