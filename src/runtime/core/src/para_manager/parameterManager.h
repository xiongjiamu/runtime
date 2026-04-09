/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#ifndef __PARAMETER_MANAGER_H__
#define __PARAMETER_MANAGER_H__

#include <string>
#include <unordered_map>
#include <functional>
#include <vector>
#include <mutex>
#include <cstdint>
#include <algorithm>

using rtSysParamOpt = uint32_t;
// 回调函数类型定义
using ParameterCallback = std::function<void(rtSysParamOpt, const uint64_t&)>;
template<typename T>
class ParameterManager {
public:

    ParameterManager() = default;
    ~ParameterManager() = default;

    // 禁止拷贝构造和赋值
    ParameterManager(const ParameterManager&) = delete;
    ParameterManager& operator = (const ParameterManager &) = delete;

    // 设置参数
    void SetParameter(rtSysParamOpt key, const T value) {
        std::lock_guard<std::mutex> lock(mutex_);
        parameters_[key] = value;

        auto it = callbacks_.find(key);
        if (it == callbacks_.end()) {
            return;
        }

        for (const auto& callback : it->second) {
            callback(key, value);
        }
    }

    // 获取参数
    T GetParameter(rtSysParamOpt key) const {
        std::lock_guard<std::mutex> lock(mutex_);
        return parameters_[key];
    }

    // 注册监听函数
    void RegisterListenCallBack(rtSysParamOpt key, ParameterCallback callback) {
        std::lock_guard<std::mutex> lock(mutex_);
        callbacks_[key].push_back(callback);
    }

private:
    // 参数存储容器
    mutable std::unordered_map<rtSysParamOpt, T> parameters_;

    std::unordered_map<rtSysParamOpt, std::vector<ParameterCallback>> callbacks_;

    mutable std::mutex mutex_;


};

#endif // __PARAMETER_MANAGER_H__
