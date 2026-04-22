/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You can not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef __CCE_RUNTIME_COND_HANDLE_HPP__
#define __CCE_RUNTIME_COND_HANDLE_HPP__

#include "base.hpp"
#include "runtime/base.h"
#include "runtime_handle_guard.h"

namespace cce {
namespace runtime {
class Model;
class Context;

class CondHandle : public NoCopy {
public:
    explicit CondHandle(Model *mdl, int32_t defaultValue, rtCondHandleFlag_t flag);
    ~CondHandle() noexcept override;

    rtError_t Setup(Context *ctx);
    rtError_t Destroy();

    int32_t GetDefaultValue() const { return defaultValue_; }
    rtCondHandleFlag_t GetFlag() const { return flag_; }
    Model *GetModel() const { return model_; }
    void *GetDevAddr() const { return devAddr_; }

    rtInnerObject *GetInnerHandle()
    {
        return &handle_;
    }

    std::vector<Model *> &GetSubCaptureModels()
    {
        return subCaptureModels_;
    }

    void EraseSubModel(Model * subModel)
    {
        subCaptureModels_.erase(subModel);
    }

    void PushBackSubModel(Model * const subModel)
    {
        subCaptureModels_.push_back(subModel);
    }

    void SetEndGraphNotify(Notify *notify)
    {
        endGraphNotify_ = notify;
    }

    Notify *GetEndGraphNotify()
    {
        return endGraphNotify_;
    }

private:
    Model *model_;
    uint32_t defaultValue_;
    rtCondHandleFlag_t flag_;
    void *devAddr_;
    Context *context_;
    rtInnerObject handle_ {};
    std::vector<Model *> subCaptureModels_;
    Notify *endGraphNotify_ = nullptr;
};

}
}

#endif // __CCE_RUNTIME_COND_HANDLE_HPP__