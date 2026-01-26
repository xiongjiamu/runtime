/**
* @file util.cpp
*
* Copyright (c) Huawei Technologies Co., Ltd. 2012-2021. All rights reserved.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
*/

#include "common/util.h"
#include "feature/inc/base.hpp"
#include "runtime/rt.h"
#include "graph/debug/ge_attr_define.h"
#include "graph/ge_context.h"
#include "runtime/config.h"
#include "ge/ge_api_types.h"


using namespace ge;
namespace cce {
namespace runtime {
ge::Status GetSocVersion(char_t *version, int32_t socVersionLen)
{
    int32_t isHetero = 0;
    rtError_t rtRet = rtGetIsHeterogenous(&isHetero);
    if (rtRet != RT_ERROR_NONE) {
        RT_LOG(RT_LOG_ERROR, "rtGetIsHeterogenous failed, retCode=%#x", rtRet);
        return FAILED;
    }
    // if helper condition, recheck ge option
    if (isHetero == 1) {
        RT_LOG(RT_LOG_INFO, "Heterogenous, need to recheck ge option.");
        auto &geCtx = GetContext();
        std::string option;
        graphStatus geRet = geCtx.GetOption(SOC_VERSION, option);
        if (geRet == SUCCESS) {
            const errno_t ret = strncpy_s(version, static_cast<size_t>(socVersionLen), option.c_str(), option.size());
            COND_LOG(ret != EOK, "strncpy_s failed, retCode=%d, dstLen=%d, srcLen=%zu", ret,
                     socVersionLen, option.size());
            return SUCCESS;
        }
        RT_LOG_CALL_MSG(ERR_MODULE_GE, "Get ge option failed, geRet=%#x", geRet);
    } else {
        rtRet = rtGetSocVersion(version, static_cast<uint32_t>(socVersionLen));
        if (rtRet == RT_ERROR_NONE) {
            return SUCCESS;
        }
        RT_LOG(RT_LOG_ERROR, "rtGetSocVersion failed, retCode=%#x", rtRet);
    }
    return FAILED;
}

ge::Status IsNeedCalcOpRunningParam(const ge::Node &geNode, bool &isNeed)
{
    ge::OpDescPtr opDesc = geNode.GetOpDesc();
    if (opDesc == nullptr) {
        RT_LOG_CALL_MSG(ERR_MODULE_GE, "calculate op running param failed, as op desc is null");
        return ge::FAILED;
    }
    bool unknownShape = false;
    if (ge::NodeUtils::GetNodeUnknownShapeStatus(geNode, unknownShape) == ge::GRAPH_SUCCESS) {
        if (unknownShape) {
            bool isNoTiling = false;
            (void)ge::AttrUtils::GetBool(opDesc, ATTR_NAME_OP_NO_TILING, isNoTiling);
            if (!isNoTiling) {
                RT_LOG(RT_LOG_INFO, "op: %s is unknownShape node, do not need to calc tensor size.",
                    geNode.GetName().c_str());
                isNeed = false; // unknownshape && not notiling
                return ge::SUCCESS;
            }
            RT_LOG(RT_LOG_INFO, "op: %s is unknownShape node, but is no tiling, need to calc tensor size.",
                geNode.GetName().c_str());
            isNeed = true; // unknownshape && notiling
            return ge::SUCCESS;
        }
        isNeed = true; // not unknownshape
    } else {
        RT_LOG_CALL_MSG(ERR_MODULE_GE, "op: %s get unknown shape status failed.", geNode.GetName().c_str());
        return ge::FAILED;
    }
    return ge::SUCCESS;
}

ge::Status IsSupportFftsPlus(bool &isSupportFlag)
{
    isSupportFlag = false;
    const int32_t kSocVersionLen = 50;
    char_t version[kSocVersionLen] = {0};
    auto ret = GetSocVersion(version, kSocVersionLen);
    if (ret != SUCCESS) {
        RT_LOG(RT_LOG_ERROR, "GetSocVersion failed.");
        return FAILED;
    }

    if ((strncmp(version, "Ascend910B", strlen("Ascend910B")) != 0) &&
        (strncmp(version, "Ascend910_93", strlen("Ascend910_93")) != 0)) {
        RT_LOG(RT_LOG_INFO, "Soc version is [%s], does not support ffts plus engine", version);
        return SUCCESS;
    }

    isSupportFlag = true;
    return SUCCESS;
}
}
}