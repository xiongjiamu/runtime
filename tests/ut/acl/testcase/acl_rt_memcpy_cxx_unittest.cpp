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
#include "acl/acl_rt_cxx.h"
#include "gtest/gtest.h"

class AclRtMemcpyCxxTest : public testing::Test
{
protected:
    static void SetUpTestCase()
    {
        std::cout << "aclrtMemcpy C++ test start" << std::endl;
    }

    static void TearDownTestCase()
    {
        std::cout << "aclrtMemcpy C++ test end" << std::endl;
    }

    virtual void SetUp() {}

    virtual void TearDown() {}
};

TEST_F(AclRtMemcpyCxxTest, aclrtMemcpyH2DTest)
{
    void *dst = reinterpret_cast<void *>(0x1000);
    const void *src = reinterpret_cast<const void *>(0x2000);
    size_t destMax = 1024;
    size_t count = 512;

    EXPECT_EQ(acl::aclrtMemcpyH2D(dst, destMax, src, count), ACL_SUCCESS);
}

TEST_F(AclRtMemcpyCxxTest, aclrtMemcpyD2HTest)
{
    void *dst = reinterpret_cast<void *>(0x1000);
    const void *src = reinterpret_cast<const void *>(0x2000);
    size_t destMax = 1024;
    size_t count = 512;

    EXPECT_EQ(acl::aclrtMemcpyD2H(dst, destMax, src, count), ACL_SUCCESS);
}

TEST_F(AclRtMemcpyCxxTest, aclrtMemcpyH2HTest)
{
    void *dst = reinterpret_cast<void *>(0x1000);
    const void *src = reinterpret_cast<const void *>(0x2000);
    size_t destMax = 1024;
    size_t count = 512;

    EXPECT_EQ(acl::aclrtMemcpyH2H(dst, destMax, src, count), ACL_SUCCESS);
}

TEST_F(AclRtMemcpyCxxTest, aclrtMemcpyD2DTest)
{
    void *dst = reinterpret_cast<void *>(0x1000);
    const void *src = reinterpret_cast<const void *>(0x2000);
    size_t destMax = 1024;
    size_t count = 512;

    EXPECT_EQ(acl::aclrtMemcpyD2D(dst, destMax, src, count), ACL_SUCCESS);
}

TEST_F(AclRtMemcpyCxxTest, aclrtMemcpyTemplateTest)
{
    int *dst = reinterpret_cast<int *>(0x1000);
    const int *src = reinterpret_cast<const int *>(0x2000);
    size_t destMax = 1024 * sizeof(int);
    size_t count = 100;

    EXPECT_EQ(acl::aclrtMemcpyH2D(dst, destMax, src, count), ACL_SUCCESS);
    EXPECT_EQ(acl::aclrtMemcpyD2H(dst, destMax, src, count), ACL_SUCCESS);
    EXPECT_EQ(acl::aclrtMemcpyH2H(dst, destMax, src, count), ACL_SUCCESS);
    EXPECT_EQ(acl::aclrtMemcpyD2D(dst, destMax, src, count), ACL_SUCCESS);
}

TEST_F(AclRtMemcpyCxxTest, aclrtMemcpyKindTemplateTest)
{
    void *dst = reinterpret_cast<void *>(0x1000);
    const void *src = reinterpret_cast<const void *>(0x2000);
    size_t destMax = 1024;
    size_t count = 512;

    EXPECT_EQ(acl::aclrtMemcpy<ACL_MEMCPY_HOST_TO_DEVICE>(dst, destMax, src, count), ACL_SUCCESS);
    EXPECT_EQ(acl::aclrtMemcpy<ACL_MEMCPY_DEVICE_TO_HOST>(dst, destMax, src, count), ACL_SUCCESS);
    EXPECT_EQ(acl::aclrtMemcpy<ACL_MEMCPY_HOST_TO_HOST>(dst, destMax, src, count), ACL_SUCCESS);
    EXPECT_EQ(acl::aclrtMemcpy<ACL_MEMCPY_DEVICE_TO_DEVICE>(dst, destMax, src, count), ACL_SUCCESS);
}

TEST_F(AclRtMemcpyCxxTest, aclrtMemcpyAsyncH2DTest)
{
    void *dst = reinterpret_cast<void *>(0x1000);
    const void *src = reinterpret_cast<const void *>(0x2000);
    size_t destMax = 1024;
    size_t count = 512;
    aclrtStream stream = reinterpret_cast<aclrtStream>(0x3000);

    EXPECT_EQ(acl::aclrtMemcpyH2DAsync(dst, destMax, src, count, stream), ACL_SUCCESS);
}

TEST_F(AclRtMemcpyCxxTest, aclrtMemcpyAsyncD2HTest)
{
    void *dst = reinterpret_cast<void *>(0x1000);
    const void *src = reinterpret_cast<const void *>(0x2000);
    size_t destMax = 1024;
    size_t count = 512;
    aclrtStream stream = reinterpret_cast<aclrtStream>(0x3000);

    EXPECT_EQ(acl::aclrtMemcpyD2HAsync(dst, destMax, src, count, stream), ACL_SUCCESS);
}

TEST_F(AclRtMemcpyCxxTest, aclrtMemcpyAsyncH2HTest)
{
    void *dst = reinterpret_cast<void *>(0x1000);
    const void *src = reinterpret_cast<const void *>(0x2000);
    size_t destMax = 1024;
    size_t count = 512;
    aclrtStream stream = reinterpret_cast<aclrtStream>(0x3000);

    EXPECT_EQ(acl::aclrtMemcpyH2HAsync(dst, destMax, src, count, stream), ACL_SUCCESS);
}

TEST_F(AclRtMemcpyCxxTest, aclrtMemcpyAsyncD2DTest)
{
    void *dst = reinterpret_cast<void *>(0x1000);
    const void *src = reinterpret_cast<const void *>(0x2000);
    size_t destMax = 1024;
    size_t count = 512;
    aclrtStream stream = reinterpret_cast<aclrtStream>(0x3000);

    EXPECT_EQ(acl::aclrtMemcpyD2DAsync(dst, destMax, src, count, stream), ACL_SUCCESS);
}

TEST_F(AclRtMemcpyCxxTest, aclrtMemcpyAsyncTemplateTest)
{
    int *dst = reinterpret_cast<int *>(0x1000);
    const int *src = reinterpret_cast<const int *>(0x2000);
    size_t destMax = 1024 * sizeof(int);
    size_t count = 100;
    aclrtStream stream = reinterpret_cast<aclrtStream>(0x3000);

    EXPECT_EQ(acl::aclrtMemcpyH2DAsync(dst, destMax, src, count, stream), ACL_SUCCESS);
    EXPECT_EQ(acl::aclrtMemcpyD2HAsync(dst, destMax, src, count, stream), ACL_SUCCESS);
    EXPECT_EQ(acl::aclrtMemcpyH2HAsync(dst, destMax, src, count, stream), ACL_SUCCESS);
    EXPECT_EQ(acl::aclrtMemcpyD2DAsync(dst, destMax, src, count, stream), ACL_SUCCESS);
}

TEST_F(AclRtMemcpyCxxTest, aclrtMemcpyAsyncKindTemplateTest)
{
    void *dst = reinterpret_cast<void *>(0x1000);
    const void *src = reinterpret_cast<const void *>(0x2000);
    size_t destMax = 1024;
    size_t count = 512;
    aclrtStream stream = reinterpret_cast<aclrtStream>(0x3000);

    EXPECT_EQ(acl::aclrtMemcpyAsync<ACL_MEMCPY_HOST_TO_DEVICE>(dst, destMax, src, count, stream), ACL_SUCCESS);
    EXPECT_EQ(acl::aclrtMemcpyAsync<ACL_MEMCPY_DEVICE_TO_HOST>(dst, destMax, src, count, stream), ACL_SUCCESS);
    EXPECT_EQ(acl::aclrtMemcpyAsync<ACL_MEMCPY_HOST_TO_HOST>(dst, destMax, src, count, stream), ACL_SUCCESS);
    EXPECT_EQ(acl::aclrtMemcpyAsync<ACL_MEMCPY_DEVICE_TO_DEVICE>(dst, destMax, src, count, stream), ACL_SUCCESS);
}

TEST_F(AclRtMemcpyCxxTest, aclrtMemcpyWithKindTemplateTest)
{
    int *dst = reinterpret_cast<int *>(0x1000);
    const int *src = reinterpret_cast<const int *>(0x2000);
    size_t destMax = 1024 * sizeof(int);
    size_t count = 100;

    EXPECT_EQ(acl::aclrtMemcpy(dst, destMax, src, count, ACL_MEMCPY_HOST_TO_DEVICE), ACL_SUCCESS);
    EXPECT_EQ(acl::aclrtMemcpy(dst, destMax, src, count, ACL_MEMCPY_DEVICE_TO_HOST), ACL_SUCCESS);
}