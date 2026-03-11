/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <thread>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <iostream>
#include "gtest/gtest.h"
#include "mockcpp/mockcpp.hpp"
#include "runtime/rt.h"
#include "runtime.hpp"
#define private public
#include "kernel.hpp"
#include "program.hpp"
#undef private
#include "driver/ascend_hal.h"
#include "securec.h"
#include "device.hpp"
#include "thread_local_container.hpp"
#include "elf.hpp"

using namespace testing;
using namespace cce::runtime;

class GetBinaryMetaInfoTest : public testing::Test {
protected:
    void SetUp() override {
        elfData = new (std::nothrow) rtElfData();
        ASSERT_NE(elfData, nullptr);
        
        elfData->obj_ptr_origin = new (std::nothrow) char_t[4096];
        ASSERT_NE(elfData->obj_ptr_origin, nullptr);
        elfData->obj_size = 4096;
        
        SetupElfHeader();
        SetupSectionHeaders();
        SetupMetaSection();
    }

    void TearDown() override {
        if (elfData != nullptr) {
            if (elfData->section_headers != nullptr) {
                delete[] elfData->section_headers;
            }
            if (elfData->obj_ptr_origin != nullptr) {
                delete[] elfData->obj_ptr_origin;
            }
            delete elfData;
        }
    }

    void SetupElfHeader() {
        elfData->elf_header.e_ident[EI_CLASS] = ELFCLASS64;
        elfData->elf_header.e_ident[EI_DATA] = ELFDATA2LSB;
        elfData->elf_header.e_shoff = 512;
        elfData->elf_header.e_shnum = 3;
        elfData->elf_header.e_shstrndx = 1;
        elfData->elf_header.e_shentsize = sizeof(Elf64_External_Shdr);
    }

    void SetupSectionHeaders() {
        elfData->section_headers = new (std::nothrow) Elf_Internal_Shdr[3];
        ASSERT_NE(elfData->section_headers, nullptr);
        
        elfData->section_headers[0].sh_name = 0;
        elfData->section_headers[0].sh_type = SHT_PROGBITS;
        elfData->section_headers[0].sh_offset = 1024;
        elfData->section_headers[0].sh_size = 256;
        
        elfData->section_headers[1].sh_name = 11;
        elfData->section_headers[1].sh_type = SHT_STRTAB;
        elfData->section_headers[1].sh_offset = 1280;
        elfData->section_headers[1].sh_size = 64;
        
        elfData->section_headers[2].sh_name = 1;
        elfData->section_headers[2].sh_type = SHT_PROGBITS;
        elfData->section_headers[2].sh_offset = 1408;
        elfData->section_headers[2].sh_size = 512;
    }

    void SetupMetaSection() {
        const char* sectionNames = ".shstrtab.ascend.meta\0";
        errno_t ret = memcpy_s(elfData->obj_ptr_origin + 1280, 64, sectionNames, strlen(sectionNames) + 1);
        ASSERT_EQ(ret, EOK);
        
        ElfTlvHead tlvHead;
        tlvHead.type = RT_BINARY_TYPE_BIN_VERSION;
        tlvHead.length = 8;
        
        uint8_t* metaBuf = RtPtrToPtr<uint8_t*>(elfData->obj_ptr_origin + 1408);
        ret = memcpy_s(metaBuf, sizeof(ElfTlvHead), &tlvHead, sizeof(ElfTlvHead));
        ASSERT_EQ(ret, EOK);
        
        uint32_t version = 0x12345678;
        ret = memcpy_s(metaBuf + sizeof(ElfTlvHead), 8, &version, sizeof(version));
        ASSERT_EQ(ret, EOK);
    }

    rtElfData* elfData = nullptr;
};

TEST_F(GetBinaryMetaInfoTest, NullElfData) {
    void* data = nullptr;
    size_t dataSize = 0;
    
    rtError_t ret = GetBinaryMetaInfo(nullptr, RT_BINARY_TYPE_BIN_VERSION, 0, &data, &dataSize);
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
}

TEST_F(GetBinaryMetaInfoTest, InvalidTypeGreaterThanMax) {
    void* data = nullptr;
    size_t dataSize = 0;
    
    rtError_t ret = GetBinaryMetaInfo(elfData, RT_BINARY_TYPE_MAX, 0, &data, &dataSize);
    EXPECT_EQ(ret, RT_ERROR_FEATURE_NOT_SUPPORT);
}

TEST_F(GetBinaryMetaInfoTest, InvalidTypeMaxMinusOne) {
    void* data = nullptr;
    size_t dataSize = 0;
    
    rtError_t ret = GetBinaryMetaInfo(elfData, RT_BINARY_TYPE_MAX - 1, 0, &data, &dataSize);
    EXPECT_EQ(ret, RT_ERROR_FEATURE_NOT_SUPPORT);
}

TEST_F(GetBinaryMetaInfoTest, GetMetaSectionFailed) {
    elfData->elf_header.e_shstrndx = 0;
    
    void* data = nullptr;
    size_t dataSize = 0;
    
    rtError_t ret = GetBinaryMetaInfo(elfData, RT_BINARY_TYPE_BIN_VERSION, 0, &data, &dataSize);
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
}

TEST_F(GetBinaryMetaInfoTest, NumOfMetaNotMatchZero) {
    uint8_t buffer[16];
    void* data = buffer;
    size_t dataSize = 16;
    
    rtError_t ret = GetBinaryMetaInfo(elfData, RT_BINARY_TYPE_BIN_VERSION, 1, &data, &dataSize);
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
}

TEST_F(GetBinaryMetaInfoTest, NumOfMetaNotMatchNonZero) {
    uint8_t buffer[16];
    void* data = buffer;
    size_t dataSize = 16;
    
    rtError_t ret = GetBinaryMetaInfo(elfData, RT_BINARY_TYPE_BIN_VERSION, 2, &data, &dataSize);
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
}

TEST_F(GetBinaryMetaInfoTest, DataSizeNotMatch) {
    uint8_t buffer[16];
    void* data = buffer;
    size_t dataSize = 16;
    
    rtError_t ret = GetBinaryMetaInfo(elfData, RT_BINARY_TYPE_BIN_VERSION, 1, &data, &dataSize);
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
}

TEST_F(GetBinaryMetaInfoTest, SuccessWithCorrectDataSize) {
    uint8_t buffer[16];
    void* data = buffer;
    size_t dataSize = 8;
    
    rtError_t ret = GetBinaryMetaInfo(elfData, RT_BINARY_TYPE_BIN_VERSION, 1, &data, &dataSize);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    
    uint32_t* version = RtPtrToPtr<uint32_t*>(buffer);
    EXPECT_EQ(*version, 0x12345678);
}

TEST_F(GetBinaryMetaInfoTest, SuccessWithZeroNumOfMeta) {
    void* data = nullptr;
    size_t dataSize = 0;
    
    rtError_t ret = GetBinaryMetaInfo(elfData, RT_BINARY_TYPE_BIN_VERSION, 0, &data, &dataSize);
    EXPECT_EQ(ret, RT_ERROR_NONE);
}

TEST_F(GetBinaryMetaInfoTest, MultipleMetaEntries) {
    ElfTlvHead tlvHead1;
    tlvHead1.type = RT_BINARY_TYPE_BIN_VERSION;
    tlvHead1.length = 4;
    
    ElfTlvHead tlvHead2;
    tlvHead2.type = RT_BINARY_TYPE_DEBUG_INFO;
    tlvHead2.length = 8;
    
    uint8_t* metaBuf = RtPtrToPtr<uint8_t*>(elfData->obj_ptr_origin + 1408);
    errno_t ret = memcpy_s(metaBuf, sizeof(ElfTlvHead), &tlvHead1, sizeof(ElfTlvHead));
    ASSERT_EQ(ret, EOK);
    
    uint32_t version = 0x11223344;
    ret = memcpy_s(metaBuf + sizeof(ElfTlvHead), 4, &version, sizeof(version));
    ASSERT_EQ(ret, EOK);
    
    ret = memcpy_s(metaBuf + sizeof(ElfTlvHead) + 4, sizeof(ElfTlvHead), &tlvHead2, sizeof(ElfTlvHead));
    ASSERT_EQ(ret, EOK);
    
    uint64_t debugInfo = 0x5566778899AABBCC;
    ret = memcpy_s(metaBuf + sizeof(ElfTlvHead) * 2 + 4, 8, &debugInfo, sizeof(debugInfo));
    ASSERT_EQ(ret, EOK);
    
    elfData->section_headers[2].sh_size = sizeof(ElfTlvHead) * 2 + 12;
    
    uint8_t buffer1[16];
    uint8_t buffer2[16];
    void* dataArray[2] = {buffer1, buffer2};
    size_t dataSizeArray[2] = {4, 8};
    
    ret = GetBinaryMetaInfo(elfData, RT_BINARY_TYPE_BIN_VERSION, 1, dataArray, dataSizeArray);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    
    uint32_t* resultVersion = RtPtrToPtr<uint32_t*>(buffer1);
    EXPECT_EQ(*resultVersion, 0x11223344);
}

TEST_F(GetBinaryMetaInfoTest, TypeNotFoundInMeta) {
    uint8_t buffer[16];
    void* data = buffer;
    size_t dataSize = 16;
    
    rtError_t ret = GetBinaryMetaInfo(elfData, RT_BINARY_TYPE_DEBUG_INFO, 0, &data, &dataSize);
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
}

TEST_F(GetBinaryMetaInfoTest, AllValidTypeValues) {
    for (uint16_t type = 0; type < RT_BINARY_TYPE_MAX; type++) {
        if (type == RT_BINARY_TYPE_BIN_VERSION) {
            continue;
        }
        
        void* data = nullptr;
        size_t dataSize = 0;
        
        rtError_t ret = GetBinaryMetaInfo(elfData, type, 0, &data, &dataSize);
        EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
    }
}

TEST_F(GetBinaryMetaInfoTest, EmptyMetaSection) {
    elfData->section_headers[2].sh_size = 0;
    
    void* data = nullptr;
    size_t dataSize = 0;
    
    rtError_t ret = GetBinaryMetaInfo(elfData, RT_BINARY_TYPE_BIN_VERSION, 0, &data, &dataSize);
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
}

TEST_F(GetBinaryMetaInfoTest, CorruptedMetaSection) {
    elfData->section_headers[2].sh_size = 1;
    
    void* data = nullptr;
    size_t dataSize = 0;
    
    rtError_t ret = GetBinaryMetaInfo(elfData, RT_BINARY_TYPE_BIN_VERSION, 0, &data, &dataSize);
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
}

TEST_F(GetBinaryMetaInfoTest, StringTableOffsetOutOfBounds) {
    elfData->section_headers[1].sh_offset = 5000;
    
    void* data = nullptr;
    size_t dataSize = 0;
    
    rtError_t ret = GetBinaryMetaInfo(elfData, RT_BINARY_TYPE_BIN_VERSION, 0, &data, &dataSize);
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
}

TEST_F(GetBinaryMetaInfoTest, StringTableSizeZero) {
    elfData->section_headers[1].sh_size = 0;
    
    void* data = nullptr;
    size_t dataSize = 0;
    
    rtError_t ret = GetBinaryMetaInfo(elfData, RT_BINARY_TYPE_BIN_VERSION, 0, &data, &dataSize);
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
}

TEST_F(GetBinaryMetaInfoTest, MetaSectionOffsetOutOfBounds) {
    elfData->section_headers[2].sh_offset = 5000;
    
    void* data = nullptr;
    size_t dataSize = 0;
    
    rtError_t ret = GetBinaryMetaInfo(elfData, RT_BINARY_TYPE_BIN_VERSION, 0, &data, &dataSize);
    EXPECT_EQ(ret, RT_ERROR_INVALID_VALUE);
}

TEST_F(GetBinaryMetaInfoTest, MultipleMetaEntriesSameType) {
    ElfTlvHead tlvHead1;
    tlvHead1.type = RT_BINARY_TYPE_BIN_VERSION;
    tlvHead1.length = 4;
    
    ElfTlvHead tlvHead2;
    tlvHead2.type = RT_BINARY_TYPE_BIN_VERSION;
    tlvHead2.length = 4;
    
    uint8_t* metaBuf = RtPtrToPtr<uint8_t*>(elfData->obj_ptr_origin + 1408);
    errno_t ret = memcpy_s(metaBuf, sizeof(ElfTlvHead), &tlvHead1, sizeof(ElfTlvHead));
    ASSERT_EQ(ret, EOK);
    
    uint32_t version1 = 0xAAAA1111;
    ret = memcpy_s(metaBuf + sizeof(ElfTlvHead), 4, &version1, sizeof(version1));
    ASSERT_EQ(ret, EOK);
    
    ret = memcpy_s(metaBuf + sizeof(ElfTlvHead) + 4, sizeof(ElfTlvHead), &tlvHead2, sizeof(ElfTlvHead));
    ASSERT_EQ(ret, EOK);
    
    uint32_t version2 = 0xBBBB2222;
    ret = memcpy_s(metaBuf + sizeof(ElfTlvHead) * 2 + 4, 4, &version2, sizeof(version2));
    ASSERT_EQ(ret, EOK);
    
    elfData->section_headers[2].sh_size = sizeof(ElfTlvHead) * 2 + 8;
    
    uint8_t buffer1[16];
    uint8_t buffer2[16];
    void* dataArray[2] = {buffer1, buffer2};
    size_t dataSizeArray[2] = {4, 4};
    
    ret = GetBinaryMetaInfo(elfData, RT_BINARY_TYPE_BIN_VERSION, 2, dataArray, dataSizeArray);
    EXPECT_EQ(ret, RT_ERROR_NONE);
    
    uint32_t* resultVersion1 = RtPtrToPtr<uint32_t*>(buffer1);
    uint32_t* resultVersion2 = RtPtrToPtr<uint32_t*>(buffer2);
    EXPECT_EQ(*resultVersion1, 0xAAAA1111);
    EXPECT_EQ(*resultVersion2, 0xBBBB2222);
}
