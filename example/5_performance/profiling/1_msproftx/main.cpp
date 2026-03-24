/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <iostream>
#include <vector>
#include <unistd.h>
#include <string>
#include "utils.h"
#include "acl/acl.h"
#include "acl/acl_prof.h"

namespace {
void *CreateStampWithMessage(const std::string &message)
{
    void *stamp = aclprofCreateStamp();
    if (stamp == nullptr) {
        ERROR_LOG("aclprofCreateStamp failed for message %s", message.c_str());
        return nullptr;
    }

    aclError ret = aclprofSetStampTraceMessage(stamp, message.c_str(), static_cast<uint32_t>(message.length()));
    if (ret != ACL_SUCCESS) {
        ERROR_LOG("aclprofSetStampTraceMessage(%s) failed with error code %d",
            message.c_str(), static_cast<int32_t>(ret));
        aclprofDestroyStamp(stamp);
        return nullptr;
    }
    return stamp;
}
} // namespace

#define CHECK_PTR(ptr, name) \
    do { \
        if ((ptr) == nullptr) { \
            ERROR_LOG("%s is nullptr", name); \
            return -1; \
        } \
    } while (0)

namespace {
int32_t RunMsproftxSample()
{
    INFO_LOG("-------- Start --------");
    uint32_t deviceIdList[1] = {0};
    aclrtStream stream = nullptr;
    CHECK_ERROR(aclInit(nullptr));
    CHECK_ERROR(aclrtSetDevice(deviceIdList[0]));
    CHECK_ERROR(aclrtCreateStream(&stream));

    std::string aclProfPath = "./output";
    CHECK_ERROR(aclprofInit(aclProfPath.c_str(), aclProfPath.length()));

    aclprofConfig *config = aclprofCreateConfig(deviceIdList, 1, ACL_AICORE_ARITHMETIC_UTILIZATION,
        nullptr, ACL_PROF_ACL_API | ACL_PROF_TASK_TIME | ACL_PROF_MSPROFTX);
    CHECK_PTR(config, "aclprofCreateConfig");
    std::string memFreq = "15";
    CHECK_ERROR(aclprofSetConfig(ACL_PROF_SYS_HARDWARE_MEM_FREQ, memFreq.c_str(), memFreq.length()));
    CHECK_ERROR(aclprofStart(config));

    aclprofStepInfo *stepInfo = aclprofCreateStepInfo();
    CHECK_PTR(stepInfo, "aclprofCreateStepInfo");
    CHECK_ERROR(aclprofGetStepTimestamp(stepInfo, ACL_STEP_START, stream));

    void *loadStamp = CreateStampWithMessage("model_load_mark");
    void *outerRangeStamp = CreateStampWithMessage("forward_pass_push");
    void *innerRangeStamp = CreateStampWithMessage("operator_dispatch_push");
    void *preprocessRangeStamp = CreateStampWithMessage("preprocess_range");
    void *execMarkStamp = CreateStampWithMessage("model_exec_mark");
    CHECK_PTR(loadStamp, "load stamp");
    CHECK_PTR(outerRangeStamp, "outer push stamp");
    CHECK_PTR(innerRangeStamp, "inner push stamp");
    CHECK_PTR(preprocessRangeStamp, "range stamp");
    CHECK_PTR(execMarkStamp, "exec mark stamp");

    CHECK_ERROR(aclprofMark(loadStamp));

    CHECK_ERROR(aclprofPush(outerRangeStamp));
    uint32_t preprocessRangeId = 0;
    CHECK_ERROR(aclprofRangeStart(preprocessRangeStamp, &preprocessRangeId));
    INFO_LOG("Preprocess range start");
    (void)sleep(static_cast<uint8_t>(1));
    CHECK_ERROR(aclprofRangeStop(preprocessRangeId));
    INFO_LOG("Preprocess range stop");

    CHECK_ERROR(aclprofPush(innerRangeStamp));
    INFO_LOG("Nested operator dispatch range start");
    (void)sleep(static_cast<uint8_t>(1));
    CHECK_ERROR(aclprofPop());
    INFO_LOG("Nested operator dispatch range stop");

    INFO_LOG("Model execute start");
    (void)sleep(static_cast<uint8_t>(3));
    INFO_LOG("Model execute end");
    CHECK_ERROR(aclprofMark(execMarkStamp));
    CHECK_ERROR(aclprofPop());

    CHECK_ERROR(aclprofGetStepTimestamp(stepInfo, ACL_STEP_END, stream));
    aclprofDestroyStepInfo(stepInfo);

    aclprofDestroyStamp(loadStamp);
    aclprofDestroyStamp(outerRangeStamp);
    aclprofDestroyStamp(innerRangeStamp);
    aclprofDestroyStamp(preprocessRangeStamp);
    aclprofDestroyStamp(execMarkStamp);

    CHECK_ERROR(aclprofStop(config));
    CHECK_ERROR(aclprofDestroyConfig(config));
    CHECK_ERROR(aclprofFinalize());

    CHECK_ERROR(aclrtDestroyStream(stream));
    CHECK_ERROR(aclrtResetDeviceForce(deviceIdList[0]));
    CHECK_ERROR(aclFinalize());
    INFO_LOG("-------- End --------");
    return 0;
}
} // namespace

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;
    return RunMsproftxSample();
}
