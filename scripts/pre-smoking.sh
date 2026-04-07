#!/usr/bin/env bash

export SLOG_PRINT_TO_STDOUT=1
export ASCEND_SLOG_PRINT_TO_STDOUT=1
export ASCEND_GLOBAL_LOG_LEVEL=1

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PARAM_FILE="${SCRIPT_DIR}/../pre-smoking-testcase"

run_once() {
  local rts_bin="$1"
  shift
  local args=("$@")

  echo "执行: ${rts_bin} ${args[*]}"
  LD_LIBRARY_PATH="${SCRIPT_DIR}:${SCRIPT_DIR}/lib:${LD_LIBRARY_PATH:-}" \
    "${rts_bin}" "${args[@]}"
  local rc=$?

  if [[ ${rc} -ne 0 ]]; then
    echo "失败: 参数 [${args[*]}]，退出码 ${rc}" >&2
  fi

  return ${rc}
}

main() {
  local fail_count=0
  local total_count=0
  local param_file="${PARAM_FILE}"
  local rts_bin=""

  if [[ $# -lt 1 ]]; then
    echo "用法: $0 <rtstest_host路径>" >&2
    exit 1
  fi

  rts_bin="$1"
  shift

  if [[ ! -x "${rts_bin}" ]]; then
    echo "未找到可执行文件或无执行权限: ${rts_bin}" >&2
    exit 1
  fi

  if [[ $# -ge 2 && "$1" == "--param-file" ]]; then
    param_file="$2"
    shift 2
  fi

  if [[ $# -gt 0 ]]; then
    total_count=1
    run_once "${rts_bin}" "$@"
    fail_count=$(( $? != 0 ? 1 : 0 ))
  else
    if [[ ! -f "${param_file}" ]]; then
      echo "未找到参数文件: ${param_file}" >&2
      exit 1
    fi

    while IFS= read -r line || [[ -n "${line}" ]]; do
      if [[ -z "${line//[[:space:]]/}" ]]; then
        continue
      fi

      if [[ "${line}" == \#* ]]; then
        continue
      fi

      total_count=$((total_count + 1))
      run_once "${rts_bin}" "${line}"
      if [[ $? -ne 0 ]]; then
        fail_count=$((fail_count + 1))
      fi
    done < "${param_file}"
  fi

  echo "执行完成: 总数=${total_count}, 失败=${fail_count}"
  if [[ ${fail_count} -ne 0 ]]; then
    exit 1
  fi

  echo "Run all examples success"
  exit 0
}

main "$@"
