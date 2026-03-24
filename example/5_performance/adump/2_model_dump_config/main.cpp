/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <iostream>
#include <vector>
#include "acl/acl.h"
#include "acl/acl_dump.h"
#include "aclnnop/aclnn_add.h"
#include "utils.h"

using namespace std;

namespace {
    int Init(int32_t deviceId, aclrtStream* stream)
    {
        CHECK_ERROR(aclInit(nullptr));
        CHECK_ERROR(aclrtSetDevice(deviceId));
        CHECK_ERROR(aclrtCreateStream(stream));
        return 0;
    }

    int64_t GetShapeSize(const std::vector<int64_t> &shape)
    {
        int64_t shapeSize = 1;
        for (auto dim : shape) {
            shapeSize *= dim;
        }
        return shapeSize;
    }

    template <typename T>
    int CreateAclTensor(const std::vector<T> &hostData, const std::vector<int64_t> &shape, void **deviceAddr,
        aclDataType dataType, aclTensor **tensor)
    {
        const auto size = GetShapeSize(shape) * sizeof(T);
        CHECK_ERROR(aclrtMalloc(deviceAddr, size, ACL_MEM_MALLOC_HUGE_FIRST));
        CHECK_ERROR(aclrtMemcpy(*deviceAddr, size, hostData.data(), size, ACL_MEMCPY_HOST_TO_DEVICE));

        std::vector<int64_t> strides(shape.size(), 1);
        for (int64_t i = static_cast<int64_t>(shape.size()) - 2; i >= 0; --i) {
            strides[i] = shape[i + 1] * strides[i + 1];
        }
        *tensor = aclCreateTensor(shape.data(), shape.size(), dataType, strides.data(), 0, aclFormat::ACL_FORMAT_ND,
            shape.data(), shape.size(), *deviceAddr);
        if (*tensor == nullptr) {
            ERROR_LOG("Create aclTensor failed.");
            return -1;
        }
        return 0;
    }

    void DestroyTensorResources(aclTensor *self, aclTensor *other, aclScalar *alpha, aclTensor *out)
    {
        if (self != nullptr) {
            aclDestroyTensor(self);
        }
        if (other != nullptr) {
            aclDestroyTensor(other);
        }
        if (alpha != nullptr) {
            aclDestroyScalar(alpha);
        }
        if (out != nullptr) {
            aclDestroyTensor(out);
        }
    }
}

int main()
{
    const int32_t deviceId = 0;
    const char *dumpCfgPath = "./acl.json";
    aclrtStream stream = nullptr;

    CHECK_ERROR(Init(deviceId, &stream));
    CHECK_ERROR(aclmdlInitDump());
    CHECK_ERROR(aclmdlSetDump(dumpCfgPath));

    const char *dumpPath = acldumpGetPath(DATA_DUMP);
    if (dumpPath != nullptr) {
        INFO_LOG("Configured model dump path is: %s", dumpPath);
    } else {
        WARN_LOG("acldumpGetPath(DATA_DUMP) returned null after aclmdlSetDump.");
    }

    std::vector<int64_t> shape{4, 2};
    std::vector<float> selfHostData = {0, 1, 2, 3, 4, 5, 6, 7};
    std::vector<float> otherHostData = {1, 1, 1, 2, 2, 2, 3, 3};
    std::vector<float> outHostData = {0, 0, 0, 0, 0, 0, 0, 0};
    float alphaValue = 1.0f;

    void *selfDeviceAddr = nullptr;
    void *otherDeviceAddr = nullptr;
    void *outDeviceAddr = nullptr;
    void *workspaceAddr = nullptr;
    aclTensor *self = nullptr;
    aclTensor *other = nullptr;
    aclTensor *out = nullptr;
    aclScalar *alpha = nullptr;

    CHECK_ERROR(CreateAclTensor(selfHostData, shape, &selfDeviceAddr, aclDataType::ACL_FLOAT, &self));
    CHECK_ERROR(CreateAclTensor(otherHostData, shape, &otherDeviceAddr, aclDataType::ACL_FLOAT, &other));
    CHECK_ERROR(CreateAclTensor(outHostData, shape, &outDeviceAddr, aclDataType::ACL_FLOAT, &out));

    alpha = aclCreateScalar(&alphaValue, aclDataType::ACL_FLOAT);
    if (alpha == nullptr) {
        ERROR_LOG("Create alpha Scalar failed.");
        return -1;
    }

    uint64_t workspaceSize = 0;
    aclOpExecutor *executor = nullptr;
    CHECK_ERROR(aclnnAddGetWorkspaceSize(self, other, alpha, out, &workspaceSize, &executor));
    if (workspaceSize > 0UL) {
        CHECK_ERROR(aclrtMalloc(&workspaceAddr, workspaceSize, ACL_MEM_MALLOC_HUGE_FIRST));
    }
    CHECK_ERROR(aclnnAdd(workspaceAddr, workspaceSize, executor, stream));
    CHECK_ERROR(aclrtSynchronizeStream(stream));

    std::vector<float> resultData(GetShapeSize(shape), 0.0f);
    CHECK_ERROR(aclrtMemcpy(resultData.data(), resultData.size() * sizeof(float), outDeviceAddr,
        resultData.size() * sizeof(float), ACL_MEMCPY_DEVICE_TO_HOST));
    for (int64_t i = 0; i < static_cast<int64_t>(resultData.size()); ++i) {
        INFO_LOG("result[%ld] is: %f", i, resultData[i]);
    }

    CHECK_ERROR(aclmdlFinalizeDump());
    DestroyTensorResources(self, other, alpha, out);

    if (workspaceAddr != nullptr) {
        CHECK_ERROR(aclrtFree(workspaceAddr));
    }
    CHECK_ERROR(aclrtFree(selfDeviceAddr));
    CHECK_ERROR(aclrtFree(otherDeviceAddr));
    CHECK_ERROR(aclrtFree(outDeviceAddr));

    CHECK_ERROR(aclrtDestroyStream(stream));
    CHECK_ERROR(aclrtResetDeviceForce(deviceId));
    CHECK_ERROR(aclFinalize());
    INFO_LOG("Run the model dump config sample successfully.");
    return 0;
}
