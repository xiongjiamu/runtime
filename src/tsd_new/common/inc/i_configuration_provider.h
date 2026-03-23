/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef TSD_I_CONFIGURATION_PROVIDER_H
#define TSD_I_CONFIGURATION_PROVIDER_H

#include <string>
#include <vector>
#include <map>
#include <optional>
#include <functional>
#include "tsd/status.h"

namespace tsd {

enum class ConfigChangeType {
    ADDED = 0,
    MODIFIED,
    REMOVED
};

using ConfigChangeListener = std::function<void(const std::string& key, 
                                     const std::string& oldValue, 
                                     const std::string& newValue)>;

class IConfigurationProvider {
public:
    virtual ~IConfigurationProvider() = default;
    
    virtual std::optional<std::string> GetString(const std::string& key) = 0;
    virtual std::optional<int32_t> GetInt32(const std::string& key) = 0;
    virtual std::optional<uint32_t> GetUInt32(const std::string& key) = 0;
    virtual std::optional<bool> GetBool(const std::string& key) = 0;
    virtual std::optional<double> GetDouble(const std::string& key) = 0;
    
    virtual TSD_StatusT SetValue(const std::string& key, 
                               const std::string& value) = 0;
    virtual TSD_StatusT RemoveKey(const std::string& key) = 0;
    
    virtual TSD_StatusT RegisterChangeListener(const std::string& key,
                                             ConfigChangeListener listener) = 0;
    virtual TSD_StatusT UnregisterChangeListener(const std::string& key,
                                               ConfigChangeListener listener) = 0;
    
    virtual TSD_StatusT Save() = 0;
    virtual TSD_StatusT Reload() = 0;
    
    virtual bool ValidateKey(const std::string& key) const = 0;
    virtual bool ValidateValue(const std::string& key, 
                             const std::string& value) const = 0;
    
    virtual std::vector<std::string> GetAllKeys() const = 0;
    virtual bool HasKey(const std::string& key) const = 0;
};

} // namespace tsd

#endif // TSD_I_CONFIGURATION_PROVIDER_H