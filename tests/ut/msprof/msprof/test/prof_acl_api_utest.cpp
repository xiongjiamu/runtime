/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include <cstring>
#include <vector>

#include "acl/acl_prof.h"
#include "toolchain/prof_acl_api.h"

class PROF_ACL_API_TEST : public testing::Test {
protected:
    void TearDown() override { GlobalMockObject::verify(); }
};

// ----- aclprofSetConfig: pure input validation -----
TEST_F(PROF_ACL_API_TEST, SetConfig_InvalidTypeMin)
{
    EXPECT_EQ(ACL_ERROR_INVALID_PARAM, aclprofSetConfig(ACL_PROF_ARGS_MIN, "x", 1));
}

TEST_F(PROF_ACL_API_TEST, SetConfig_InvalidTypeMax)
{
    EXPECT_EQ(ACL_ERROR_INVALID_PARAM, aclprofSetConfig(ACL_PROF_ARGS_MAX, "x", 1));
}

TEST_F(PROF_ACL_API_TEST, SetConfig_ConfigLengthTooLarge)
{
    EXPECT_EQ(ACL_ERROR_INVALID_PARAM,
              aclprofSetConfig(static_cast<aclprofConfigType>(ACL_PROF_ARGS_MIN + 1), "x", 1024));
}

TEST_F(PROF_ACL_API_TEST, SetConfig_NullConfig)
{
    EXPECT_EQ(ACL_ERROR_INVALID_PARAM,
              aclprofSetConfig(static_cast<aclprofConfigType>(ACL_PROF_ARGS_MIN + 1), nullptr, 10));
}

TEST_F(PROF_ACL_API_TEST, SetConfig_LengthMismatch)
{
    EXPECT_EQ(ACL_ERROR_INVALID_PARAM,
              aclprofSetConfig(static_cast<aclprofConfigType>(ACL_PROF_ARGS_MIN + 1), "abc", 10));
}

// ----- aclprofGetSupportedFeatures(V2): null-arg validators -----
TEST_F(PROF_ACL_API_TEST, GetSupportedFeatures_NullSize)
{
    void *data = nullptr;
    EXPECT_EQ(ACL_ERROR_INVALID_PARAM, aclprofGetSupportedFeatures(nullptr, &data));
}

TEST_F(PROF_ACL_API_TEST, GetSupportedFeatures_NullDataPtr)
{
    size_t sz = 0;
    EXPECT_EQ(ACL_ERROR_INVALID_PARAM, aclprofGetSupportedFeatures(&sz, nullptr));
}

TEST_F(PROF_ACL_API_TEST, GetSupportedFeatures_DataNotNullptr)
{
    size_t sz = 0;
    int dummy;
    void *data = &dummy;  // *featuresData != nullptr → reject
    EXPECT_EQ(ACL_ERROR_INVALID_PARAM, aclprofGetSupportedFeatures(&sz, &data));
}

TEST_F(PROF_ACL_API_TEST, GetSupportedFeaturesV2_NullArgs)
{
    void *data = nullptr;
    size_t sz = 0;
    EXPECT_EQ(ACL_ERROR_INVALID_PARAM, aclprofGetSupportedFeaturesV2(nullptr, &data));
    EXPECT_EQ(ACL_ERROR_INVALID_PARAM, aclprofGetSupportedFeaturesV2(&sz, nullptr));
}

// ----- aclprofDestroyConfig: input validation -----
TEST_F(PROF_ACL_API_TEST, DestroyConfig_Null)
{
    EXPECT_EQ(ACL_ERROR_INVALID_PARAM, aclprofDestroyConfig(nullptr));
}

// ----- aclprofWarmup: nullptr check -----
TEST_F(PROF_ACL_API_TEST, Warmup_Null)
{
    EXPECT_EQ(ACL_ERROR_INVALID_PARAM, aclprofWarmup(nullptr));
}

// ----- aclprofCreateConfig: invalid params -----
TEST_F(PROF_ACL_API_TEST, CreateConfig_NullListWithNonzeroNum)
{
    // deviceNums != 0 && deviceIdList == nullptr → fail
    EXPECT_EQ(nullptr, aclprofCreateConfig(nullptr, 1, ACL_AICORE_NONE, nullptr, 0));
}

TEST_F(PROF_ACL_API_TEST, CreateConfig_AicoreEventsNotNull)
{
    uint32_t ids[1] = {0};
    // aclprofAicoreEvents is opaque/incomplete in this header; cast a non-null sentinel
    auto *ev = reinterpret_cast<aclprofAicoreEvents *>(0x1);
    EXPECT_EQ(nullptr, aclprofCreateConfig(ids, 1, ACL_AICORE_NONE, ev, 0));
}

TEST_F(PROF_ACL_API_TEST, CreateConfig_DeviceNumsExceedsMax)
{
    uint32_t ids[1] = {0};
    EXPECT_EQ(nullptr, aclprofCreateConfig(ids, 9999u, ACL_AICORE_NONE, nullptr, 0));
}

TEST_F(PROF_ACL_API_TEST, CreateConfig_ZeroDevicesNoMstx)
{
    // deviceNums == 0 && (dataTypeConfig & PROF_MSPROFTX_MASK) == 0 → reject
    EXPECT_EQ(nullptr, aclprofCreateConfig(nullptr, 0, ACL_AICORE_NONE, nullptr, 0));
}
