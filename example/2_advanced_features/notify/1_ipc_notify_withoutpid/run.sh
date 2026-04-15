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
set -o pipefail

_ASCEND_INSTALL_PATH=$ASCEND_INSTALL_PATH

source $_ASCEND_INSTALL_PATH/bin/setenv.bash
echo "[INFO]: Current compile soc version is ${SOC_VERSION}"

rm -rf build
mkdir -p build
cmake -B build \
    -DASCEND_CANN_PACKAGE_PATH=${_ASCEND_INSTALL_PATH}
cmake --build build -j
cmake --install build

rm -rf file
mkdir -p file

file_path_proc_a=output_msg_proc_a.txt
file_path_proc_b=output_msg_proc_b.txt

./build/proc_a 2>&1 | tee "$file_path_proc_a" &
pid_a=$!
./build/proc_b 2>&1 | tee "$file_path_proc_b" &
pid_b=$!

status_a=0
status_b=0
wait $pid_a || status_a=$?
wait $pid_b || status_b=$?

if [ "$status_a" -ne 0 ] || [ "$status_b" -ne 0 ]; then
    echo "[FAILURE] IPC notify withoutpid sample failed. proc_a exit code: $status_a, proc_b exit code: $status_b"
    exit 1
fi

if grep -q "Skip ipc_notify_withoutpid sample" "$file_path_proc_a" "$file_path_proc_b"; then
    echo "[WARN] IPC notify withoutpid sample skipped because the current environment does not satisfy the multi-device peer-access prerequisites."
    exit 0
fi

source_value=$(grep "Source data:" $file_path_proc_b | awk -F':' '{gsub(/^ +| +$/, "", $2); print $2}' | head -n 1)
destination_value=$(grep "Destination data:" $file_path_proc_a | awk -F':' '{gsub(/^ +| +$/, "", $2); print $2}' | head -n 1)

if [ -n "$source_value" ] && [ "$source_value" = "$destination_value" ]; then
    echo "[SUCCESS] IPC notify for task synchronization is successful. Values at source and destination are equal: $source_value"
else
    echo "[FAILURE] IPC notify for task synchronization failed. Value at source is $source_value, but value at destination is $destination_value"
    exit 1
fi
