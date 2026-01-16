#!/bin/bash
# Copyright (c) Huawei Technologies Co., Ltd. 2020. All rights reserved.
# Description: add aicpu-cust-sd to cgroup to limit resource use
# ==============================================================================
set -e
if grep '^[[:digit:]]*$' <<< $1 1>/dev/null && grep '^[[:digit:]]*$' <<< $2 1>/dev/null && grep '^[[:digit:]]*$' <<< $3 1>/dev/null;then

if [ -w "/sys/fs/cgroup/memory/usermemory/dev$2/vf$3/cust_aicpu/cgroup.procs" ]; then
echo $1 > /sys/fs/cgroup/memory/usermemory/dev$2/vf$3/cust_aicpu/cgroup.procs
else
echo $1 > /sys/fs/cgroup/memory/usermemory/cust_aicpu/cgroup.procs
fi

if [ -w "/sys/fs/cgroup/hugetlb/usermemory/dev$2/vf$3/cust_aicpu/cgroup.procs" ]; then
echo $1 > /sys/fs/cgroup/hugetlb/usermemory/dev$2/vf$3/cust_aicpu/cgroup.procs
fi

if [ -w "/sys/fs/cgroup/cpu/cust_aicpu/cgroup.procs" ]; then
echo $1 > /sys/fs/cgroup/cpu/cust_aicpu/cgroup.procs
fi
fi
