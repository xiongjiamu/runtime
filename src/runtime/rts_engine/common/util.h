/**
* @file util.h
*
* Copyright (c) Huawei Technologies Co., Ltd. 2012-2021. All rights reserved.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
*/

#ifndef RTS_ENGINE_COMMON_UTIL_H
#define RTS_ENGINE_COMMON_UTIL_H

#include <cstdint>
#include "runtime/base.h"
#include "ge/ge_api_error_codes.h"
#include "graph/utils/node_utils.h"

namespace cce {
namespace runtime {
    /**
     * Get soc version by ge context or rtGetSocVersion
     * @return The status whether call interface successfully
     */
    ge::Status GetSocVersion(char_t *version, int32_t socVersionLen);

    ge::Status IsNeedCalcOpRunningParam(const ge::Node &geNode, bool &isNeed);

    ge::Status IsSupportFftsPlus(bool &isSupportFlag);
}
}
#endif