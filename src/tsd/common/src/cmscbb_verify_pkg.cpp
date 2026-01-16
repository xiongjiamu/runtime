/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <securec.h>
#include <fstream>
#include "inc/tsd_util.h"
#include "inc/internal_api.h"
#include "inc/cmscbb_verify_pkg.h"

namespace tsd {
    namespace {
        constexpr uint32_t CMS_HEAD_FIX_PACKET_LEN = (4U + 4U) * 1024U;
        constexpr uint32_t CMS_IMG_DESC_LEN = 256U;
        constexpr uint32_t ALIGN_PADDING_SIZE = 32U;
        constexpr uint32_t CMS_ALIGN_PADDING_SIZE = 16U;
        const std::string CMS_INI_TAG = "ascend_aicpu";
        // hash长度是256 但是以16进制表示
        constexpr uint32_t CMS_INI_HASH_LEN_WITH_HEX = 64U;
        // 每一行ini数据有两个标点符号
        constexpr uint32_t CMS_INI_HASH_LEN_WITH_BYTE = 32U;
        constexpr uint32_t STR_LEN_NUM = 2U;
        constexpr uint32_t STR_2_HEX_MOVE_BIT = 4U;
        // 根证书第二部分，用宏定义
#define ROOT_CERT_PART2 { \
        0x1A, 0xDA, 0x0A, 0x7A, 0xE6, 0xAC, 0x93, 0x2B, 0x8C, 0x2B, 0x0F, 0xFC, 0x6C, 0x4B, 0xB7, 0x3A, \
        0x36, 0xD0, 0x0F, 0xBE, 0x5F, 0x12, 0x5F, 0xF1, 0xFB, 0xEB, 0x25, 0x7B, 0xFD, 0x71, 0x6D, 0xAA, \
        0x69, 0x9F, 0x46, 0x3D, 0xD8, 0xC8, 0x68, 0xF6, 0x0D, 0xCB, 0x56, 0x67, 0xCA, 0x94, 0x55, 0x3B, \
        0x31, 0x1D, 0x0C, 0x55, 0x31, 0x69, 0x1E, 0x17, 0x37, 0xFB, 0x1B, 0x86, 0xAE, 0xEA, 0x3A, 0xA7, \
        0x50, 0x2A, 0xD9, 0xC7, 0x0C, 0x24, 0xAD, 0xB3, 0xCC, 0xDC, 0x7E, 0x8B, 0x03, 0x75, 0x5D, 0xAC, \
        0x5D, 0x68, 0x58, 0xDD, 0x21, 0x8E }

        static uint8_t g_rootCert0[] = {
            0x30, 0x82, 0x06, 0x42, 0x30, 0x82, 0x03, 0xF6, 0xA0, 0x03, 0x02, 0x01, 0x02, 0x02, 0x03, 0x3C,
            0x3A, 0xDB, 0x30, 0x41, 0x06, 0x09, 0x2A, 0x86, 0x48, 0x86, 0xF7, 0x0D, 0x01, 0x01, 0x0A, 0x30,
            0x34, 0xA0, 0x0F, 0x30, 0x0D, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x01,
            0x05, 0x00, 0xA1, 0x1C, 0x30, 0x1A, 0x06, 0x09, 0x2A, 0x86, 0x48, 0x86, 0xF7, 0x0D, 0x01, 0x01,
            0x08, 0x30, 0x0D, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x01, 0x05, 0x00,
            0xA2, 0x03, 0x02, 0x01, 0x20, 0x30, 0x7C, 0x31, 0x0B, 0x30, 0x09, 0x06, 0x03, 0x55, 0x04, 0x06,
            0x13, 0x02, 0x43, 0x4E, 0x31, 0x1C, 0x30, 0x1A, 0x06, 0x03, 0x55, 0x04, 0x0A, 0x13, 0x13, 0x48,
            0x75, 0x61, 0x77, 0x65, 0x69, 0x20, 0x54, 0x65, 0x63, 0x68, 0x6E, 0x6F, 0x6C, 0x6F, 0x67, 0x69,
            0x65, 0x73, 0x31, 0x27, 0x30, 0x25, 0x06, 0x03, 0x55, 0x04, 0x0B, 0x13, 0x1E, 0x48, 0x75, 0x61,
            0x77, 0x65, 0x69, 0x20, 0x43, 0x65, 0x72, 0x74, 0x69, 0x66, 0x69, 0x63, 0x61, 0x74, 0x69, 0x6F,
            0x6E, 0x20, 0x41, 0x75, 0x74, 0x68, 0x6F, 0x72, 0x69, 0x74, 0x79, 0x31, 0x26, 0x30, 0x24, 0x06,
            0x03, 0x55, 0x04, 0x03, 0x13, 0x1D, 0x48, 0x75, 0x61, 0x77, 0x65, 0x69, 0x20, 0x49, 0x6E, 0x74,
            0x65, 0x67, 0x72, 0x69, 0x74, 0x79, 0x20, 0x52, 0x6F, 0x6F, 0x74, 0x20, 0x43, 0x41, 0x20, 0x2D,
            0x20, 0x47, 0x32, 0x30, 0x20, 0x17, 0x0D, 0x32, 0x31, 0x30, 0x32, 0x30, 0x37, 0x30, 0x39, 0x33,
            0x36, 0x34, 0x36, 0x5A, 0x18, 0x0F, 0x32, 0x30, 0x35, 0x31, 0x30, 0x35, 0x30, 0x37, 0x30, 0x39,
            0x33, 0x36, 0x34, 0x36, 0x5A, 0x30, 0x7C, 0x31, 0x0B, 0x30, 0x09, 0x06, 0x03, 0x55, 0x04, 0x06,
            0x13, 0x02, 0x43, 0x4E, 0x31, 0x1C, 0x30, 0x1A, 0x06, 0x03, 0x55, 0x04, 0x0A, 0x13, 0x13, 0x48,
            0x75, 0x61, 0x77, 0x65, 0x69, 0x20, 0x54, 0x65, 0x63, 0x68, 0x6E, 0x6F, 0x6C, 0x6F, 0x67, 0x69,
            0x65, 0x73, 0x31, 0x27, 0x30, 0x25, 0x06, 0x03, 0x55, 0x04, 0x0B, 0x13, 0x1E, 0x48, 0x75, 0x61,
            0x77, 0x65, 0x69, 0x20, 0x43, 0x65, 0x72, 0x74, 0x69, 0x66, 0x69, 0x63, 0x61, 0x74, 0x69, 0x6F,
            0x6E, 0x20, 0x41, 0x75, 0x74, 0x68, 0x6F, 0x72, 0x69, 0x74, 0x79, 0x31, 0x26, 0x30, 0x24, 0x06,
            0x03, 0x55, 0x04, 0x03, 0x13, 0x1D, 0x48, 0x75, 0x61, 0x77, 0x65, 0x69, 0x20, 0x49, 0x6E, 0x74,
            0x65, 0x67, 0x72, 0x69, 0x74, 0x79, 0x20, 0x52, 0x6F, 0x6F, 0x74, 0x20, 0x43, 0x41, 0x20, 0x2D,
            0x20, 0x47, 0x32, 0x30, 0x82, 0x02, 0x22, 0x30, 0x0D, 0x06, 0x09, 0x2A, 0x86, 0x48, 0x86, 0xF7,
            0x0D, 0x01, 0x01, 0x01, 0x05, 0x00, 0x03, 0x82, 0x02, 0x0F, 0x00, 0x30, 0x82, 0x02, 0x0A, 0x02,
            0x82, 0x02, 0x01, 0x00, 0xDD, 0x89, 0x4F, 0x23, 0xFC, 0x75, 0x2D, 0xA6, 0x24, 0x8B, 0x8E, 0xC9,
            0xAB, 0xD6, 0xDD, 0x4F, 0xFE, 0x70, 0x43, 0x4D, 0xBC, 0x6E, 0xBA, 0x7D, 0x0E, 0x55, 0xC8, 0x9A,
            0x43, 0xA3, 0x9C, 0xF8, 0x4E, 0xB2, 0xD5, 0x85, 0xC2, 0x52, 0x61, 0x67, 0xFA, 0x9D, 0x56, 0xC0,
            0xA1, 0x09, 0x41, 0xEB, 0x64, 0x29, 0xB0, 0x96, 0x95, 0xC6, 0x5C, 0x87, 0xC2, 0x36, 0x1B, 0xF7,
            0xFC, 0xE8, 0x9F, 0xD9, 0xE2, 0x6E, 0x19, 0xC1, 0x92, 0x52, 0x57, 0x4E, 0x01, 0xFE, 0xE2, 0x90,
            0x18, 0x0C, 0xB7, 0xE4, 0x55, 0xB9, 0x6C, 0xD0, 0x6D, 0xBD, 0x81, 0xF7, 0xC4, 0xDE, 0x27, 0x7B,
            0x4A, 0x06, 0x5B, 0xAA, 0x96, 0x92, 0x02, 0x50, 0xB0, 0x31, 0xC6, 0xEA, 0x21, 0x59, 0xA9, 0x10,
            0x4A, 0x2F, 0x1D, 0x4E, 0xEF, 0x23, 0xA1, 0xC2, 0xF1, 0x1D, 0x1B, 0x98, 0xDF, 0x27, 0x08, 0x36,
            0xE8, 0xD2, 0xB9, 0x69, 0xDE, 0xF9, 0xBC, 0xCE, 0x8B, 0x1C, 0x0E, 0xAD, 0x10, 0xF1, 0xBD, 0xB6,
            0xD3, 0x21, 0x72, 0x68, 0xFD, 0x56, 0x0C, 0xD4, 0x74, 0x01, 0x4E, 0x1C, 0xEB, 0x75, 0x22, 0x50,
            0x24, 0x67, 0xEA, 0x1D, 0x16, 0x7E, 0x8F, 0xAE, 0xD7, 0xB8, 0x8B, 0xF3, 0x34, 0x6D, 0x86, 0x60,
            0x0F, 0xF2, 0xD2, 0x86, 0x58, 0x2D, 0x06, 0x9F, 0xA2, 0x0E, 0xB5, 0x83, 0xFB, 0x31, 0xDF, 0x71,
            0x60, 0x03, 0x10, 0x61, 0x2C, 0x13, 0x3C, 0x72, 0x5F, 0xB0, 0x89, 0xBE, 0x22, 0x41, 0x4E, 0x7A,
            0x14, 0xC0, 0xA3, 0x34, 0xFC, 0x24, 0x06, 0x2F, 0x36, 0x94, 0x4D, 0xC1, 0x8A, 0x7E, 0x65, 0x51,
            0xAA, 0xF9, 0x71, 0x0A, 0xE4, 0x86, 0x45, 0x8B, 0x19, 0x5A, 0x53, 0xB2, 0xA0, 0x6A, 0x26, 0x89,
            0x2C, 0xE6, 0x1F, 0x10, 0x8C, 0x2B, 0x3B, 0x21, 0xAC, 0x75, 0xBE, 0x45, 0x33, 0xBA, 0x62, 0x27,
            0x45, 0xBD, 0xBB, 0x7F, 0x78, 0xA3, 0x34, 0x4D, 0x19, 0x77, 0xB1, 0x79, 0xBA, 0x4B, 0x5F, 0x82,
            0xF8, 0x54, 0x58, 0xDB, 0x97, 0xAC, 0xE2, 0x5A, 0xD7, 0x06, 0x6D, 0x7F, 0xED, 0x52, 0x1C, 0x63,
            0x2F, 0x02, 0x02, 0x60, 0x40, 0xCD, 0x8B, 0x1C, 0x16, 0x46, 0x89, 0xA8, 0x38, 0x8E, 0xA9, 0x9D,
            0xB0, 0x1F, 0x79, 0xC3, 0x9A, 0x89, 0xD9, 0x78, 0xB8, 0x0B, 0xD2, 0x07, 0xE1, 0x48, 0xDE, 0x57,
            0xA1, 0xFB, 0x0E, 0x6B, 0x7F, 0x8A, 0xD0, 0x5C, 0x0B, 0x18, 0xC4, 0xAC, 0xF1, 0x2E, 0xB3, 0x9D,
            0x2C, 0x85, 0x76, 0x68, 0x2C, 0x74, 0x0B, 0xB9, 0xDC, 0x4C, 0xD0, 0x43, 0xF0, 0x83, 0xA2, 0x5C,
            0x83, 0x2B, 0x36, 0xB7, 0xF2, 0xCA, 0x91, 0x33, 0x16, 0xB6, 0x15, 0x2B, 0xC8, 0xAD, 0xB8, 0xE2,
            0x97, 0x2A, 0x6E, 0x52, 0x0E, 0x90, 0x1F, 0x8A, 0x7C, 0x5D, 0x97, 0x4B, 0x69, 0xCF, 0xC3, 0xEB,
            0x7B, 0x3A, 0xF6, 0xB5, 0x5B, 0x0E, 0x07, 0x2D, 0xF5, 0x8B, 0x77, 0xF5, 0xEE, 0xCF, 0x0B, 0x1E,
            0x75, 0x5C, 0xB9, 0x10, 0x65, 0xEB, 0xF3, 0x5B, 0x4C, 0x1A, 0x72, 0xEC, 0xA5, 0xBF, 0x3C, 0x96,
            0x4C, 0x21, 0xEA, 0xBC, 0xD1, 0xE8, 0xDF, 0x35, 0x4B, 0xBD, 0xF8, 0x6D, 0x7C, 0x1E, 0xF4, 0x2E,
            0x48, 0x53, 0x4E, 0x76, 0x48, 0x70, 0x91, 0x52, 0x8B, 0xF4, 0x33, 0xEB, 0x60, 0x5F, 0x43, 0x00,
            0x6B, 0x88, 0xC2, 0xC4, 0xB4, 0xD6, 0x85, 0x0F, 0x25, 0x40, 0xD7, 0xF6, 0x72, 0x24, 0xB3, 0xDA,
            0x3B, 0x43, 0x6F, 0x43, 0xB4, 0xF6, 0xB6, 0x49, 0x1F, 0xB2, 0x8A, 0x52, 0x8C, 0x6A, 0xBC, 0x53,
            0xD6, 0xDC, 0x8A, 0xB2, 0xCB, 0xC8, 0x82, 0x53, 0xDC, 0xF5, 0xB9, 0x8F, 0xEC, 0xEB, 0xF7, 0xA7,
            0x0E, 0xE2, 0x79, 0xCE, 0xE9, 0x32, 0xB6, 0x7A, 0xC5, 0xE7, 0x04, 0x2E, 0xA6, 0xFE, 0xDA, 0xAB,
            0x36, 0x12, 0xA7, 0x43, 0x02, 0x03, 0x01, 0x00, 0x01, 0xA3, 0x63, 0x30, 0x61, 0x30, 0x0E, 0x06,
            0x03, 0x55, 0x1D, 0x0F, 0x01, 0x01, 0xFF, 0x04, 0x04, 0x03, 0x02, 0x01, 0x06, 0x30, 0x0F, 0x06,
            0x03, 0x55, 0x1D, 0x13, 0x01, 0x01, 0xFF, 0x04, 0x05, 0x30, 0x03, 0x01, 0x01, 0xFF, 0x30, 0x1D,
            0x06, 0x03, 0x55, 0x1D, 0x0E, 0x04, 0x16, 0x04, 0x14, 0x0E, 0x39, 0x01, 0x7D, 0x26, 0xCB, 0x02,
            0x6A, 0xE0, 0xCA, 0x34, 0x65, 0x50, 0x20, 0xA1, 0x44, 0x6C, 0xEC, 0x7F, 0x9E, 0x30, 0x1F, 0x06,
            0x03, 0x55, 0x1D, 0x23, 0x04, 0x18, 0x30, 0x16, 0x80, 0x14, 0x0E, 0x39, 0x01, 0x7D, 0x26, 0xCB,
            0x02, 0x6A, 0xE0, 0xCA, 0x34, 0x65, 0x50, 0x20, 0xA1, 0x44, 0x6C, 0xEC, 0x7F, 0x9E, 0x30, 0x41,
            0x06, 0x09, 0x2A, 0x86, 0x48, 0x86, 0xF7, 0x0D, 0x01, 0x01, 0x0A, 0x30, 0x34, 0xA0, 0x0F, 0x30,
            0x0D, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x01, 0x05, 0x00, 0xA1, 0x1C,
            0x30, 0x1A, 0x06, 0x09, 0x2A, 0x86, 0x48, 0x86, 0xF7, 0x0D, 0x01, 0x01, 0x08, 0x30, 0x0D, 0x06,
            0x09, 0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x01, 0x05, 0x00, 0xA2, 0x03, 0x02, 0x01,
            0x20, 0x03, 0x82, 0x02, 0x01, 0x00, 0x61, 0x9D, 0xA9, 0xE9, 0x54, 0xEC, 0xF4, 0x7B, 0x17, 0x45,
            0x7D, 0x2C, 0xAF, 0xF1, 0x5C, 0x41, 0x64, 0xA2, 0xF4, 0x5C, 0x86, 0x03, 0xB9, 0xEE, 0x67, 0x99,
            0xEA, 0x34, 0x08, 0x9D, 0xBB, 0xEF, 0x44, 0xE3, 0xE8, 0xD6, 0x5A, 0xC0, 0xE2, 0x4F, 0x90, 0xE0,
            0x25, 0xBB, 0x34, 0x80, 0x26, 0x91, 0x8A, 0x65, 0xD6, 0x60, 0x4D, 0xF6, 0x5D, 0x8C, 0xA8, 0x11,
            0x52, 0x61, 0x80, 0xCC, 0xBD, 0x08, 0x05, 0xD3, 0x9F, 0xDA, 0x56, 0xE6, 0x47, 0x2C, 0xF8, 0x42,
            0x6D, 0x5E, 0xEA, 0x74, 0xEA, 0x07, 0xA4, 0xEF, 0xBD, 0xEC, 0x9E, 0x92, 0xC9, 0xF1, 0x7F, 0x10,
            0xC0, 0x42, 0xAD, 0x2D, 0xDB, 0x36, 0xC8, 0xBF, 0x8D, 0x4E, 0x4B, 0x74, 0x4E, 0x6D, 0xFE, 0x42,
            0x4F, 0x9E, 0x93, 0x29, 0x1E, 0xE6, 0xA7, 0xBB, 0x7A, 0x41, 0x1F, 0x37, 0x12, 0xBF, 0x33, 0x68,
            0xAF, 0x16, 0x6D, 0xE8, 0x45, 0x33, 0x1D, 0x29, 0xB9, 0x14, 0xED, 0xFA, 0x44, 0x93, 0xED, 0xBD,
            0xF6, 0x37, 0x3A, 0x76, 0x8C, 0x8E, 0xE3, 0xC6, 0x5B, 0xA0, 0x8B, 0xBF, 0xBF, 0xA0, 0x9A, 0x11,
            0x77, 0x06, 0x1D, 0xEC, 0xD2, 0x93, 0x76, 0x4A, 0x63, 0x2D, 0x20, 0x73, 0xDD, 0xD7, 0xE2, 0x82,
            0xDD, 0x86, 0xA7, 0xC5, 0x39, 0x05, 0x35, 0xF1, 0x02, 0xF3, 0xBA, 0x86, 0xC5, 0x64, 0x6F, 0x83,
            0x87, 0x6C, 0x9E, 0x67, 0xFA, 0x1E, 0x5A, 0xBD, 0x8F, 0x2A, 0xFC, 0x7C, 0xF3, 0x77, 0x6C, 0x5C,
            0xED, 0xB2, 0x45, 0x1D, 0x5C, 0xB9, 0xA4, 0xBE, 0x27, 0x87, 0xFB, 0xCC, 0xD7, 0x3F, 0x3F, 0x31,
            0x16, 0x54, 0xA7, 0x11, 0x8B, 0x28, 0xEA, 0x33, 0x35, 0xAA, 0xD8, 0x11, 0x25, 0x52, 0xCC, 0x86,
            0x5C, 0xF6, 0x8B, 0xC0, 0xD3, 0xC5, 0x8A, 0x99, 0xA4, 0xAA, 0x5E, 0x40, 0xA0, 0x37, 0x01, 0x2F,
            0xEC, 0xAF, 0xDC, 0x0C, 0x29, 0xCA, 0x02, 0x9E, 0xF7, 0x6A, 0x49, 0xD4, 0x00, 0x62, 0x60, 0xEB,
            0x30, 0x0D, 0xDC, 0x16, 0x62, 0x91, 0x22, 0xD8, 0x33, 0xE5, 0x7E, 0x4E, 0x67, 0x38, 0x15, 0x1F,
            0xD4, 0x40, 0x6F, 0xFE, 0x19, 0x29, 0x1D, 0xBE, 0x0D, 0x24, 0x9B, 0x12, 0xAD, 0xDE, 0x2C, 0xF0,
            0xA1, 0x57, 0x2D, 0x8F, 0xF2, 0x5E, 0xDF, 0x9D, 0x15, 0x40, 0xB3, 0xA0, 0x62, 0x49, 0x8E, 0x4D,
            0x05, 0xDD, 0x04, 0x2B, 0x4C, 0xA3, 0xC4, 0xF9, 0xAB, 0xF6, 0x56, 0xAB, 0xC9, 0x9C, 0xB7, 0x50,
            0xED, 0x4B, 0x82, 0x9A, 0x2F, 0x18, 0x0B, 0x41, 0x03, 0x76, 0xD7, 0x84, 0x12, 0xE4, 0xCA, 0x98,
            0xEB, 0xC9, 0x85, 0xCA, 0xE5, 0x37, 0x78, 0xA3, 0x7B, 0xB0, 0x3E, 0xC1, 0x53, 0x38, 0x46, 0xEA,
            0xDF, 0xA9, 0x85, 0x58, 0x45, 0x27, 0xA9, 0xAC, 0x94, 0xF3, 0xA9, 0x6B, 0x13, 0x92, 0x69, 0x41,
            0x70, 0x05, 0x75, 0xB5, 0x9D, 0x9E, 0x1A, 0x7E, 0x82, 0xAB, 0x93, 0xB1, 0x05, 0x5D, 0x54, 0x35,
            0xC6, 0xBD, 0xFB, 0x16, 0xC7, 0x3E, 0x6B, 0x63, 0xFB, 0x0C, 0x5F, 0x46, 0x0F, 0x89, 0x62, 0xCB,
            0x32, 0xDC, 0xFB, 0x4C, 0x4E, 0x25, 0x94, 0x55, 0xAC, 0xCE, 0xDF, 0x34, 0xF6, 0xDD, 0x20, 0x3D,
        };
        constexpr const char *VERIFY_FLAG = "verify_flag=";
    }
    CmsCbbVerifyPkg::CmsCbbVerifyPkg() : verifyFlag_(VerifyFlag::VERIFY_FLAG_ONLY_HW), certType_(CertType::CERTTYPE_HW)
    {
        Initialize();
    }

    CmsCbbVerifyPkg* CmsCbbVerifyPkg::GetInstance()
    {
        static CmsCbbVerifyPkg instance;
        return &instance;
    }

    void CmsCbbVerifyPkg::Initialize()
    {
        certTypeToVerifyFlagsMap_ = {
            {CertType::CERTTYPE_HW,
                {VerifyFlag::VERIFY_FLAG_ONLY_HW, VerifyFlag::VERIFY_FLAG_BOTH_HW_USER,
                 VerifyFlag::VERIFY_FLAG_BOTH_HW_COMMUNITY, VerifyFlag::VERIFY_FLAG_ALL_HW_USER_COMMUNITY}},
            {CertType::CERTTYPE_USER, 
                {VerifyFlag::VERIFY_FLAG_ONLY_USER, VerifyFlag::VERIFY_FLAG_BOTH_HW_USER,
                 VerifyFlag::VERIFY_FLAG_BOTH_USER_COMMUNITY, VerifyFlag::VERIFY_FLAG_ALL_HW_USER_COMMUNITY}},
            {CertType::CERTTYPE_COMMUNITY, 
                {VerifyFlag::VERIFY_FLAG_ONLY_COMMUNITY, VerifyFlag::VERIFY_FLAG_BOTH_HW_COMMUNITY,
                 VerifyFlag::VERIFY_FLAG_BOTH_USER_COMMUNITY, VerifyFlag::VERIFY_FLAG_ALL_HW_USER_COMMUNITY}},
        };

        supportedCertTypeSet_ = {CertType::CERTTYPE_HW, CertType::CERTTYPE_USER, CertType::CERTTYPE_COMMUNITY};
    }

    TSD_StatusT CmsCbbVerifyPkg::VerifyAicpuPkgByCms(const uint32_t deviceId, const std::string &srcPath,
        const bool isMix)
    {
        TSD_INFO("[CMSCBB_VERIFY] verify pkg[%s] by cms start", srcPath.c_str());
        uint32_t cmsOffSet = 0U;
        uint32_t codeLen = 0U;
        uint64_t totalLen = 0;
        bool isCmsFlag = false;
        TSD_StatusT ret = GetCmsInfoOffSetFromPkg(srcPath, codeLen, cmsOffSet, totalLen, isCmsFlag);
        if (ret == static_cast<uint32_t>(TSD_CMS_NO_HEAD)) {
            return TSD_OK;
        }
        if (ret != TSD_OK || ((!isMix) && (!isCmsFlag))) {
            TSD_ERROR("[CMSCBB_VERIFY] get cmsInfo offset failed");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        TSD_INFO("[CMSCBB_VERIFY] code len[%u], total len[%llu], fix len[%u]", codeLen, totalLen,
                 CMS_HEAD_FIX_PACKET_LEN + CMS_IMG_DESC_LEN + codeLen);
        if (!isCmsFlag) {
            TSD_INFO("[CMSCBB_VERIFY] verify pkg[%s] no cms just rewrite", srcPath.c_str());
            ret = ProcessSendStepVerify(srcPath, codeLen, nullptr, false);
            if (ret != TSD_OK) {
                TSD_ERROR("[CMSCBB_VERIFY] ProcessSendStepVerify failed");
                return static_cast<uint32_t>(TSD_START_FAIL);
            }
        } else {
            ret = VerifyCmsDataInfoFromPkg(deviceId, srcPath, codeLen, cmsOffSet, totalLen);
            if (ret != TSD_OK) {
                TSD_ERROR("[CMSCBB_VERIFY] VerifyCmsDataInfoFromPkg failed");
                return static_cast<uint32_t>(TSD_START_FAIL);
            }
        }
        TSD_INFO("[CMSCBB_VERIFY] verify pkg[%s] by cms end", srcPath.c_str());
        return TSD_OK;
    }

    TSD_StatusT CmsCbbVerifyPkg::CheckAndStoreCertType(const uint32_t &certType)
    {
        CertType certTypeEnum = static_cast<CertType>(certType);
        if (supportedCertTypeSet_.find(certTypeEnum) != supportedCertTypeSet_.end()) {
            certType_ = certTypeEnum;
            return TSD_OK;
        }
        TSD_ERROR("[CMSCBB_VERIFY] certType [%u] is not in the supported List.", certType);
        return static_cast<uint32_t>(TSD_START_FAIL);
    }

    TSD_StatusT CmsCbbVerifyPkg::GetCmsInfoOffSetFromPkg(const std::string &srcPath, uint32_t &codeLen,
                                                         uint32_t &cmsOffSet, uint64_t &fileTotalLen,
                                                         bool &isCmsFlag)
    {
        TSD_INFO("[CMSCBB_VERIFY] GetCmsInfoOffSetFromPkg start");
        uint32_t mixCodeLen = 0;
        uint32_t certType = 0;
        const TSD_StatusT res = GetPkgCodeLenAndCertType(srcPath, mixCodeLen, fileTotalLen, certType);
        if (res == static_cast<uint32_t>(TSD_CMS_NO_HEAD)) {
            return static_cast<uint32_t>(TSD_CMS_NO_HEAD);
        }
        if (res != TSD_OK) {
            TSD_ERROR("[CMSCBB_VERIFY] get GetPkgCodeLen and CertType failed");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        if (CheckAndStoreCertType(certType) != TSD_OK) {
            TSD_ERROR("[CMSCBB_VERIFY] unknown certType [%u]", certType);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        if (mixCodeLen <= CMS_IMG_DESC_LEN) {
            TSD_ERROR("[CMSCBB_VERIFY] mix code len[%u] error", mixCodeLen);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        codeLen = mixCodeLen - CMS_IMG_DESC_LEN;
        if (fileTotalLen == static_cast<uint64_t>(CMS_HEAD_FIX_PACKET_LEN + mixCodeLen)) {
            TSD_INFO("[CMSCBB_VERIFY] verify pkg[%s],mixCodeLen[%u],fileTotalLen[%llu] no need cms",
                     srcPath.c_str(), mixCodeLen, fileTotalLen);
            isCmsFlag = false;
            return TSD_OK;
        }

        if (fileTotalLen < static_cast<uint64_t>(CMS_HEAD_FIX_PACKET_LEN + mixCodeLen)) {
            TSD_ERROR("[CMSCBB_VERIFY] cms pkg len[%llu] error", fileTotalLen);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }

        const uint32_t padding = ALIGN_PADDING_SIZE - (mixCodeLen % CMS_ALIGN_PADDING_SIZE);
        cmsOffSet = CMS_HEAD_FIX_PACKET_LEN + mixCodeLen + padding;
        isCmsFlag = true;
        TSD_INFO("[CMSCBB_VERIFY] cmsOffset[%u],fileTotalLen[%llu]", cmsOffSet, fileTotalLen);
        return TSD_OK;
    }

    TSD_StatusT CmsCbbVerifyPkg::GetPkgCodeLenAndCertType(const std::string &srcPath, uint32_t &mixCodeLen,
        uint64_t &totalLen, uint32_t &certType) const
    {
        TSD_INFO("[CMSCBB_VERIFY] GetPkgCodeLen start");
        FILE *fp = fopen(srcPath.c_str(), "r");
        if (fp == nullptr) {
            TSD_ERROR("[CMSCBB_VERIFY] fopen failed. path[%s]", srcPath.c_str());
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        const ScopeGuard closeFileGuard([&fp]() { (void)fclose(fp); });
        const int32_t ret = fseek(fp, 0, SEEK_END);
        if (ret != 0) {
            TSD_ERROR("[CMSCBB_VERIFY] fseek failed. path[%s]", srcPath.c_str());
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        const int64_t fileLen = ftell(fp);
        if (fileLen < static_cast<int64_t>(MIN_FILE_LEN)) {
            TSD_INFO("[CMSCBB_VERIFY] file length less than 4 bytes, skip cms verify. path[%s], len[%lld]",
                     srcPath.c_str(), fileLen);
            return static_cast<uint32_t>(TSD_CMS_NO_HEAD);
        }
        rewind(fp);
        uint32_t fileMagicNumber = 0U;
        const uint32_t freadMagicNumberBytes = fread(&fileMagicNumber, sizeof(fileMagicNumber), 1, fp);
        if (freadMagicNumberBytes != 1) {
            TSD_ERROR("[CMSCBB_VERIFY] fread file magic number failed. readn[%d]", freadMagicNumberBytes);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        TSD_INFO("[CMSCBB_VERIFY] file magic number is [%x]", fileMagicNumber);
        if ((fileMagicNumber != SEIMAGEHEAD_MAGIC_NUMBER) && (GetCurVerifyFlag() == VerifyFlag::VERIFY_FLAG_CLOSE)) {
            TSD_RUN_INFO("[CMSCBB_VERIFY] file magic number is [%x] and verifyFlag is [close], skip cms verify.",
                         fileMagicNumber);
            return static_cast<uint32_t>(TSD_CMS_NO_HEAD);
        }
        if (fileLen <= static_cast<int64_t>(CMS_IMG_DESC_LEN + CMS_HEAD_FIX_PACKET_LEN)) {
            TSD_ERROR("[CMSCBB_VERIFY] file length invalid. path[%s], len[%lld]", srcPath.c_str(), fileLen);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        totalLen = static_cast<uint64_t>(fileLen);
        rewind(fp);
        std::unique_ptr<SeImageHead> pktHeaderPtr(new (std::nothrow) SeImageHead());
        if (pktHeaderPtr == nullptr) {
            TSD_ERROR("[CMSCBB_VERIFY] new SeImageHead failed");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        SeImageHead * const pktHeader = pktHeaderPtr.get();
        if (pktHeader == nullptr) {
            TSD_ERROR("[CMSCBB_VERIFY] malloc failed");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }

        const uint32_t freadBytes = fread(pktHeader, sizeof(uint8_t), sizeof(SeImageHead), fp);
        if (freadBytes != sizeof(SeImageHead)) {
            TSD_ERROR("[CMSCBB_VERIFY] fread fileHead failed. readn[%d]", freadBytes);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        mixCodeLen = pktHeader->uwLCodeLen;
        TSD_INFO("[CMSCBB_VERIFY] GetPkgCodeLen end, mixCodeLen[%u]", mixCodeLen);
        certType = pktHeader->certType;
        TSD_INFO("[CMSCBB_VERIFY] GetCertType end, certType[%u]", certType);
        return TSD_OK;
    }

    TSD_StatusT CmsCbbVerifyPkg::VerifyCmsDataInfoFromPkg(const uint32_t deviceId, const std::string &srcPath,
                                                          uint32_t &codeLen, const uint32_t cmsOffSet,
                                                          const uint64_t totalLen) const
    {
        TSD_INFO("[CMSCBB_VERIFY] verify VerifyCmsDataInfoFromPkg start");
        if (totalLen < cmsOffSet) {
            TSD_ERROR("[CMSCBB_VERIFY] input error totalLen[%llu], offset[%u]", totalLen, cmsOffSet);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        const uint64_t cmsdataLen = totalLen - cmsOffSet;
        if (cmsdataLen < sizeof(CmsInfoData)) {
            TSD_ERROR("[CMSCBB_VERIFY] cmsdata len:%llu must bigger than minlen:%zu ", cmsdataLen, sizeof(CmsInfoData));
            return static_cast<uint32_t>(TSD_START_FAIL); 
        }
        std::unique_ptr<uint8_t []> cmsInfoPtr(new (std::nothrow) uint8_t[cmsdataLen]);
        if (cmsInfoPtr == nullptr) {
            TSD_ERROR("[CMSCBB_VERIFY] new CmsInfoData failed");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }

        CmsInfoData *cmsInfo = reinterpret_cast<CmsInfoData *>(cmsInfoPtr.get());
        if (cmsInfo == nullptr) {
            TSD_ERROR("[CMSCBB_VERIFY] cmsInfoPtr error");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        TSD_StatusT ret = GetCmsDataInfoFromPkg(srcPath, cmsOffSet, cmsInfo, cmsdataLen);
        if (ret != TSD_OK) {
            TSD_ERROR("[CMSCBB_VERIFY] new CmsInfoData failed");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }

        if (CheckCmsDataLenValid(cmsInfo, cmsdataLen) != TSD_OK) {
            TSD_ERROR("[CMSCBB_VERIFY] cmsdata inner len verify failed");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }

        ret = VerifyPkgByCmsDeepCheck(deviceId, cmsInfo, totalLen);
        if (ret != TSD_OK) {
            TSD_ERROR("[CMSCBB_VERIFY] VerifyPkgByCmsDeepCheck failed");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        ret = ProcessSendStepVerify(srcPath, codeLen, cmsInfo, true);
        if (ret != TSD_OK) {
            TSD_ERROR("[CMSCBB_VERIFY] ProcessSendStepVerify failed");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }

        TSD_INFO("[CMSCBB_VERIFY] verify VerifyCmsDataInfoFromPkg end");
        return TSD_OK;
    }

    TSD_StatusT CmsCbbVerifyPkg::TransStringHashCode2Hex(const char_t *str, const uint32_t strLen, uint8_t *hex,
                                                         const uint32_t hexLen) const
    {
        if ((str == nullptr) || (hex == nullptr)) {
            TSD_ERROR("[CMSCBB_VERIFY] param is null, invalid!");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }

        if (strLen == 0U) {
            TSD_ERROR("[CMSCBB_VERIFY] strLen is 0, invalid!");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }

        if (strLen % STR_LEN_NUM != 0U) {
            TSD_ERROR("[CMSCBB_VERIFY] hex len is odd, invalid!");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }

        if (hexLen < (strLen >> 1)) {
            TSD_ERROR("[CMSCBB_VERIFY] hex len is not large enough!");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }

        for (uint32_t i = 0; i < strLen; i += STR_LEN_NUM) {
            *(hex + i / STR_LEN_NUM) = (((uint8_t)TsdCh2Hex(*(str + i)) << STR_2_HEX_MOVE_BIT) & 0xF0) +
                                        (uint8_t)TsdCh2Hex(*(str + i + 1));
        }

        return TSD_OK;
    }

    TSD_StatusT CmsCbbVerifyPkg::CalSrcFileHashCode(uint8_t *srcFile, uint32_t bufferLen, uint8_t *hashRes) const
    {
        TSD_INFO("[CMSCBB_VERIFY] verify CalSrcFileHashCode start");
        CMSCBB_CRYPTO_MD_CTX hashCtx;
        auto ret = CmscbbMdCreateCtx(&hashCtx);
        if (ret != CVB_SUCCESS) {
            TSD_ERROR("[CMSCBB_VERIFY] creation img hash context failed! res[0x%x]", ret);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }

        ret = CmscbbMdInit(hashCtx, CMSCBB_HASH_SHA256);
        if (ret != CVB_SUCCESS) {
            CmscbbMdDestoryCtx(hashCtx);
            TSD_ERROR("[CMSCBB_VERIFY] Init hash code failed! res[0x%x]", ret);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        constexpr uint32_t hashResLen = CMS_INI_HASH_LEN_WITH_BYTE;
        ret = CmscbbMdUpdate(hashCtx, srcFile, bufferLen);
        uint32_t tmpLen = 0;
        if (ret != CVB_SUCCESS) {
            TSD_ERROR("[CMSCBB_VERIFY] verify large file failed. ret[0x%x]", ret);
            ret = CmscbbMdFinal(hashCtx, hashRes, (CVB_UINT32 *)(&tmpLen), (const CVB_UINT32 *)(&hashResLen));
            if (ret != CVB_SUCCESS) {
                TSD_ERROR("[CMSCBB_VERIFY] get image hash failed. ret[0x%x].", ret);
            }
            TSD_INFO("[CMSCBB_VERIFY] hash [%s]. ret[0x%x].", hashRes, ret);
            CmscbbMdDestoryCtx(hashCtx);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }

        ret = CmscbbMdFinal(hashCtx, hashRes, (CVB_UINT32 *)(&tmpLen), (const CVB_UINT32 *)(&hashResLen));
        if (ret != CVB_SUCCESS) {
            CmscbbMdDestoryCtx(hashCtx);
            TSD_ERROR("[CMSCBB_VERIFY] get image hash failed. ret[0x%x].", ret);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        CmscbbMdDestoryCtx(hashCtx);
        TSD_INFO("[CMSCBB_VERIFY] hash [%x]. ret[0x%x].", hashRes, ret);
        return TSD_OK;
    }

    TSD_StatusT CmsCbbVerifyPkg::VerifyIniData(uint8_t *srcFile, CmsInfoData *cmsInfo, const uint32_t bufferLen,
                                               const bool calHash) const
    {
        TSD_INFO("[CMSCBB_VERIFY] verify VerifyIniData start");
        if (!calHash) {
            TSD_INFO("[CMSCBB_VERIFY] no need to cal ini hash");
            return TSD_OK;
        }
        if (bufferLen < (CODE_TAG_LEN + CMS_INI_HASH_LEN_WITH_HEX)) {
            TSD_ERROR("[CMSCBB_VERIFY] ini datalen[%u] error", bufferLen);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }

        const std::string iniTagInfo(((char *)&(cmsInfo->dataIni.data[0])), CMS_INI_TAG.size());
        TSD_INFO("[CMSCBB_VERIFY] verify iniTagInfo[%s]", iniTagInfo.c_str());
        if (iniTagInfo != CMS_INI_TAG) {
            TSD_ERROR("[CMSCBB_VERIFY] ini tag[%s] verify fail", iniTagInfo.c_str());
            return static_cast<uint32_t>(TSD_START_FAIL);
        }

        const std::string hasCodeInfo(((char *)&(cmsInfo->dataIni.data[0])) + CODE_TAG_LEN, CMS_INI_HASH_LEN_WITH_HEX);
        TSD_INFO("[CMSCBB_VERIFY] verify hasCodeInfo[%s]", hasCodeInfo.c_str());
        uint8_t hashRes[CMS_INI_HASH_LEN_WITH_BYTE + 1];
        hashRes[CMS_INI_HASH_LEN_WITH_BYTE] = '\0';
        if (CalSrcFileHashCode(srcFile, bufferLen, &(hashRes[0])) != TSD_OK) {
            TSD_ERROR("[CMSCBB_VERIFY] CalSrcFileHashCode verify fail");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        uint8_t str2HexRes[CMS_INI_HASH_LEN_WITH_BYTE];
        if (TransStringHashCode2Hex(hasCodeInfo.c_str(), hasCodeInfo.size(), str2HexRes,
                                    CMS_INI_HASH_LEN_WITH_BYTE) != TSD_OK) {
            TSD_ERROR("[CMSCBB_VERIFY] stinghascode2Hex failed.");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        if ((memcmp(str2HexRes, hashRes, CMS_INI_HASH_LEN_WITH_BYTE) != 0)) {
            TSD_ERROR("[CMSCBB_VERIFY] hash code cmp error.");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        TSD_INFO("[CMSCBB_VERIFY] hashRes [0x%x].", hashRes);
        return TSD_OK;
    }

    TSD_StatusT CmsCbbVerifyPkg::ProcessSendStepVerify(const std::string &srcPath, const uint32_t codeLen,
                                                       CmsInfoData *cmsInfo, const bool calHash) const
    {
        TSD_INFO("[CMSCBB_VERIFY] verify code len[%u] start", codeLen);
        FILE *fp = fopen(srcPath.c_str(), "r");
        if (fp == nullptr) {
            TSD_ERROR("[CMSCBB_VERIFY] fopen failed. path[%s]", srcPath.c_str());
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        const ScopeGuard closeFileGuard([&fp]() { (void)fclose(fp); });
        const int32_t ret = fseek(fp, CMS_HEAD_FIX_PACKET_LEN, SEEK_SET);
        if (ret != 0) {
            TSD_ERROR("[CMSCBB_VERIFY] fseek failed. path[%s]", srcPath.c_str());
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        const uint32_t fileTotalLen = codeLen + CMS_IMG_DESC_LEN;
        std::unique_ptr<uint8_t []> srcFilePtr(new (std::nothrow) uint8_t[fileTotalLen]);
        if (srcFilePtr == nullptr) {
            TSD_ERROR("[CMSCBB_VERIFY] new srcFilePtr failed");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        uint8_t *srcFile = srcFilePtr.get();
        if (srcFile == nullptr) {
            TSD_ERROR("[CMSCBB_VERIFY] new srcFilePtr failed");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        const uint32_t freadBytes = fread(srcFile, sizeof(uint8_t), fileTotalLen, fp);
        if (freadBytes != fileTotalLen) {
            TSD_ERROR("[CMSCBB_VERIFY] fread failed. readn[%d]", freadBytes);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }

        if (VerifyIniData(srcFile, cmsInfo, fileTotalLen, calHash) != TSD_OK) {
            TSD_ERROR("[CMSCBB_VERIFY] VerifyIniData failed");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        const TSD_StatusT res = ReWriteAicpuPackage(srcFile + CMS_IMG_DESC_LEN, codeLen, srcPath);
        if (res != TSD_OK) {
            TSD_ERROR("[CMSCBB_VERIFY] ReWriteAicpuPackage failed");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        TSD_INFO("[CMSCBB_VERIFY] verify ProcessSendStepVerify end");
        return TSD_OK;
    }

    std::unique_ptr<CVB_BYTE []> CmsCbbVerifyPkg::BuildAndCreateCertBuiltIn(CMSCBB_VRF_CTX &vrfCtx) const
    {
        // 证书局部数据
        CVB_BYTE rootCert2[] = ROOT_CERT_PART2;
        // 组合根证书
        const CVB_INT rootLen = sizeof(g_rootCert0) + sizeof(rootCert2);
        std::unique_ptr<CVB_BYTE []> rootPtr(new (std::nothrow) CVB_BYTE[rootLen]);
        if (rootPtr == nullptr) {
            TSD_ERROR("[CMSCBB_VERIFY] Initialize root certificate failed");
            return nullptr;
        }
        CVB_BYTE *root = rootPtr.get();
        if (root == CVB_NULL) {
            TSD_ERROR("[CMSCBB_VERIFY] Initialize root certificate failed");
            return nullptr;
        }
        errno_t eRet = memcpy_s(root, rootLen, g_rootCert0, sizeof(g_rootCert0));
        if (eRet != EOK) {
            TSD_ERROR("[CMSCBB_VERIFY] memcpy_s error ret[%d]", eRet);
            return nullptr;
        }
        eRet = memcpy_s(root + sizeof(g_rootCert0), (rootLen - sizeof(g_rootCert0)), rootCert2, sizeof(rootCert2));
        if (eRet != EOK) {
            TSD_ERROR("[CMSCBB_VERIFY] memcpy_s error ret[%d]", eRet);
            return nullptr;
        }
        // 添加根证书
        const auto ret = CmscbbVerifyAddCert(vrfCtx, static_cast<const CVB_BYTE*>(root),
            static_cast<CVB_UINT32>(rootLen));
        if (ret != CVB_SUCCESS) {
            TSD_RUN_WARN("[CMSCBB_VERIFY] Add root certificate not pass ret[0x%x]", ret);
            return nullptr;
        }
        TSD_INFO("[CMSCBB_VERIFY] CmscbbVerifyAddCert success");
        return rootPtr;
    }

    TSD_StatusT CmsCbbVerifyPkg::StartVerifyPkgByCms(CmsInfoData *cmsInfo, const std::string &certPath) const
    {
        TSD_INFO("[CMSCBB_VERIFY] StartVerifyPkgByCms start");
        CmscbbCtxCreateParams createParams = {};
        CVB_INT32 result = 0;

        // 初始化创建参数
        createParams.st_size = sizeof(createParams);
        // 创建验证上下文
        CMSCBB_VRF_CTX vrfCtx = nullptr;
        CMSCBB_ERROR_CODE ret = CmscbbVerifyCreateCtx(&vrfCtx, &createParams);
        if (ret != CVB_SUCCESS) {
            TSD_ERROR("[CMSCBB_VERIFY] create verify context failed");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        const ScopeGuard freeCtxGuard([&vrfCtx]() { CmscbbVrfCtxFree(vrfCtx); });
        std::unique_ptr<CVB_BYTE []> rootPtr = BuildAndCreateCert(vrfCtx, certPath);
        if (rootPtr == nullptr) {
            TSD_RUN_WARN("[CMSCBB_VERIFY] BuildAndCreateCert not pass");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }

        // 添加crl
        ret = CmscbbVerifyAddCrl(vrfCtx, (CVB_BYTE*)(cmsInfo->dataCrl.data),
                                 (CVB_UINT32)(cmsInfo->dataCrl.tagInfo.dataLen));
        if (ret != CVB_SUCCESS) {
            TSD_RUN_WARN("[CMSCBB_VERIFY] add crl not pass, ret[0x%x]", ret);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }

        // 验签
        ret = CmscbbVerifyDetachSignatureBegin(vrfCtx, (CVB_BYTE*)(cmsInfo->dataCms.data),
                                               (CVB_UINT32)(cmsInfo->dataCms.tagInfo.dataLen));
        if (ret != CVB_SUCCESS) {
            TSD_RUN_WARN("[CMSCBB_VERIFY] verify not pass, ret[0x%x]", ret);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }

        ret = CmscbbVerifyDetachSignatureUpdate(vrfCtx, (CVB_BYTE*)(cmsInfo->dataIni.data),
                                                (CVB_UINT32)(cmsInfo->dataIni.tagInfo.dataLen));
        if (ret != CVB_SUCCESS) {
            TSD_RUN_WARN("cms update not pass! ret[0x%x]", ret);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }

        ret = CmscbbVerifyDetachSignatureFinal(vrfCtx, &result);
        if (ret != CVB_SUCCESS || result != CVB_TRUE) {
            TSD_RUN_WARN("cms final not pass  ret[0x%x]", ret);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }

        TSD_INFO("[CMSCBB_VERIFY] StartVerifyPkgByCms verify succeed");
        return TSD_OK;
    }

    TSD_StatusT CmsCbbVerifyPkg::GetCmsDataInfoFromPkg(const std::string &srcPath, const uint32_t cmsOffSet,
                                                       CmsInfoData *cmsInfo, const uint64_t cmsLen) const
    {
        TSD_INFO("[CMSCBB_VERIFY] GetCmsDataInfoFromPkg start");
        FILE *fp = fopen(srcPath.c_str(), "r");
        if (fp == nullptr) {
            TSD_ERROR("[CMSCBB_VERIFY] fopen failed. path[%s]", srcPath.c_str());
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        const ScopeGuard closeFileGuard([&fp]() { (void)fclose(fp); });
        const int32_t seekRet = fseek(fp, cmsOffSet, SEEK_SET);
        if (seekRet != 0) {
            TSD_ERROR("[CMSCBB_VERIFY] fseek failed. path[%s]", srcPath.c_str());
            return static_cast<uint32_t>(TSD_START_FAIL);
        }

        const uint32_t freadBytes = fread(cmsInfo, sizeof(uint8_t), cmsLen, fp);
        if (freadBytes != cmsLen) {
            TSD_ERROR("[CMSCBB_VERIFY] fread failed. readn[%d]", freadBytes);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        TSD_INFO("[CMSCBB_VERIFY] cmsLen[%u], iniLen[%u],crlLen[%u]", cmsInfo->dataCms.tagInfo.dataLen,
                 cmsInfo->dataIni.tagInfo.dataLen, cmsInfo->dataCrl.tagInfo.dataLen);
        return TSD_OK;
    }

    TSD_StatusT CmsCbbVerifyPkg::ReWriteAicpuPackage(const uint8_t * const buf, const uint32_t len,
                                                     const std::string &srcPath) const
    {
        TSD_INFO("[CMSCBB_VERIFY] start write new file");
        FILE *fp = fopen(srcPath.c_str(), "w");
        if (fp == nullptr) {
            TSD_ERROR("[CMSCBB_VERIFY] fopen failed. path[%s]", srcPath.c_str());
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        const ScopeGuard closeFileGuard([&fp]() { (void)fclose(fp); });
        const size_t writeRet = fwrite(buf, len, 1, fp);
        if (writeRet != 1) {
            TSD_ERROR("[CMSCBB_VERIFY] fwrite failed writeRet[%u]", writeRet);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        TSD_INFO("[CMSCBB_VERIFY] end write new file:%s, len:%u", srcPath.c_str(), len);
        return TSD_OK;
    }

    TSD_StatusT CmsCbbVerifyPkg::CheckCmsDataLenValid(const CmsInfoData *cmsInfo, const uint64_t cmsdataLen) const
    {
        if (cmsdataLen < static_cast<uint64_t>(sizeof(CmsInfoData))) {
            TSD_ERROR("cms info len error leftLen:%llu, minLen:%zu", cmsdataLen, sizeof(CmsInfoData));
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        const uint64_t variDataLen = cmsdataLen - sizeof(CmsInfoData);

        if (variDataLen < static_cast<uint64_t>(cmsInfo->dataCrl.tagInfo.dataLen)) {
            TSD_ERROR("cms variData len:%llu, taglen:%u", cmsdataLen, cmsInfo->dataCrl.tagInfo.dataLen);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        constexpr uint32_t cmsValueMaxLen = CMS_DATA_LEN - CMS_SECTION_NAME_LEN - CMS_SECTION_DATA_LEN_LEN;
        if (cmsInfo->dataCms.tagInfo.dataLen > cmsValueMaxLen) {
            TSD_ERROR("cms value len:%llu, taglen:%u", cmsValueMaxLen, cmsInfo->dataCms.tagInfo.dataLen);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        constexpr uint32_t intDataMaxLen = CMS_INI_LEN - CMS_SECTION_NAME_LEN - CMS_SECTION_DATA_LEN_LEN;
        if (cmsInfo->dataIni.tagInfo.dataLen > intDataMaxLen) {
            TSD_ERROR("cms iniData len:%llu, taglen:%u", intDataMaxLen, cmsInfo->dataIni.tagInfo.dataLen);
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        TSD_INFO("[CMSCBB_VERIFY]leftLen:%llu,variDataLen:%llu,mindataLen:%zu,taglen:%u,cmsvaluelen:%u,cmsiniLen:%u",
                 cmsdataLen, variDataLen, sizeof(CmsInfoData), cmsInfo->dataCrl.tagInfo.dataLen,
                 cmsInfo->dataCms.tagInfo.dataLen, cmsInfo->dataIni.tagInfo.dataLen);
        return TSD_OK;
    }

    TSD_StatusT CmsCbbVerifyPkg::VerifyPkgByCmsEnhance(const uint32_t deviceId, const std::string &srcPath,
                                                       const bool isMix)
    {
        // 设置当前的验签flag
        SetVerifyFlag(deviceId);
        return VerifyAicpuPkgByCms(deviceId, srcPath, isMix);
    }

    VerifyFlag CmsCbbVerifyPkg::ParseVerifyFlagFromCfgFile(const uint32_t deviceId) const
    {
        VerifyFlag curFlag = VerifyFlag::VERIFY_FLAG_ONLY_HW;
        std::string flagFile = GetVerifyFlagFilePath(deviceId);
        std::ifstream ifFile(flagFile);
        if (!ifFile) {
            TSD_INFO("cannot open file:%s, reason:%s", flagFile.c_str(), SafeStrerror().c_str());
            return curFlag;
        }
        std::string inputLine;
        std::string flagStr;
        while (getline(ifFile, inputLine)) {
            TSD_INFO("get current line info:%s", inputLine.c_str());
            if (inputLine.compare(0, strlen(VERIFY_FLAG), VERIFY_FLAG) == 0) {
                flagStr = std::move(inputLine);
                break;
            }
        }
        if (flagStr.empty()) {
            TSD_RUN_WARN("invalid config file:%s", flagFile.c_str());
            return VerifyFlag::VERIFY_FLAG_ONLY_HW;
        }
        std::string flagValueStr = flagStr.substr(strlen(VERIFY_FLAG));
        TSD_RUN_INFO("get flagValueStr:%s, flagStr:%s, current:%llu", flagValueStr.c_str(), flagStr.c_str(),
            GetCurrentTime());
        try {
            curFlag = static_cast<VerifyFlag>(std::stoul(flagValueStr));
        } catch (...) {
            return VerifyFlag::VERIFY_FLAG_ONLY_HW;
        }
 
        return curFlag;
    }

    void CmsCbbVerifyPkg::SetVerifyFlag(const uint32_t deviceId)
    {
        VerifyFlag curFlag = ParseVerifyFlagFromCfgFile(deviceId);
        TSD_RUN_INFO("update verify flag old:%d, new:%d", verifyFlag_, curFlag);
        verifyFlag_ = curFlag;
    }

    std::string CmsCbbVerifyPkg::GetVerifyFlagFilePath(const uint32_t deviceId) const
    {
        std::string flagPath = std::string("/var/asdrv/dev") + std::to_string(deviceId) +
            std::string("/device-sw-plugin/verify/flag");
        return flagPath;
    }

    std::string CmsCbbVerifyPkg::GetHwCertCfgFilePath(const uint32_t deviceId) const
    {
        std::string certCfgPath = std::string("/var/asdrv/dev") + std::to_string(deviceId) +
            std::string("/device-sw-plugin/verify/vendor-certificate");
        return certCfgPath;
    }
 
    std::string CmsCbbVerifyPkg::GetUserCertCfgFilePath(const uint32_t deviceId) const
    {
        std::string certCfgPath = std::string("/var/asdrv/dev") + std::to_string(deviceId) +
            std::string("/device-sw-plugin/verify/user-certificate");
        return certCfgPath;
    }

    std::string CmsCbbVerifyPkg::GetCommunityCertCfgFilePath(const uint32_t deviceId) const
    {
        std::string certCfgPath = std::string("/var/asdrv/dev") + std::to_string(deviceId) +
            std::string("/device-sw-plugin/verify/community-certificate");
        return certCfgPath;
    }

    std::unique_ptr<CVB_BYTE []> CmsCbbVerifyPkg::BuildAndCreateCert(CMSCBB_VRF_CTX &vrfCtx,
        const std::string &certPath) const
    {
        if (certPath.empty()) {
            return BuildAndCreateCertBuiltIn(vrfCtx);
        }
 
        return BuildAndCreateCertByCfg(vrfCtx, certPath);
    }
 
    std::unique_ptr<CVB_BYTE []> CmsCbbVerifyPkg::BuildAndCreateCertByCfg(CMSCBB_VRF_CTX &vrfCtx,
        const std::string &certPath) const
    {
        if (access(certPath.c_str(), R_OK) != 0) {
            TSD_INFO("cert file not find:%s", certPath.c_str());
            return nullptr;
        }
        FILE *fp = fopen(certPath.c_str(), "r");
        if (fp == nullptr) {
            TSD_ERROR("[CMSCBB_VERIFY] fopen failed. path[%s], reason[%s]", certPath.c_str(), SafeStrerror().c_str());
            return nullptr;
        }
        const ScopeGuard closeFileGuard([&fp]() { (void)fclose(fp); });
        const int32_t retFile = fseek(fp, 0, SEEK_END);
        if (retFile != 0) {
            TSD_ERROR("[CMSCBB_VERIFY] fseek failed. path[%s], reason[%s]", certPath.c_str(), SafeStrerror().c_str());
            return nullptr;
        }
        uint64_t rootLen = static_cast<uint64_t>(ftell(fp));
        rewind(fp);
        TSD_INFO("get current cert len:%llu", rootLen);
        std::unique_ptr<CVB_BYTE []> rootPtr(new (std::nothrow) CVB_BYTE[rootLen]);
        if (rootPtr == nullptr) {
            TSD_ERROR("[CMSCBB_VERIFY] Initialize root certificate failed");
            return nullptr;
        }
        CVB_BYTE *root = rootPtr.get();
        if (root == CVB_NULL) {
            TSD_ERROR("[CMSCBB_VERIFY] Initialize root certificate failed");
            return nullptr;
        }
        const uint32_t freadBytes = fread(root, sizeof(uint8_t), rootLen, fp);
        if (freadBytes != static_cast<size_t>(rootLen)) {
            TSD_ERROR("[CMSCBB_VERIFY] fread cert failed read bytes[%d]", freadBytes);
            return nullptr;
        }
        // 添加根证书
        const auto ret = CmscbbVerifyAddCert(vrfCtx, static_cast<const CVB_BYTE*>(root),
            static_cast<CVB_UINT32>(rootLen));
        if (ret != CVB_SUCCESS) {
            TSD_RUN_WARN("[CMSCBB_VERIFY] Add config certificate not pass ret[0x%x], file[%s]", ret,
                certPath.c_str());
            return nullptr;
        }
        TSD_INFO("[CMSCBB_VERIFY] CmscbbVerifyAddCert success file[%s]", certPath.c_str());
        return rootPtr;
    }

    TSD_StatusT CmsCbbVerifyPkg::VerifyPkgByCmsDeepCheck(const uint32_t deviceId, CmsInfoData *cmsInfo,
                                                         const uint64_t totalLen) const
    {
        const VerifyFlag curFlag = GetCurVerifyFlag();
        if (curFlag == VerifyFlag::VERIFY_FLAG_CLOSE) {
            TSD_INFO("[CMSCBB_VERIFY] VerifyFlag is [close], skip package verify.");
            return TSD_OK;
        }
        const CertType curType = GetCurCertType();
        // 兼容场景，没有证书的场景，使用builtin的方式进行验签
        std::string curCertPath;
        if ((access(GetHwCertCfgFilePath(deviceId).c_str(), R_OK) != 0) &&
            ((curFlag == VerifyFlag::VERIFY_FLAG_ONLY_HW) || (curFlag == VerifyFlag::VERIFY_FLAG_BOTH_HW_USER) ||
             (curFlag == VerifyFlag::VERIFY_FLAG_BOTH_HW_COMMUNITY) ||
             (curFlag == VerifyFlag::VERIFY_FLAG_ALL_HW_USER_COMMUNITY))) {
            TSD_INFO("cannot find cert file use builtin cert totalLen:%llu", totalLen);
            return StartVerifyPkgByCms(cmsInfo, curCertPath);
        }
        TSD_StatusT ret = static_cast<uint32_t>(TSD_START_FAIL);
        auto certTypeIt = certTypeToVerifyFlagsMap_.find(curType);
        if (certTypeIt != certTypeToVerifyFlagsMap_.end()) {
            if (certTypeIt->second.find(curFlag) != certTypeIt->second.end()) {
                TSD_INFO("The certType [%u] match the verifyFlag [%u]", curType, curFlag);
                ret = VerifyPkgByConfigCmsCheck(deviceId, cmsInfo, totalLen, curType);                
            } else {
                TSD_ERROR("The certType [%u] does not match the verifyFlag [%u]", curType, curFlag);
            }
        }
        if (ret != TSD_OK) {
            TSD_ERROR("verify package by config failed flag:%u, certType:%u",
                      static_cast<uint32_t>(curFlag), static_cast<uint32_t>(curType));
        } else {
            TSD_INFO("verify success by config totalLen:%llu, flag:%u, certType:%u",
                     totalLen, static_cast<uint32_t>(curFlag), static_cast<uint32_t>(curType));
        }
        return ret;
    }
 
    TSD_StatusT CmsCbbVerifyPkg::VerifyPkgByConfigCmsCheck(const uint32_t deviceId, CmsInfoData *cmsInfo,
                                                           const uint64_t totalLen, const CertType certType) const
    {
        std::string curCertPath;
        switch (certType) {
            case CertType::CERTTYPE_HW: {
                curCertPath = GetHwCertCfgFilePath(deviceId);
                break;
            }
            case CertType::CERTTYPE_USER: {
                curCertPath = GetUserCertCfgFilePath(deviceId);
                break;
            }
            case CertType::CERTTYPE_COMMUNITY: {
                curCertPath = GetCommunityCertCfgFilePath(deviceId);
                break;
            }
            default: {
                curCertPath = "";
                break;
            }
        }
        if (curCertPath.empty()) {
            TSD_ERROR("unknown certType, can not get certificate config file path.");
            return static_cast<uint32_t>(TSD_START_FAIL);
        }
        TSD_StatusT ret = StartVerifyPkgByCms(cmsInfo, curCertPath);
        if (ret != TSD_OK) {
            TSD_RUN_WARN("verify by config path:%s, totalLen:%llu not pass", curCertPath.c_str(), totalLen);
        } else {
            TSD_INFO("verify by config path:%s, totalLen:%llu success", curCertPath.c_str(), totalLen);
        }
        return ret;
    }
}
