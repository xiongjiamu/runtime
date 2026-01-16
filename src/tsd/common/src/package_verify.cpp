/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include "inc/package_verify.h"

#include <unistd.h>
#include "mmpa/mmpa_api.h"
#include "inc/log.h"
#include "inc/tsd_util.h"
#include "inc/weak_ascend_hal.h"
#include "inc/internal_api.h"
#if (defined CMS_CBB_VERIFY_PKT) || (defined TSD_HOST_LIB)
#include "inc/cmscbb_verify_pkg.h"
#endif
#ifdef VERIFY_PKT_BY_TSDAEMON_CMSCBB
#include "inc/tsdaemon.h"
#endif
#include "inc/package_process_config.h"

namespace tsd {
namespace {
    using VerifyImgFunc = int32_t(*)(HAL_VERIFY_TYPE, HAL_IMG_ID, const char_t *, int32_t);
} // namespace

TSD_StatusT PackageVerify::VerifyPackage() const
{
    TSD_INFO("Start verify package, path=%s", pkgPath_.c_str());

    TSD_StatusT ret = IsPackageValid();
    if (ret != TSD_OK) {
        TSD_ERROR("Verify package failed by path is invalid, ret=%u, path=%s", ret, pkgPath_.c_str());
        return TSD_VERIFY_OPP_FAIL;
    }

    ret = ChangePackageMode();
    if (ret != TSD_OK) {
        TSD_ERROR("Verify package failed by change mode failed, ret=%u, path=%s", ret, pkgPath_.c_str());
        return TSD_VERIFY_OPP_FAIL;
    }

    ret = IsPackageNeedCmsVerify() ? VerifyPackageByCms() : VerifyPackageByDrv();
    if (ret != TSD_OK) {
        TSD_ERROR("Verify package failed, ret=%u, path=%s", ret, pkgPath_.c_str());
        return TSD_VERIFY_OPP_FAIL;
    }

    TSD_INFO("End verify package, ret=%u, path=%s", ret, pkgPath_.c_str());

    return TSD_OK;
}

TSD_StatusT PackageVerify::IsPackageValid() const
{
    if (pkgPath_.empty()) {
        TSD_ERROR("Package path is empty");
        return TSD_INTERNAL_ERROR;
    }

    const int32_t ret = access(pkgPath_.c_str(), F_OK);
    if (ret != EOK) {
        TSD_ERROR("File can not access, ret=%d, path=%s, reason=%s",
                  ret, pkgPath_.c_str(), SafeStrerror().c_str());
        return TSD_INTERNAL_ERROR;
    }

    return TSD_OK;
}

TSD_StatusT PackageVerify::ChangePackageMode() const
{
    // package must have write auth, because need rewrite to remove signature
    const int32_t ret = chmod(pkgPath_.c_str(), (S_IRWXU|S_IRGRP|S_IXGRP));
    if (ret != EOK) {
        TSD_ERROR("Change package mode failed, ret=%d, path=%s, reason=%s",
                  ret, pkgPath_.c_str(), SafeStrerror().c_str());
        return TSD_INTERNAL_ERROR;
    }

    return TSD_OK;
}

bool PackageVerify::IsPackageNeedCmsVerify() const
{
    if ((IsSupportCmsVerify()) && (IsCmsVerifyPackage())) {
        return true;
    }

    return false;
}

bool PackageVerify::IsSupportCmsVerify() const
{
#if (defined CMS_CBB_VERIFY_PKT) || (defined TSD_HOST_LIB)
    return true;
#else
    return false;
#endif
}

bool PackageVerify::IsCmsVerifyPackage() const
{
    if ((pkgPath_.find("Ascend-aicpu_syskernels.tar.gz") != std::string::npos) ||
        (pkgPath_.find("_Ascend-runtime_device-minios.tar.gz") != std::string::npos) ||
        (pkgPath_.find("_Ascend-opp_rt-minios.aarch64.tar.gz") != std::string::npos) ||
        (pkgPath_.find("Ascend-aicpu_extend_syskernels.tar.gz") != std::string::npos) ||
        (pkgPath_.find("Ascend-device-sw-plugin.tar.gz") != std::string::npos) ||
        (pkgPath_.find("transformer_tile_fwk_aicpu_kernel.tar.gz") != std::string::npos)) {
        return true;
    }

    PackageProcessConfig *pkgConf = PackageProcessConfig::GetInstance();
    if (pkgConf->IsConfigPackageInfo(pkgPath_)) {
        return true;
    }

    return false;
}

TSD_StatusT PackageVerify::VerifyPackageByCms() const
{
    TSD_StatusT ret = TSD_VERIFY_OPP_FAIL;
#if (defined CMS_CBB_VERIFY_PKT) || (defined TSD_HOST_LIB)
#ifdef CMS_VERIFY_SIGNED_PKG
    TSD_INFO("only support signed type package by cms");
    ret = CmsCbbVerifyPkg::GetInstance()->VerifyPkgByCmsEnhance(GetVerifyDeviceId(), pkgPath_, false);
#else
    TSD_INFO("support mix type package by cms");
    ret = CmsCbbVerifyPkg::GetInstance()->VerifyPkgByCmsEnhance(GetVerifyDeviceId(), pkgPath_, true);
#endif    
    if (ret != TSD_OK) {
        TSD_ERROR("Cms check failed, ret=%u, path=%s", ret, pkgPath_.c_str());
        return TSD_VERIFY_OPP_FAIL;
    }
#else
    TSD_ERROR("Not support cms but used, ret=%u, path=%s", ret, pkgPath_.c_str());
#endif

    return ret;
}

TSD_StatusT PackageVerify::VerifyPackageByDrv() const
{
    const std::string soName = "libascend_drvupgrade.so";
    const std::string soPath = "/usr/lib64/" + soName;
    void *handle = mmDlopen(soPath.c_str(), MMPA_RTLD_LAZY);
    if (handle == nullptr) {
        handle = mmDlopen(soName.c_str(), MMPA_RTLD_LAZY);
        if (handle == nullptr) {
            TSD_ERROR("Open %s failed, reason=%s, dlerror=%s", soName.c_str(), SafeStrerror().c_str(), dlerror());
            return TSD_INTERNAL_ERROR;
        }
    }
    const ScopeGuard closeGuard([handle]() { (void)mmDlclose(handle); });

    const std::string apiName = "halVerifyImg";
    void * const tempFunc = mmDlsym(handle, apiName.c_str());
    if (tempFunc == nullptr) {
        TSD_ERROR("Get api %s in %s failed", apiName.c_str(), soName.c_str());
        return TSD_INTERNAL_ERROR;
    }

    const VerifyImgFunc verifyImg = reinterpret_cast<VerifyImgFunc>(tempFunc);
    const int32_t ret = verifyImg(VERIFY_TYPE_SOC, ITEE_IMG_ID, pkgPath_.c_str(),
                                  static_cast<int32_t>(HAL_VERIFY_MODE_COVER_WITH_HEAD_OFF));
    if (ret != 0) {
        TSD_ERROR("Check head tag failed, ret=%d, path=%s", ret, pkgPath_.c_str());
        return TSD_VERIFY_OPP_FAIL;
    }

    return TSD_OK;
}

uint32_t PackageVerify::GetVerifyDeviceId() const
{
#ifdef VERIFY_PKT_BY_TSDAEMON_CMSCBB
    TSD_INFO("use tsdaemon to verify package");
    return TSDaemon::GetInstance()->GetVfId();
#else
    TSD_INFO("use tsdclient to verify package");
    return 0U;
#endif
}

} // namespace tsd