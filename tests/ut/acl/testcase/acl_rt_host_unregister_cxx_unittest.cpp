/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You can not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <iostream>
#include "acl/acl_rt.h"
#include "acl/acl_rt_mem_cxx.h"
#include "gtest/gtest.h"

class AclrtHostUnregisterCxxTest : public testing::Test
{
protected:
    static void SetUpTestCase()
    {
        std::cout << "aclrtHostUnregister C++ test start" << std::endl;
    }

    static void TearDownTestCase()
    {
        std::cout << "aclrtHostUnregister C++ test end" << std::endl;
    }

    virtual void SetUp() {}

    virtual void TearDown() {}
};

TEST_F(AclrtHostUnregisterCxxTest, aclrtHostUnregisterIntPointer)
{
    int *ptr = reinterpret_cast<int *>(0x1000);
    EXPECT_EQ(acl::aclrtHostUnregister(ptr), ACL_SUCCESS);
}

TEST_F(AclrtHostUnregisterCxxTest, aclrtHostUnregisterFloatPointer)
{
    float *ptr = reinterpret_cast<float *>(0x2000);
    EXPECT_EQ(acl::aclrtHostUnregister(ptr), ACL_SUCCESS);
}

TEST_F(AclrtHostUnregisterCxxTest, aclrtHostUnregisterCharPointer)
{
    char *ptr = reinterpret_cast<char *>(0x3000);
    EXPECT_EQ(acl::aclrtHostUnregister(ptr), ACL_SUCCESS);
}

TEST_F(AclrtHostUnregisterCxxTest, aclrtHostUnregisterStructPointer)
{
    struct TestStruct { int a; float b; };
    TestStruct *ptr = reinterpret_cast<TestStruct *>(0x4000);
    EXPECT_EQ(acl::aclrtHostUnregister(ptr), ACL_SUCCESS);
}

TEST_F(AclrtHostUnregisterCxxTest, aclrtHostUnregisterNullPointer)
{
    int *ptr = nullptr;
    EXPECT_EQ(acl::aclrtHostUnregister(ptr), ACL_SUCCESS);
}