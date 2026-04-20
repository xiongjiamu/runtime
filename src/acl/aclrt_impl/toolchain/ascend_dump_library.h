/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef ACL_ASCEND_DUMP_LIBRARY_H_
#define ACL_ASCEND_DUMP_LIBRARY_H_

#include <cstdint>

class AscendDumpLibrary {
public:
    static AscendDumpLibrary& GetInstance();
    
    bool IsLoaded() const;
    bool Load();
    void Unload();
    
    int32_t (*AdxDataDumpServerInitPtr_)() = nullptr;
    int32_t (*AdxDataDumpServerUnInitPtr_)() = nullptr;
    int32_t (*AdumpSetDumpConfigPtr_)(void*) = nullptr;
    int32_t (*AdumpUnSetDumpPtr_)() = nullptr;

private:
    AscendDumpLibrary() = default;
    ~AscendDumpLibrary();
    
    void* handle_ = nullptr;
};

#endif // ACL_ASCEND_DUMP_LIBRARY_H_