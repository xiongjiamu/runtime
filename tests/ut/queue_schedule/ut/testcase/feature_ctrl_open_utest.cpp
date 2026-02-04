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
#include "queue_schedule_feature_ctrl.h"

using namespace bqs;

class QSFeatureCtrlUtest : public ::testing::Test {
public:
    virtual void SetUp() {}

    virtual void TearDown() {
        GlobalMockObject::verify();
    }
};

TEST_F(QSFeatureCtrlUtest, IsSupportSetVisibleDevices)
{
    EXPECT_EQ(QSFeatureCtrl::IsSupportSetVisibleDevices(1), true);
}

TEST_F(QSFeatureCtrlUtest, ShouldSetThreadFIFO)
{
    EXPECT_EQ(QSFeatureCtrl::ShouldSetThreadFIFO(0U), false);
}

TEST_F(QSFeatureCtrlUtest, ShouldAddToCGroup)
{
    EXPECT_EQ(QSFeatureCtrl::ShouldAddToCGroup(0U), true);
}

TEST_F(QSFeatureCtrlUtest, UseErrorLogThreshold)
{
    EXPECT_EQ(QSFeatureCtrl::UseErrorLogThreshold(0U), false);
}

TEST_F(QSFeatureCtrlUtest, ShouldDisableRecvRequestEvent)
{
    EXPECT_EQ(QSFeatureCtrl::ShouldDisableRecvRequestEvent(0U), false);
}

TEST_F(QSFeatureCtrlUtest, ShouldSetPidPriority)
{
    EXPECT_EQ(QSFeatureCtrl::ShouldSetPidPriority(0U), false);
}