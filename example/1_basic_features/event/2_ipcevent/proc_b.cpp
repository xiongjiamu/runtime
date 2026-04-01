/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/*
 * This sample demonstrates Inter-Process Communication (IPC) event for
 * task synchronization across two processes on the same device.
 * Process B (consumer) imports the IPC event, waits for a signal from process A,
 * then performs work and triggers the event.
 */

#include <cstdio>
#include <cstring>
#include <unistd.h>
#include "acl/acl.h"
#include "utils.h"
#include "mem_utils.h"

namespace {
// 打开IPC事件
int32_t OpenIpcEvent(const char* eventKey, aclrtEvent* event) {
    CHECK_ERROR(aclrtIpcOpenEvent(event, eventKey));
    INFO_LOG("Process B: opened IPC event, key = %s", eventKey);
    return 0;
}

// 导入共享内存
int32_t ImportIpcMemory(const char* memKey, void** devPtr, uint64_t size) {
    CHECK_ERROR(aclrtIpcMemImportByKey(devPtr, memKey, 0));
    INFO_LOG("Process B: imported IPC memory, key = %s", memKey);
    return 0;
}

// 关闭IPC内存
int32_t CloseIpcMemory(const char* memKey) {
    CHECK_ERROR(aclrtIpcMemClose(memKey));
    return 0;
}
} // namespace

int32_t main() {
    aclInit(nullptr);
    int32_t deviceId = 0;
    aclrtSetDevice(deviceId);
    aclrtStream stream = nullptr;
    aclrtCreateStream(&stream);

    // 1. 等待进程A创建文件
    char memKey[256] = {0};
    memory::ReadFile("file/memKey.bin", "file/memKey.bin.done", memKey);
    INFO_LOG("Process B: read memory key = %s", memKey);

    // 2. 导入共享内存
    uint64_t size = 1 * 1024 * 1024;
    int* devPtr = nullptr;
    ImportIpcMemory(memKey, (void**)&devPtr, size);

    // 3. 等待事件key文件
    char eventKey[256] = {0};
    memory::ReadFile("file/eventKey.bin", "file/eventKey.bin.done", eventKey);
    INFO_LOG("Process B: read event key = %s", eventKey);

    // 4. 打开IPC事件
    aclrtEvent ipcEvent = nullptr;
    OpenIpcEvent(eventKey, &ipcEvent);

    // 5. 模拟耗时任务（例如计算或数据准备）
    INFO_LOG("Process B: simulating work...");
    usleep(2000000); // 2秒

    // 6. 修改共享内存中的数据
    int newValue = 456;
    CHECK_ERROR(aclrtMemset(devPtr, sizeof(newValue), newValue, sizeof(newValue)));
    INFO_LOG("Process B: wrote value %d to shared memory", newValue);

    // 7. 记录事件，通知进程A
    INFO_LOG("Process B: recording IPC event...");
    CHECK_ERROR(aclrtRecordEvent(ipcEvent, stream));
    CHECK_ERROR(aclrtSynchronizeStream(stream));
    INFO_LOG("Process B: event recorded.");

    // 8. 关闭IPC事件（消费者必须调用）
    CHECK_ERROR(aclrtIpcCloseEvent(ipcEvent));

    // 9. 清理资源
    CloseIpcMemory(memKey);
    CHECK_ERROR(aclrtDestroyEvent(ipcEvent));
    aclrtDestroyStream(stream);
    aclrtResetDevice(deviceId);
    aclFinalize();

    INFO_LOG("Process B: cleanup completed.");
    return 0;
}