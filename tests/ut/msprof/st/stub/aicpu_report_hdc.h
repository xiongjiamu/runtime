/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
/*!
 * Stub for closed-source aicpu_report_hdc.h (OSS build compatibility).
 */
#ifndef AICPU_REPORT_HDC_STUB_H
#define AICPU_REPORT_HDC_STUB_H

#include <cstdint>
#include <string>
#include <memory>

class AicpuReportHdc {
public:
    AicpuReportHdc();
    ~AicpuReportHdc();
    int32_t Init(std::string &moduleName);
    int32_t Report(void *rData) const;
    int32_t UnInit();
private:
    bool started_{false};
};

#endif  // AICPU_REPORT_HDC_STUB_H
