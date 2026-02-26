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

# Compile project
rm -rf build
mkdir -p build
cmake -B build \
    -DASCEND_CANN_PACKAGE_PATH=${_ASCEND_INSTALL_PATH}
cmake --build build -j
cmake --install build

# Clean and create file directory
rm -rf file
mkdir -p file

# Cross-server mode
echo "[INFO]: Running cross-server mode"

# Get server information
read -p "Please enter Server B's IP address: " server_b_ip
read -p "Please enter Server B's username: " server_b_user
read -p "Please enter project path on Server B: " server_b_path

# Check if remote server path exists
if ! ssh $server_b_user@$server_b_ip "mkdir -p $server_b_path"; then
    echo "[ERROR]: Failed to access remote server or create directory"
    exit 1
fi

echo "[INFO]: Preparing cross-server running environment..."

# Copy executable files and file directory to remote server
echo "[INFO]: Copying executable files to remote server..."
if ! scp ./build/server_b $server_b_user@$server_b_ip:$server_b_path/; then
    echo "[ERROR]: Failed to copy server_b to remote server"
    exit 1
fi

if ! scp -r ./file $server_b_user@$server_b_ip:$server_b_path/; then
    echo "[ERROR]: Failed to copy file directory to remote server"
    exit 1
fi

# Run server_a locally
echo "[INFO]: Running server_a locally..."
./build/server_a > output_msg_server_a.txt 2>&1 &
pid_a=$!

# Run server_b on remote server
echo "[INFO]: Running server_b on remote server..."
ssh $server_b_user@$server_b_ip "cd $server_b_path && ./server_b" > output_msg_server_b.txt 2>&1

# Wait for server_a to complete
wait $pid_a

# Check test results
source_value=$(grep "Source data:" output_msg_server_a.txt | awk -F':' '{gsub(/^ +| +$/, "", $2); print $2}' | head -n 1)
destination_value=$(grep "Destination data:" output_msg_server_b.txt | awk -F':' '{gsub(/^ +| +$/, "", $2); print $2}' | head -n 1)

if [ "$source_value" = "$destination_value" ] && [ -n "$source_value" ]; then
    echo "[INFO]: Cross-server memory sharing successfully."
else
    echo "[INFO]: Cross-server memory sharing failed."
fi

exit 0