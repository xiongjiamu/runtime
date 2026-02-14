/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include "dump_resource_safe_map.h"
namespace Adx {

int32_t DumpStreamCreate(DumpStreamInfo** ptr)
{
    if (ptr == nullptr) {
        IDE_LOGE("Dump stream create failed, ptr is null");
        return ADUMP_FAILED;
    }
    DumpStreamInfo* dumpPtr = new DumpStreamInfo();
    if (!dumpPtr) {
        IDE_LOGE("Dump stream malloc failed");
        *ptr = nullptr;
        return ADUMP_FAILED;
    }
    *ptr = dumpPtr;
    dumpPtr->completed = false; // 初始化完成标志
    aclError ret = aclrtCreateEventExWithFlag(&(dumpPtr->mainStmEvt), ACL_EVENT_SYNC);
    if (ret != ACL_SUCCESS) {
        IDE_LOGE("create main stream event failed");
        return ret;
    }
    IDE_LOGI("create dump stream event");
    ret = aclrtCreateEventExWithFlag(&(dumpPtr->dumpStmEvt), ACL_EVENT_SYNC);
    if (ret != ACL_SUCCESS) {
        IDE_LOGE("create dump stream event failed");
        return ret;
    }
    IDE_LOGI("create main stream");
    ret = aclrtCreateStream(&(dumpPtr->stm));
    if (ret != ACL_SUCCESS) {
        IDE_LOGE("create dump stream failed");
        return ret;
    }
    return ADUMP_SUCCESS;
}

void DumpStreamFree(DumpStreamInfo* ptr)
{
    if (!ptr) {
        return;
    }
    if (ptr->mainStmEvt) {
        aclrtDestroyEvent(ptr->mainStmEvt);
    }
    if (ptr->dumpStmEvt) {
        aclrtDestroyEvent(ptr->dumpStmEvt);
    }
    if (ptr->stm) {
        aclrtDestroyStream(ptr->stm);
    }
    ptr->inputTensors.clear();
    ptr->outputTensors.clear();
    if (ptr) {
        delete ptr;
    }
}

} // namespace Adx