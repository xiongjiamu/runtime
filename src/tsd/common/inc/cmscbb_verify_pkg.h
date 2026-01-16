/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef CMSCBB_VERIFY_PKG_H
#define CMSCBB_VERIFY_PKG_H

#include <unordered_map>
#include <unordered_set>
#include <string>
#include <memory>
#include "tsd/status.h"
#include "inc/log.h"
#include "cmscbb_cms_vrf.h"
#include "cmscbb_sdk.h"

namespace tsd {
    constexpr uint32_t SEIMAGEHEAD_MAGIC_NUMBER = 0x55aa55aa;
    constexpr uint32_t MIN_FILE_LEN = 4U;

    constexpr uint32_t RESERVED0_LEN = 20U;
    constexpr uint32_t USERDEFINEDDATA_LEN = 32U;
    constexpr uint32_t UCLHASH_LEN = 32U;
    constexpr uint32_t ROOTPUBKEYE_LEN = 512U;
    constexpr uint32_t ROOTPUBKEY_LEN = 512U;
    constexpr uint32_t CODEDERIVESALT_LEN = 32U;
    constexpr uint32_t CODEENCRYPTIV_LEN = 16U;
    constexpr uint32_t CODEENCRYPTTAG_LEN = 16U;
    constexpr uint32_t CODEENCRYPTADD_LEN = 16U;
    constexpr uint32_t RESERVED1_LEN = 88U;
    constexpr uint32_t RESERVED2_LEN = 20U;
    constexpr uint32_t HEADHASH_LEN = 32U;
    constexpr uint32_t AISDK_CMSFLAG_LEN = 16U;
    constexpr uint32_t AISDK_CODENVCNT_LEN = 8U;
    constexpr uint32_t AISDK_CODETAG_LEN = 16U;
    constexpr uint32_t ENCHASH_LEN = 32U;
    constexpr uint32_t CODE_TAG_LEN = 16U;
    constexpr uint32_t CMS_SECTION_NAME_LEN = 12U;
    constexpr uint32_t CMS_SECTION_DATA_LEN_LEN = 4U;
    constexpr uint32_t CMS_DATA_LEN = 16U * 1024U;
    constexpr uint32_t CMS_INI_LEN = 2U * 1024U;
    struct SeImageHead {
        uint32_t preamble;
        uint8_t  reserved0[RESERVED0_LEN];
        uint32_t headLen;
        uint32_t userLen;
        uint8_t  userDefineData[USERDEFINEDDATA_LEN];
        uint8_t  ucLHash[UCLHASH_LEN];
        uint32_t subkeyCertOffset;
        uint32_t subkeyCertLen;
        uint32_t rootHashAlo;
        uint32_t codeSignAlgo;
        uint32_t rootPubkeyLen;
        uint8_t  rootPubkey[ROOTPUBKEY_LEN];
        uint8_t  rootPubkeyE[ROOTPUBKEYE_LEN];
        uint32_t codeOffset;
        uint32_t uwLCodeLen;
        uint32_t signOffset;
        uint32_t signLen;
        uint32_t codeEncryptFlag;
        uint32_t codeEncryptAlgo;
        uint8_t  codeDeriveSalt[CODEDERIVESALT_LEN];
        uint32_t kmIretationCnt;
        uint8_t  codeEncryptIv[CODEENCRYPTIV_LEN];
        uint8_t  codeEncryptTag[CODEENCRYPTTAG_LEN];
        uint8_t  codeEncryptAdd[CODEENCRYPTADD_LEN];
        uint8_t  reserved1[RESERVED1_LEN];
        uint32_t h2cEnable;
        uint32_t h2cCertLen;
        uint32_t h2cCertOffset;
        uint32_t rootPubkeyInfo;
        uint8_t  reserved2[RESERVED2_LEN];
        uint32_t headMagic;
        uint8_t  headHash[HEADHASH_LEN];
        uint8_t  aisdkCmsFlag[AISDK_CMSFLAG_LEN];
        uint8_t  aisdkCodeNVCNT[AISDK_CODENVCNT_LEN];
        uint8_t  aisdkCodeTag[AISDK_CODETAG_LEN];
        uint8_t  encHash[ENCHASH_LEN];
        uint32_t certType;
    };
    struct CmsTagInfo {
        uint8_t domName[CMS_SECTION_NAME_LEN];
        uint32_t dataLen;
    };
    struct CmsData {
        CmsTagInfo tagInfo;
        uint8_t   data[CMS_DATA_LEN - CMS_SECTION_NAME_LEN - CMS_SECTION_DATA_LEN_LEN];
    };

    struct IniData {
        CmsTagInfo tagInfo;
        uint8_t   data[CMS_INI_LEN - CMS_SECTION_NAME_LEN - CMS_SECTION_DATA_LEN_LEN];
    };

    struct CrlData {
        CmsTagInfo tagInfo;
        uint8_t   data[0];
    };
    struct CmsInfoData {
        CmsData dataCms;
        IniData dataIni;
        CrlData dataCrl;
    };

    enum class VerifyFlag {
        VERIFY_FLAG_CLOSE                 = 0,
        VERIFY_FLAG_ONLY_HW               = 1,
        VERIFY_FLAG_ONLY_USER             = 2,
        VERIFY_FLAG_BOTH_HW_USER          = 3,
        VERIFY_FLAG_ONLY_COMMUNITY        = 4,
        VERIFY_FLAG_BOTH_HW_COMMUNITY     = 5,
        VERIFY_FLAG_BOTH_USER_COMMUNITY   = 6,
        VERIFY_FLAG_ALL_HW_USER_COMMUNITY = 7,
    };

    enum class CertType : uint32_t {
        CERTTYPE_COMMUNITY = 1,
        CERTTYPE_USER = 2,
        CERTTYPE_HW = 0xFFFFFFFF,
    };

    class CmsCbbVerifyPkg {
    public:
        static CmsCbbVerifyPkg* GetInstance();
        /**
        * @ingroup tsd
        * @brief 此接口后续日落
        * @param [in] fileName : 验签文件路径，是绝对路径
        * @param [out] uint32_t : 成功是0，不成功返回对应的错误码
        */
        TSD_StatusT VerifyAicpuPkgByCms(const uint32_t deviceId, const std::string &srcPath,
            const bool isMix = true);

        /**
        * @ingroup tsd
        * @brief tsd对外提供的验签接口,VerifyAicpuPkgByCms 已经日落，兼容周期之后删除
        * @param [in] deviceId : 验签所在的device，主要用户获取证书和flag
        * @param [in] fileName : 验签文件路径，是绝对路径
        * @param [out] uint32_t : 成功是0，不成功返回对应的错误码
        */
        TSD_StatusT VerifyPkgByCmsEnhance(const uint32_t deviceId, const std::string &srcPath, const bool isMix);
    private:
        CmsCbbVerifyPkg();

        ~CmsCbbVerifyPkg() = default;

        void Initialize();

        TSD_StatusT GetCmsInfoOffSetFromPkg(const std::string &srcPath, uint32_t &codeLen,
                                            uint32_t &cmsOffSet, uint64_t &fileTotalLen, bool &isCmsFlag);

        TSD_StatusT VerifyCmsDataInfoFromPkg(const uint32_t deviceId, const std::string &srcPath, uint32_t &codeLen,
                                             const uint32_t cmsOffSet, const uint64_t totalLen) const;

        TSD_StatusT ReWriteAicpuPackage(const uint8_t * const buf, const uint32_t len,
                                        const std::string &srcPath) const;

        TSD_StatusT GetCmsDataInfoFromPkg(const std::string &srcPath, const uint32_t cmsOffSet, CmsInfoData *cmsInfo,
                                          const uint64_t cmsLen) const;

        TSD_StatusT CheckAndStoreCertType(const uint32_t &certType);

        TSD_StatusT GetPkgCodeLenAndCertType(const std::string &srcPath, uint32_t &mixCodeLen, uint64_t &totalLen, uint32_t &certType) const;

        TSD_StatusT StartVerifyPkgByCms(CmsInfoData *cmsInfo, const std::string &certPath) const;

        TSD_StatusT ProcessSendStepVerify(const std::string &srcPath, const uint32_t codeLen,
                                          CmsInfoData *cmsInfo, const bool calHash) const;

        std::unique_ptr<CVB_BYTE []> BuildAndCreateCert(CMSCBB_VRF_CTX &vrfCtx, const std::string &certPath) const;

        TSD_StatusT VerifyIniData(uint8_t *srcFile, CmsInfoData *cmsInfo, const uint32_t bufferLen,
            const bool calHash) const;

        TSD_StatusT CalSrcFileHashCode(uint8_t *srcFile, uint32_t bufferLen, uint8_t *hashRes) const;

        TSD_StatusT TransStringHashCode2Hex(const char_t *str, const uint32_t strLen, uint8_t *hex,
                                            const uint32_t hexLen) const;
        TSD_StatusT CheckCmsDataLenValid(const CmsInfoData *cmsInfo, const uint64_t cmsdataLen) const;
        
        void SetVerifyFlag(const uint32_t deviceId);

        VerifyFlag GetCurVerifyFlag() const
        {
            return verifyFlag_;
        }

        CertType GetCurCertType() const
        {
            return certType_;
        }

        VerifyFlag ParseVerifyFlagFromCfgFile(const uint32_t deviceId) const;

        std::string GetVerifyFlagFilePath(const uint32_t deviceId) const;

        std::string GetHwCertCfgFilePath(const uint32_t deviceId) const;

        std::string GetUserCertCfgFilePath(const uint32_t deviceId) const;

        std::string GetCommunityCertCfgFilePath(const uint32_t deviceId) const;

        std::unique_ptr<CVB_BYTE []> BuildAndCreateCertByCfg(CMSCBB_VRF_CTX &vrfCtx, const std::string &certPath) const;

        TSD_StatusT VerifyPkgByCmsDeepCheck(const uint32_t deviceId, CmsInfoData *cmsInfo,
            const uint64_t totalLen) const;
        
        TSD_StatusT VerifyPkgByConfigCmsCheck(const uint32_t deviceId, CmsInfoData *cmsInfo,
                                              const uint64_t totalLen, const CertType certType) const;

        std::unique_ptr<CVB_BYTE []> BuildAndCreateCertBuiltIn(CMSCBB_VRF_CTX &vrfCtx) const;
   
        VerifyFlag verifyFlag_;

        CertType certType_;

        std::unordered_map<CertType, std::unordered_set<VerifyFlag>> certTypeToVerifyFlagsMap_;

        std::unordered_set<CertType> supportedCertTypeSet_;
    };
}
#endif // CMSCBB_VERIFY_PKG_H
