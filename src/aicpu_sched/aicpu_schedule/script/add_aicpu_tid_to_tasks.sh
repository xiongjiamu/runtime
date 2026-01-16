#!/bin/bash
# Copyright (c) Huawei Technologies Co., Ltd. 2020. All rights reserved.
# Description: add aicpu tid to tasks for set affinity
# ==============================================================================
set -e
if grep '^[[:digit:]]*$' <<< "$1" 1>/dev/null;then
echo $1 > /sys/fs/cgroup/cpuset/AICPU/tasks
fi
