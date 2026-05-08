/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/**
 * 错误信息整改排查结果：
 * 1. 文件内容：包含两个类型转换函数 aclFloat16ToFloatImpl 和 aclFloatToFloat16Impl
 * 2. 错误上报：无 REPORT_INNER_ERROR / REPORT_INPUT_ERROR 调用
 * 3. 日志输出：无 RT_LOG_ERROR 等日志输出
 * 4. 返回值：函数直接返回转换值，无错误返回路径
 * 5. 整改结论：无需整改，文件不涉及错误信息上报
 */

#include "acl/acl_base.h"
#include "acl_rt_impl.h"
#include "fp16_impl.h"

float aclFloat16ToFloatImpl(aclFloat16 value)
{
    return acl::Fp16ToFloat(value);
}

aclFloat16 aclFloatToFloat16Impl(float value)
{
    return acl::FloatToFp16(value);
}
