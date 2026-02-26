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

file_path_client=output_msg_client.txt

read -p "Please enter Server IP address: " server_ip
read -p "Please enter port number (default 8888): " input_port
port=${input_port:-8888}

echo "[INFO]: Running client connecting to $server_ip:$port..."
./build/client $server_ip $port | tee "$file_path_client"

destination_value=$(grep "Destination data:" $file_path_client | awk -F':' '{gsub(/^ +| +$/, "", $2); print $2}' | head -n 1)

if [ -n "$destination_value" ]; then
    echo "[SUCCESS] Client completed successfully. Destination data: $destination_value"
else
    echo "[FAILURE] Client failed to complete"
fi

exit 0
