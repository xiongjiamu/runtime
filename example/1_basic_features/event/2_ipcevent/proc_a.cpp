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
 * Process A (producer) creates an IPC event, shares it with process B,
 * then waits for B to finish its work.
 */

#include <cstdio>
#include <cstring>
#include <unistd.h>
#include "acl/acl.h"
#include "utils.h"
#include "mem_utils.h"

namespace {
// 创建IPC事件并导出句柄
int32_t CreateIpcEventAndExport(aclrtEvent* event, char* eventKey, size_t keyLen) {
    // 创建支持IPC的事件
    CHECK_ERROR(aclrtCreateEventWithFlag(event, ACL_EVENT_IPC));

    // 导出事件句柄（共享key）
    CHECK_ERROR(aclrtIpcGetEventHandle(eventKey, *event));
    INFO_LOG("Process A: IPC event created, key = %s", eventKey);
    return 0;
}

// 导入共享内存并获取设备指针
int32_t ImportIpcMemory(const char* memKey, void** devPtr, uint64_t size) {
    // 根据key导入设备内存
    CHECK_ERROR(aclrtIpcMemImportByKey(devPtr, memKey, 0));
    INFO_LOG("Process A: imported IPC memory, key = %s", memKey);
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

    // 1. 分配共享内存（IPC内存）并导出key
    uint64_t size = 1 * 1024 * 1024;  // 1MB
    int* devPtr = nullptr;
    CHECK_ERROR(aclrtMalloc((void**)&devPtr, size, ACL_MEM_MALLOC_HUGE_FIRST));

    char memKey[256] = "ipc_mem_key";
    size_t keyLen = 65;
    CHECK_ERROR(aclrtIpcMemGetExportKey(devPtr, size, memKey, keyLen, 1));
    INFO_LOG("Process A: got IPC memory key = %s", memKey);

    // 将内存key写入文件，供进程B读取
    memory::WriteFile("file/memKey.bin", "file/memKey.bin.done", memKey, strlen(memKey));

    // 2. 初始化共享内存中的数据
    int initValue = 123;
    CHECK_ERROR(aclrtMemset(devPtr, size, initValue, sizeof(initValue)));
    INFO_LOG("Process A: initialized shared memory with value %d", initValue);

    // 3. 创建IPC事件并导出key
    aclrtEvent ipcEvent = nullptr;
    char eventKey[256] = "ipc_event_key";
    CreateIpcEventAndExport(&ipcEvent, eventKey, sizeof(eventKey));

    // 将事件key写入文件
    memory::WriteFile("file/eventKey.bin", "file/eventKey.bin.done", eventKey, strlen(eventKey));

    // 4. 在流中等待事件（阻塞）
    INFO_LOG("Process A: waiting for IPC event from process B...");
    CHECK_ERROR(aclrtStreamWaitEvent(stream, ipcEvent));

    // 5. 事件触发后，同步流，确保事件完成
    CHECK_ERROR(aclrtSynchronizeStream(stream));
    INFO_LOG("Process A: event received, stream synchronized");

    // 6. 读取共享内存的值，验证是否被进程B修改
    int hostValue = 0;
    CHECK_ERROR(aclrtMemcpy(&hostValue, sizeof(hostValue), devPtr, sizeof(hostValue), ACL_MEMCPY_DEVICE_TO_HOST));
    INFO_LOG("Process A: read value from shared memory = %d", hostValue);

    // 期望值是进程B写入的456
    if (hostValue == 456) {
        INFO_LOG("Process A: verification passed! Value is correct.");
    } else {
        ERROR_LOG("Process A: verification failed! Expected 456, got %d", hostValue);
        return -1;
    }

    // 7. 清理资源
    CloseIpcMemory(memKey);
    CHECK_ERROR(aclrtFree(devPtr));
    CHECK_ERROR(aclrtDestroyEvent(ipcEvent));
    aclrtDestroyStream(stream);
    aclrtResetDevice(deviceId);
    aclFinalize();

    INFO_LOG("Process A: cleanup completed.");
    return 0;
}