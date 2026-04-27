/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef DSMI_STUB_H
#define DSMI_STUB_H

#include <stdint.h>

void SetDsmiAoCollectLogRet(int ret);
void SetDsmiAoCollectLogSize(unsigned int size);
void SetDsmiAoCollectLogBuffer(char* buffer);
int dsmi_ao_collect_log(int device_id, void* buffer, unsigned int* size);

#endif