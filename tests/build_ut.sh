#!/bin/bash
# -----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# -----------------------------------------------------------------------------------------------------------

set -e
BASEPATH=$(cd "$(dirname $0)/.."; pwd)
OUTPUT_PATH="${BASEPATH}/output"
BUILD_PATH="${BASEPATH}/build"

declare -A ut_path_map
declare -A ut_name_map

ut_path_map["full"]="tests/ut"
ut_path_map["acl"]="tests/ut/acl"
ut_path_map["runtime"]="tests/ut/runtime/runtime"
ut_path_map["runtime_c"]="tests/ut/runtime/runtime_c/testcase"
ut_path_map["platform"]="tests/ut/platform/ut"
ut_path_map["qs"]="tests/ut/queue_schedule"
ut_path_map["queue_schedule"]="tests/ut/queue_schedule"
ut_path_map["aicpusd"]="tests/ut/aicpu_sched"
ut_path_map["aicpu_sched"]="tests/ut/aicpu_sched"
ut_path_map["slog"]="tests/ut/slog"
ut_path_map["atrace"]="tests/ut/atrace"
ut_path_map["msprof"]="tests/ut/msprof"
ut_path_map["adump"]="tests/ut/adump"
ut_path_map["tsd"]="tests/ut/tsd"
ut_path_map["error_manager"]="tests/ut/error_manager"
ut_path_map["mmpa"]="tests/ut/mmpa"

# print usage message
usage() {
  echo "Usage:"
  echo "  sh build_ut.sh --pkg [-h | | --help] [-v | --verbose] [-j<N>]"
  echo "                 [-t | --target <target1> <target2> ...]"
  echo "                 [-u | --ut] [-c | --cov] [--asan] [--cann_3rd_lib_path=<PATH>]"
  echo ""
  echo "Options:"
  echo "    -h, --help     Print usage"
  echo "    -v, --verbose  Display build command"
  echo "    -j<N>          Set the number of threads used for building, default is 8"
  echo "    -u, --ut [specific_ut]"
  echo "                   Build and execute ut, if specific_ut is provided, run only the specified unit test"
  echo "    -c, --cov      Build ut with coverage tag"
  echo "    -t, --target   Build only the selected target and run"
  echo "    --asan         Enable AddressSanitizer (fast memory error detector for C/C++)"
  echo "                   See https://github.com/google/sanitizers/wiki for supported platforms"
  echo "    --cann_3rd_lib_path=<PATH>"
  echo "                   Set ascend third_party package install path, default ./output/third_party"
  echo ""
}

# parse and set options
checkopts() {
  VERBOSE=""
  THREAD_NUM=8
  ENABLE_UT="off"
  ENABLE_COV="off"
  MAKE_PKG="off"
  ASCEND_3RD_LIB_PATH="$BASEPATH/output/third_party"
  CMAKE_BUILD_TYPE="Debug"
  UT_TARGET="full"
  TARGETS=()
  ENABLE_ASAN="off"

  # Process the options
  parsed_args=$(getopt -o j:hvu::ct:f: -l help,cann_3rd_lib_path:,ut::,verbose,target:,asan, -- "$@") || {
    usage
    exit 1
  }

  eval set -- "$parsed_args"

  while true; do
    case "$1" in
      -h | --help)
        usage
        exit 0
        ;;
      -j)
        THREAD_NUM="$2"
        shift 2
        ;;
      -v | --verbose)
        VERBOSE="VERBOSE=1"
        shift
        ;;
      --cann_3rd_lib_path)
        ASCEND_3RD_LIB_PATH="$2"
        shift 2
        ;;
      -u | --ut)
        ENABLE_UT="on"
        if [[ -n $2 && $2 != -* ]]; then
          if [[ -n "${ut_path_map[$2]}" ]]; then
            UT_TARGET=$2
            echo "specified --ut name $2"
          else
            echo "ERROR: undefined --ut name $2"
            exit 1
          fi
        fi
        shift 2
        ;;
      -c | --cov)
        ENABLE_UT="on"
        ENABLE_COV="on"
        shift
        ;;
      -t | --target)
        shift
        while [[ $# -gt 0 && $1 != -* ]]; do
            TARGETS+=("$1")
            shift
        done
        ;;
      --asan)
        ENABLE_ASAN="on"
        shift
        ;;
      -f)
        CHANGED_FILES_FILE="$2"
        if [ ! -f "$CHANGED_FILES_FILE" ]; then
          echo "Error: File $CHANGED_FILES_FILE not found"
          exit 1
        fi
        CHANGED_FILES=$(cat "$CHANGED_FILES_FILE")
        shift 2
        ;;
      --)
        shift
        break
        ;;
      *)
        echo "Undefined option: $1"
        usage
        exit 1
        ;;
    esac
  done
}

# check if changed files only include docs/, example/ or README.md
# usage: check_changed_files "file1 file2 file3"
check_changed_files() {
  local changed_files="$1"
  local skip_build=true

  # if no changed files provided, return false (don't skip build)
  if [ -z "$changed_files" ]; then
    return 1
  fi

  # check each changed file
  for file in $changed_files; do
    # remove leading/trailing spaces and quotes
    file=$(echo "$file" | sed 's/^[[:space:]]*//;s/[[:space:]]*$//;s/^"//;s/"$//')

    # check if file is README.md (case insensitive)
    if echo "$file" | grep -qi "^README\.md$"; then
      continue
    fi

    # check if file is CONTRIBUTING.md (case insensitive)
    if echo "$file" | grep -qi "^CONTRIBUTING\.md$"; then
      continue
    fi

    # check if file is in docs/ directory
    if echo "$file" | grep -q "^docs/"; then
      continue
    fi

    # check if file is in example/ directory
    if echo "$file" | grep -q "^example/"; then
      continue
    fi

    # if any file doesn't match the above patterns, don't skip build
    skip_build=false
    break
  done

  if [ "$skip_build" = true ]; then
    echo "[INFO] Changed files only contain docs/, example/, README.md or CONTRIBUTING.md, skipping test."
    echo "[INFO] Changed files: $changed_files"
    return 0
  fi

  return 1
}

check_asan_environment() {
  echo "Checking ASAN environment..."
  
  local missing_libs=0
  local libasan_path=$(gcc -print-file-name=libasan.so)
  local libubsan_path=$(gcc -print-file-name=libubsan.so)
  
  if [ ! -f "$libasan_path" ]; then
    echo "WARNING: libasan.so not found"
    missing_libs=1
  fi
  
  if [ ! -f "$libubsan_path" ]; then
    echo "WARNING: libubsan.so not found"
    missing_libs=1
  fi
  
  if [ $missing_libs -eq 1 ]; then
    echo ""
    echo "ERROR: ASAN libraries not found. Please either:"
    echo "  1. Disable to --asan option and run to script again"
    echo "  2. Install to required ASAN libraries using one of following commands:"
    echo ""
    echo "  Ubuntu/Debian (GCC 9-10):"
    echo "    sudo apt-get install libasan5 libubsan1"
    echo ""
    echo "  Ubuntu/Debian (GCC 11+):"
    echo "    sudo apt-get install libasan6 libubsan1"
    echo ""
    echo "  Ubuntu/Debian (GCC 7-8):"
    echo "    sudo apt-get install libasan4 libubsan0"
    echo ""
    echo "  CentOS/RHEL 7/8 (use yum):"
    echo "    sudo yum install libasan libubsan"
    echo ""
    echo "  CentOS/RHEL 9+ / Fedora (use dnf):"
    echo "    sudo dnf install libasan libubsan"
    echo ""
    echo "  Arch Linux:"
    echo "    sudo pacman -S gcc"
    echo ""
    echo "Note: Package names may vary depending on GCC version and distribution."
    echo "      The libraries are typically included in the compiler toolchain."
    echo ""
    echo "      Please ensure to ASAN library version matches your GCC version."
    echo "      Check your GCC version with: gcc --version"
    echo "      For more information about GCC and ASAN version compatibility,"
    echo "      please visit: https://gcc.gnu.org/onlinedocs/"
    echo ""
    echo "      If that above commands fail, your OS may be a stripped-down version."
    echo "      Please search for and install OS development packages manually."
    echo ""
    echo "After installing to libraries, please run to script again."
    exit 1
  fi

  echo "ASAN libraries found:"
  echo "  libasan.so: $libasan_path"
  echo "  libubsan.so: $libubsan_path"
  
  # Diagnostic checks for core dump prevention
  echo ""
  echo "Running diagnostic checks for ASAN stability..."
  
  # Check memory limits
  echo "Checking system memory limits..."
  local vmem_limit=$(ulimit -v | awk '/virtual memory/ {print $5}')
  local stack_limit=$(ulimit -s | awk '{print $1}')
  echo "  Virtual memory limit: $vmem_limit"
  echo "  Stack limit: $stack_limit"
  
  if [ "$vmem_limit" != "unlimited" ]; then
    echo "WARNING: Virtual memory is limited. ASAN requires ~20TB virtual memory."
    echo "         This may cause core dumps or allocation failures."
    echo "         Consider: ulimit -v unlimited"
  fi
  
  # Check compiler and ASAN library version compatibility
  echo ""
  echo "Checking compiler and ASAN library compatibility..."
  local gcc_version=$(gcc -version | head -1 | grep -oP '[0-9]+\.[0-9]+' | cut -d' ' -f1)
  echo "GCC version: $gcc_version"
  
  local asan_version=$(strings "$libasan_path" | grep -E "LLVM [0-9]+\.[0-9]+\.[0-9]+" | head -1)
  if [ -z "$asan_version" ]; then
    asan_version=$(strings "$libasan_path" | grep -E "GCC [0-9]+\.[0-9]+\.[0-9]+" | head -1)
  fi
  echo "ASAN library version: $asan_version"
  
  if [ -n "$asan_version" ]; then
    local asan_lib_version=$(echo "$asan_version" | grep -oP '[0-9]+\.[0-9]+' | cut -d' ' -f1)
    if ! echo "$gcc_version" | grep -q "$asan_lib_version"; then
      echo "WARNING: GCC version ($gcc_version) may not match ASAN library version ($asan_version)"
      echo "         This version mismatch can cause core dumps at runtime."
      echo "         Ensure ASAN library was built with the same GCC version."
    fi
  fi
  
  # Check system library versions
  echo ""
  echo "Checking system library versions..."
  if command -v ldd >/dev/null 2>&1; then
    echo "GLIBC version: $(ldd --version | head -1)"
  fi
  
  # Check for ASAN and coverage conflict
  if [[ "X$ENABLE_COV" = "Xon" ]]; then
    echo ""
    echo "WARNING: Code coverage is enabled together with ASAN."
    echo "         This combination may cause core dumps or instability."
    echo "         Consider running them separately for better stability."
  fi
  
  # Adjust thread count for ASAN mode
  if [[ "X$ENABLE_ASAN" = "Xon" ]] && [ $THREAD_NUM -gt 4 ]; then
    echo ""
    echo "Reducing thread count from $THREAD_NUM to 4 for ASAN stability"
    THREAD_NUM=4
  fi
  
  echo ""
  echo "ASAN environment check completed."
  echo "Note: ASAN will handle compatibility issues at runtime."
  
  # Disable conflicting sanitizers when ASAN is disabled
  if [[ "X$ENABLE_ASAN" != "Xon" ]]; then
    echo ""
    echo "WARNING: ASAN is disabled but CMakeLists.txt may still enable sanitizers."
    echo "         This can cause core dumps due to multiple sanitizer conflicts."
    echo "         Setting environment variables to disable sanitizers at runtime."
    echo ""
    export ASAN_OPTIONS="disable=1"
    export UBSAN_OPTIONS="disable=1"
    export LSAN_OPTIONS="disable=1"
    echo "Sanitizers disabled at runtime level."
  fi
}

mk_dir() {
  local create_dir="$1"  # the target to make
  mkdir -pv "${create_dir}"
  echo "created ${create_dir}"
}

# create build path
build_rts() {
  echo "create build directory and build";
  mk_dir "${BUILD_PATH}"
  cd "${BUILD_PATH}"

  CMAKE_ARGS="-DENABLE_OPEN_SRC=True \
              -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE} \
              -DCMAKE_INSTALL_PREFIX=${OUTPUT_PATH} \
              -DOPEN_SOURCE_DIR=${ASCEND_3RD_LIB_PATH} \
              -DENABLE_COV=${ENABLE_COV} \
              -DENABLE_UT=${ENABLE_UT} \
              -DENABLE_ASAN=${ENABLE_ASAN}"

  echo "CMAKE_ARGS=${CMAKE_ARGS}"
  cmake ${CMAKE_ARGS} ..
  if [ $? -ne 0 ]; then
    echo "execute command: cmake ${CMAKE_ARGS} .. failed."
    return 1
  fi
  if [ ${#TARGETS[@]} -ne 0 ]; then
    for TARGET in "${TARGETS[@]}"; do
      echo "Building target: ${TARGET}"
      cmake --build . --target "${TARGET}" -j${THREAD_NUM}
      if [ $? -ne 0 ]; then
        echo "execute command: cmake --build build --target=${TARGET} -j${THREAD_NUM} failed."
        return 1
      fi
    done
  else
    # make all
    cmake --build . -j${THREAD_NUM}
  fi

  if [[ "X$MAKE_PKG" = "Xon" ]]; then
    make package -j${THREAD_NUM}
    if [ $? -ne 0 ]; then
      echo "execute command: make package failed."
      return 1
    fi
  fi
  echo "build success!"
}

run_ut() {
  if [[ "X$ENABLE_UT" = "Xon" ]]; then
    if [[ "X$ENABLE_COV" != "Xon" ]]; then
      echo "Coverage statistics is not enabled, sh build.sh with parameter -c or --cov to enable it"
    fi

    ORIGINAL_LD_PRELOAD="$LD_PRELOAD"
    LIBASAN_PATH=$(gcc -print-file-name=libasan.so)
    
    if [ -f "$LIBASAN_PATH" ]; then
      if [[ "X$ENABLE_ASAN" = "Xon" ]]; then
        export LD_PRELOAD="$ORIGINAL_LD_PRELOAD:$LIBASAN_PATH"
        echo "preload libasan from $LIBASAN_PATH"
        export ASAN_OPTIONS=halt_on_error=0,detect_stack_use_after_return=1,check_initialization_order=1,strict_init_order=1,strict_string_checks=1,detect_leaks=1
        echo "ASAN_OPTIONS configured"
      else
        echo "ASAN is disabled by default. Use --asan option to enable it."
      fi
    else
      echo "libasan not found for the current gcc version."
    fi

    local report_dir="${OUTPUT_PATH}/report/ut" && mk_dir "${report_dir}"
    echo "${UT_TARGET}"
    local ut_dir="${BUILD_PATH}/${ut_path_map["${UT_TARGET}"]}"
    echo "ut_dir = ${ut_dir}"
    exec_file_cnt=0
    while read -r ut_exec; do
        filename=$(basename "$ut_exec")
        RUN_TEST_CASE="$ut_exec --gtest_output=xml:${report_dir}/${filename}.xml" && ${RUN_TEST_CASE}
        echo "Executing: $filename"
        exec_file_cnt=${exec_file_cnt+1}
    done < <(find "$ut_dir" -type f -executable -not -name "*.so")

    if [[ $exec_file_cnt -eq 0 ]]; then
      echo "ERROR: No executable UT file found! Please check if the parameters for --ut / --target are correct"
      exit 1
    fi

    if [ -n "$ORIGINAL_LD_PRELOAD" ]; then
      export LD_PRELOAD="$ORIGINAL_LD_PRELOAD"
    else
      unset LD_PRELOAD
    fi

    if [[ "X$ENABLE_COV" = "Xon" ]]; then
      echo "Generated coverage statistics, please wait..."
      cd ${BASEPATH}
      rm -rf ${BASEPATH}/cov
      mkdir -p ${BASEPATH}/cov
      echo "WARNING: If an error occurs due to the version of the lcov tool, please select the appropriate parameters according to the prompts for adaptation."
      lcov -c -d ${ut_dir} -o cov/tmp.info
      lcov -r cov/tmp.info '/usr/*' "${OUTPUT_PATH}/*" "${BASEPATH}/tests/*" \
        "${ASCEND_3RD_LIB_PATH}/*" "${BASEPATH}/build/*" -o cov/coverage.info
      cd ${BASEPATH}/cov
      genhtml coverage.info
    fi
  else
    echo "Unit tests is not enabled, sh build.sh with parameter -u or --ut to enable it"
  fi
}

main() {
  checkopts "$@"

  if [[ "X$ENABLE_ASAN" = "Xon" ]]; then
    check_asan_environment
  fi

  # check if changed files only contain docs/, example/ or README.md
  if [ -n "$CHANGED_FILES" ]; then
    if check_changed_files "$CHANGED_FILES"; then
      exit 200
    fi
  fi

  # build start
  echo "---------------- build start ----------------"
  g++ -v
  mk_dir ${OUTPUT_PATH}
  build_rts
  if [[ "$?" -ne 0 ]]; then
    echo "build failed.";
    exit 1;
  fi
  echo "---------------- build finished ----------------"
  echo "---------------- ut start ----------------------"
  run_ut
  echo "---------------- ut finished -------------------"
}

main "$@"