/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef TSD_PACKAGE_VERIFY_H
#define TSD_PACKAGE_VERIFY_H

#include <string>
#include "tsd/status.h"

namespace tsd {
class PackageVerify {
public:
    PackageVerify(const std::string &pkgPath) : pkgPath_(pkgPath) {};
    ~PackageVerify() = default;

    TSD_StatusT VerifyPackage() const;
private:
    PackageVerify(PackageVerify const&) = delete;
    PackageVerify& operator=(PackageVerify const&) = delete;
    PackageVerify(PackageVerify&&) = delete;
    PackageVerify& operator=(PackageVerify&&) = delete;

    TSD_StatusT IsPackageValid() const;
    TSD_StatusT ChangePackageMode() const;
    bool IsPackageNeedCmsVerify() const;
    bool IsSupportCmsVerify() const;
    bool IsCmsVerifyPackage() const;
    TSD_StatusT VerifyPackageByCms() const;
    TSD_StatusT VerifyPackageByDrv() const;
    uint32_t GetVerifyDeviceId() const;

    std::string pkgPath_;
};

} // namespace tsd

#endif // TSD_PACKAGE_VERIFY_H