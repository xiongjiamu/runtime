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

# Cross-server mode
echo "[INFO]: Running cross-server mode"

# Get server and client information
read -p "Please enter your local IP address (Server IP): " server_ip
read -p "Please enter Client's IP address: " client_ip
read -p "Please enter Client's username: " client_user
read -p "Please enter project path on Client: " client_path

# Run server locally
echo "[INFO]: Running server locally..."
./build/server > output_msg_server.txt 2>&1 &
pid_server=$!

# Wait a moment for server to start
 sleep 2

# Run client on remote server with Server IP address
echo "[INFO]: Running client on remote server..."
ssh $client_user@$client_ip "cd $client_path && ./build/client $server_ip" > output_msg_client.txt 2>&1 &
pid_client=$!

# Wait for both server and client to complete
wait $pid_server $pid_client

# Check test results
source_value=$(grep "Source data:" output_msg_server.txt | awk -F':' '{gsub(/^ +| +$/, "", $2); print $2}' | head -n 1)
destination_value=$(grep "Destination data:" output_msg_client.txt | awk -F':' '{gsub(/^ +| +$/, "", $2); print $2}' | head -n 1)

if [ "$source_value" = "$destination_value" ] && [ -n "$source_value" ]; then
    echo "[SUCCESS]: Cross-server memory sharing test completed"
else
    echo "[FAILURE]: Cross-server memory sharing test completed"
fi

exit 0