/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/*
 * This sample demonstrates cross-server memory sharing
 * using two independent processes (i.e., Server and Client) on different devices.
 */

#include "acl/acl.h"
#include "utils.h"
#include "mem_utils.h"
#include <cstdio>
#include <cstring>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

int32_t main(int argc, char* argv[])
{
    if (argc != 2) {
        ERROR_LOG("Client: usage: %s <Server IP address>", argv[0]);
        return -1;
    }

    const char* server_ip = argv[1];
    aclInit(nullptr);
    int32_t deviceId = 0;
    aclrtSetDevice(deviceId);
    aclrtStream stream = nullptr;
    aclrtCreateStream(&stream);

    // Create UDP socket
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        ERROR_LOG("Client: create socket failed");
        return -1;
    }

    // Server address
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(server_ip);
    server_addr.sin_port = htons(8888);

    // Send a connection message to Server
    char buffer[1] = {0};
    int send_len = sendto(sockfd, buffer, sizeof(buffer), 0, (struct sockaddr*)&server_addr, sizeof(server_addr));
    if (send_len < 0) {
        ERROR_LOG("Client: send connection message failed");
        close(sockfd);
        return -1;
    }
    INFO_LOG("Client: connected to Server");

    // Receive shareable handle from Server
    aclrtMemFabricHandle shareableHandle = {};
    aclrtDrvMemHandle handle = nullptr;
    socklen_t server_len = sizeof(server_addr);
    int recv_len = recvfrom(sockfd, &shareableHandle, sizeof(shareableHandle), 0, (struct sockaddr*)&server_addr, &server_len);
    if (recv_len < 0) {
        ERROR_LOG("Client: receive shareable handle failed");
        close(sockfd);
        return -1;
    }
    CHECK_ERROR(aclrtMemImportFromShareableHandleV2(&shareableHandle, ACL_MEM_SHARE_HANDLE_TYPE_FABRIC, 0x0, &handle));
    INFO_LOG("Client: import shareable handle successfully");

    // Get memory allocation granularity
    const size_t data_size = 1024 * sizeof(float);
    aclrtPhysicalMemProp prop = {};
    prop.handleType = ACL_MEM_HANDLE_TYPE_NONE;
    prop.allocationType = ACL_MEM_ALLOCATION_TYPE_PINNED;
    prop.location.type = ACL_MEM_LOCATION_TYPE_DEVICE;
    prop.location.id = 0;
    prop.memAttr = ACL_HBM_MEM_NORMAL;

    size_t granularity = 0UL;
    CHECK_ERROR(aclrtMemGetAllocationGranularity(&prop, ACL_RT_MEM_ALLOC_GRANULARITY_MINIMUM, &granularity));
    INFO_LOG("Client: get memory allocation granularity successfully, granularity = %d", static_cast<int32_t>(granularity));

    // Reserve virtual memory
    void *virPtr = nullptr;
    CHECK_ERROR(aclrtReserveMemAddress(&virPtr, granularity, 0, nullptr, 0));
    INFO_LOG("Client: reserve virtual memory successfully");

    // Map virtual memory to physical memory
    CHECK_ERROR(aclrtMapMem(virPtr, granularity, 0, handle, 0));
    INFO_LOG("Client: map virtual memory address to physical memory handle");

    // Set memory access permissions
    aclrtMemAccessDesc accessDesc = {};
    accessDesc.flags = ACL_RT_MEM_ACCESS_FLAGS_READWRITE;
    accessDesc.location.type = ACL_MEM_LOCATION_TYPE_DEVICE;
    accessDesc.location.id = deviceId;
    CHECK_ERROR(aclrtMemSetAccess(virPtr, granularity, &accessDesc, 1));
    INFO_LOG("Client: set memory access permissions successfully");

    // Copy memory from device to host
    int *hostPtrA;
    CHECK_ERROR(aclrtMallocHost(reinterpret_cast<void**>(&hostPtrA), granularity));
    CHECK_ERROR(aclrtMemcpy(hostPtrA, granularity, virPtr, granularity, ACL_MEMCPY_DEVICE_TO_HOST));
    INFO_LOG("Client: copy memory from device address %p to host address %p", virPtr, hostPtrA);

    // Read the value at address hostPtrA
    int readValue = *hostPtrA;
    INFO_LOG("Destination data: %d", readValue);

    // Unmap virtual memory from physical memory
    CHECK_ERROR(aclrtUnmapMem(virPtr));
    INFO_LOG("Client: unmap virtual memory from physical memory");

    // Write the completion flag to Server
    int32_t flag = 1;
    int send_len = sendto(sockfd, &flag, sizeof(flag), 0, (struct sockaddr*)&server_addr, sizeof(server_addr));
    if (send_len < 0) {
        ERROR_LOG("Client: send completion flag failed");
        close(sockfd);
        return -1;
    }
    INFO_LOG("Client: complete physical memory sharing");

    // Close socket
    close(sockfd);

    // Release the virtual and physical memory
    CHECK_ERROR(aclrtReleaseMemAddress(virPtr));
    CHECK_ERROR(aclrtFreePhysical(handle));
    INFO_LOG("Client: release the virtual and physical memory successfully");

    aclrtDestroyStreamForce(stream);
    aclrtFreeHost(hostPtrA);
    aclrtResetDeviceForce(deviceId);
    aclFinalize();
    return 0;
}