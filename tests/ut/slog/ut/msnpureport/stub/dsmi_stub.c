/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static int g_dsmiAoCollectLogRet = 0;
static unsigned int g_dsmiAoCollectLogSize = 0;
static char* g_dsmiAoCollectLogBuffer = NULL;

void SetDsmiAoCollectLogRet(int ret) { g_dsmiAoCollectLogRet = ret; }

void SetDsmiAoCollectLogSize(unsigned int size) { g_dsmiAoCollectLogSize = size; }

void SetDsmiAoCollectLogBuffer(char* buffer) { g_dsmiAoCollectLogBuffer = buffer; }

int dsmi_ao_collect_log(int device_id, void* buffer, unsigned int* size)
{
    if (g_dsmiAoCollectLogRet != 0) {
        return g_dsmiAoCollectLogRet;
    }

    if (buffer != NULL && g_dsmiAoCollectLogBuffer != NULL && size != NULL) {
        unsigned int copySize = (g_dsmiAoCollectLogSize < *size) ? g_dsmiAoCollectLogSize : *size;
        memcpy(buffer, g_dsmiAoCollectLogBuffer, copySize);
        *size = copySize;
    }

    return 0;
}