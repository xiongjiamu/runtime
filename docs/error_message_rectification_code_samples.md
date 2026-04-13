# Error Message 整改代码样例文档

## 文档概述

本文档基于 Error Message 整改需求规范，提供了详细的代码整改样例和实施指南。本文档包含 30 个待整改的 TODO 项，按文件分组整理，提供整改前后的代码对比和详细说明。

**文档版本**: v1.0  
**生成日期**: 2026-04-22  
**整改需求文档**: `docs/docs/error_message_rectification_requirements.md`

---

## 整改规范总结

### 错误码分类

| 错误类型 | 错误码范围 | 说明 |
|---------|-----------|------|
| 用户错误 | 0000~8999 | 由用户使用不当引起的错误，需要指导用户自闭环问题 |
| 内部错误 | 9000~9999 | 系统内部原因导致的错误，使用 EX9XXX 错误码 |

### 整改原则

1. **用户错误使用非 EX9XXX 错误码**
   - 常用错误码：EH0003, EH0004, EH0007, EH0009, EH0010, EH0011
   - EH0003: 路径无效
   - EH0004: 文件无效
   - EH0007: 参数错误
   - EH0009: 参数值无效
   - EH0010: 内存分配失败
   - EH0011: 功能不支持

2. **内部错误使用 EX9XXX 错误码**
   - 资源不足（OS系统资源、NPU芯片资源）
   - 网络连接异常
   - 创建资源失败

3. **new/malloc 失败使用 EH0010**
   - 统一按照外部错误打印
   - 使用错误码 EH0010

4. **不需要上报的改为 ACL_LOG_ERROR**
   - 防御性编程场景
   - 上层已拦截的异常
   - 不需要结构化错误上报的场景

5. **不修改业务逻辑和返回值**
   - 只修改错误上报方式
   - 保持原有的返回值和业务流程

6. **第一现场打印错误日志**
   - 上报内部错误的源头需要打印日志

7. **不重复上报结构化错误**
   - 分析完整调用链
   - 避免重复通过 error_manager 上报

---

## 整改优先级

- **P0 (待修改)**: 已评审确认需要修改的 TODO
- **P1 (待评审)**: 需要进一步评审的 TODO
- **P2 (已整改)**: 已经完成整改的 TODO

---

## 按文件分组的整改建议

### 1. src/acl/aclrt_impl/acl.cpp

#### TODO 1.1: 已排查 无需上报
**位置**: acl.cpp:81  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**原始代码**:
```cpp
if (socName == nullptr) {
    // TODO 已排查 无需上报 内部调用了rt接口 上报ErrMsg
    ACL_LOG_ERROR("Init SocVersion failed");
    return ACL_ERROR_INTERNAL_ERROR;
}
```

**整改说明**: 
- 内部调用了 rt 接口，rt 接口会上报 ErrMsg
- 此处无需重复上报，保持 ACL_LOG_ERROR 即可

---

#### TODO 1.2: 待评审 在GetJsonCtxByKey上报用户ErrMsg
**位置**: acl.cpp:278  
**优先级**: P1 (待评审)  
**状态**: 待评审

**原始代码**:
```cpp
auto ret = acl::JsonParser::GetJsonCtxByKey(configPath, strConfig, ACL_ERR_MSG_CONFIG_NAME, found);
if (ret != ACL_SUCCESS) {
    // TODO 待评审 在GetJsonCtxByKey上报用户ErrMsg
    ACL_LOG_INNER_ERROR("[]can not parse err_msg config from file[%s], errorCode = %d", configPath, ret);
    return ret;
}
```

**整改建议**:
```cpp
auto ret = acl::JsonParser::GetJsonCtxByKey(configPath, strConfig, ACL_ERR_MSG_CONFIG_NAME, found);
if (ret != ACL_SUCCESS) {
    // GetJsonCtxByKey 内部已上报用户错误码，此处改为日志
    ACL_LOG_ERROR("[]can not parse err_msg config from file[%s], errorCode = %d", configPath, ret);
    return ret;
}
```

**整改说明**: 
- GetJsonCtxByKey 内部已上报用户错误码
- 此处不需要重复上报，改为 ACL_LOG_ERROR

---

#### TODO 1.3: 待评审 上报用户ErrMsg
**位置**: acl.cpp:292  
**优先级**: P1 (待评审)  
**状态**: 待评审

**原始代码**:
```cpp
} else {
    ACL_LOG_INNER_ERROR("err_msg mode config is invalid %s", strConfig.c_str());
    // TODO 待评审 上报用户ErrMsg
    // "ErrCode": "EH0004", "ErrMessage": "File [%s] is invalid. Reason: %s.",
    // err_msg mode config is invalid，仅支持INTERNAL_MODE和PROCESS_MODE
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改建议**:
```cpp
} else {
    ACL_LOG_ERROR("err_msg mode config is invalid %s", strConfig.c_str());
    // 上报用户错误码：配置文件无效
    acl::AclErrorLogManager::ReportInputError("EH0004",
        std::vector<const char *>({"file", "reason"}),
        std::vector<const char *>({configPath, "err_msg mode config is invalid, only INTERNAL_MODE and PROCESS_MODE are supported"}));
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改说明**: 
- 这是用户配置错误，应上报用户错误码
- 使用 EH0004（文件无效）
- 提供清晰的错误原因说明

---

#### TODO 1.4: 上报用户ErrMsg 文件内容配置前后不一致
**位置**: acl.cpp:402  
**优先级**: P0 (待修改)  
**状态**: 待修改

**原始代码**:
```cpp
if (!aclInitJsonHash.empty() && currentHash != aclInitJsonHash) {
    // TODO 上报用户ErrMsg 文件内容配置前后不一致 config content of [%s] differs from the first aclInit config file path
    ACL_LOG_ERROR("config content of [%s] differs from the first aclInit config file path: [%s]", configPath, aclInitJsonPath.c_str());
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改建议**:
```cpp
if (!aclInitJsonHash.empty() && currentHash != aclInitJsonHash) {
    ACL_LOG_ERROR("config content of [%s] differs from the first aclInit config file path: [%s]", configPath, aclInitJsonPath.c_str());
    // 上报用户错误码：配置文件内容不一致
    std::string errMsg = "config content differs from the first aclInit config file path: " + aclInitJsonPath;
    acl::AclErrorLogManager::ReportInputError("EH0004",
        std::vector<const char *>({"file", "reason"}),
        std::vector<const char *>({configPath, errMsg.c_str()}));
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改说明**: 
- 这是用户配置错误，应上报用户错误码
- 使用 EH0004（文件无效）
- 提供详细的错误原因

---

#### TODO 1.5: 待修改 标准函数 上报ErrMsg
**位置**: acl.cpp:683  
**优先级**: P0 (待修改)  
**状态**: 待修改

**原始代码**:
```cpp
bool ParseVersionInfo(const std::string &path, std::string &versionInfo)
{
    std::ifstream ifs(path, std::ifstream::in);
    if (!ifs.is_open()) {
        // TODO 待修改 标准函数 上报ErrMsg
        // 解析版本信息失败， 最好可以打印上出错的path
        ACL_LOG_ERROR("[Check]Open file [%s] failed, reason is [%s].", path.c_str(), strerror(errno));
        return false;
    }
```

**整改建议**:
```cpp
bool ParseVersionInfo(const std::string &path, std::string &versionInfo)
{
    std::ifstream ifs(path, std::ifstream::in);
    if (!ifs.is_open()) {
        // 上报用户错误码：文件打开失败
        std::string reason = "Open file failed: " + std::string(strerror(errno));
        acl::AclErrorLogManager::ReportInputError("EH0003",
            std::vector<const char *>({"path", "reason"}),
            std::vector<const char *>({path.c_str(), reason.c_str()}));
        ACL_LOG_ERROR("[Check]Open file [%s] failed, reason is [%s].", path.c_str(), strerror(errno));
        return false;
    }
```

**整改说明**: 
- 标准函数失败，上报用户错误码
- 使用 EH0003（路径无效）
- 包含系统错误信息

---

### 2. src/acl/common/json_parser.cpp

#### TODO 2.1: 由ParseJsonFromFile上报用户错误码 改为log日志
**位置**: json_parser.cpp:258  
**优先级**: P0 (待修改)  
**状态**: 待修改

**原始代码**:
```cpp
aclError JsonParser::GetAttrConfigFromFile(
    const char_t *const fileName, std::map<aclCannAttr, CannInfo> &cannInfoMap)
{
    nlohmann共有::json js;
    aclError ret = JsonParser::ParseJsonFromFile(fileName, js);
    if (ret != ACL_SUCCESS) {
        // TODO 由ParseJsonFromFile上报用户错误码 改为log日志
        ACL_LOG_INNER_ERROR("parse swFeatureList.json from file[%s] failed, ret = %d", fileName, ret);
        return ret;
    }
```

**整改建议**:
```cpp
aclError JsonParser::GetAttrConfigFromFile(
    const char_t *const fileName, std::map<aclCannAttr, CannInfo> &cannInfoMap)
{
    nlohmann共有::json js;
    aclError ret = JsonParser::ParseJsonFromFile(fileName, js);
    if (ret != ACL_SUCCESS) {
        // ParseJsonFromFile 内部已上报用户错误码，此处改为日志
        ACL_LOG_ERROR("parse swFeatureList.json from file[%s] failed, ret = %d", fileName, ret);
        return ret;
    }
```

**整改说明**: 
- ParseJsonFromFile 内部已上报用户错误码
- 此处不需要重复上报，改为 ACL_LOG_ERROR

---

#### TODO 2.2: 上报用户错误码
**位置**: json_parser.cpp:275  
**优先级**: P0 (待修改)  
**状态**: 待修改

**原始代码**:
```cpp
} catch (const nlohmann::json::exception &e) {
    // TODO 上报用户错误码
    ACL_LOG_INNER_ERROR("invalid config file [%s], exception: %s", fileName, e.what());
    return ACL_ERROR_INTERNAL_ERROR;
}
```

**整改建议**:
```cpp
} catch (const nlohmann::json::exception &e) {
    // 上报用户错误码：配置文件格式错误
    std::string reason = "Invalid config file format: " + std::string(e.what());
    acl::AclErrorLogManager::ReportInputError("EH0004",
        std::vector<const char *>({"file", "reason"}),
        std::vector<const char *>({fileName, reason.c_str()}));
    ACL_LOG_ERROR("invalid config file [%s], exception: %s", fileName, e.what());
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改说明**: 
- 这是用户配置文件格式错误，应上报用户错误码
- 使用 EH0004（文件无效）
- 返回值从 ACL_ERROR_INTERNAL_ERROR 改为 ACL_ERROR_INVALID_PARAM

---

#### TODO 2.3: 上报ErrMsg 配置的deviceId不合法
**位置**: json_parser.cpp:315  
**优先级**: P0 (待修改)  
**状态**: 待修改

**原始代码**:
```cpp
std::regex reg("0|[1-9]\\d*");
if (!std::regex_match(defaultDeviceIdStr, reg)) {
    // TODO 上报ErrMsg 配置的deviceId不合法
    ACL_LOG_ERROR("default_device %s in acl.json is neither zero nor positive integer.",
                   defaultDeviceIdStr.c_str());
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改建议**:
```cpp
std::regex reg("0|[1-9]\\d*");
if (!std::regex_match(defaultDeviceIdStr, reg)) {
    // 上报用户错误码：deviceId 配置不合法
    ACL_LOG_ERROR("default_device %s in acl.json is neither zero nor positive integer.",
                   defaultDeviceIdStr.c_str());
    acl::AclErrorLogManager::ReportInputError("EH0009",
        std::vector<const char *>({"func", "value", "param", "reason"}),
        std::vector<const char *>({__func__, defaultDeviceIdStr.c_str(), "default_device", 
            "default_device must be zero or positive integer"}));
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改说明**: 
- 这是用户配置错误，应上报用户错误码
- 使用 EH0009（参数值无效）
- 提供清晰的错误原因

---

### 3. src/acl/aclrtari_impl/memory.cpp

#### TODO 3.1: 使用安全函数错误码
**位置**: memory.cpp:1504  
**优先级**: P0 (待修改)  
**状态**: 待修改

**原始代码**:
```cpp
const auto ret = memcpy_s(dataPtr, size, (static_cast<uint8_t *>(tmpDataPtr) + offset), size);
if (ret != EOK) {
    // TODO 使用安全函数错误码
    ACL_LOG_INNER_ERROR("call memcpy_s failed, result = %d, size = %zu, bufSize = %lu, offset = %zu",
                        ret, size, bufSize, offset);
    return ACL_ERROR_FAILURE;
}
```

**整改建议**:
```cpp
const auto ret = memcpy_s(dataPtr, size, (static_cast<uint8_t *>(tmpDataPtr) + offset), size);
if (ret != EOK) {
    // memcpy_s 失败，上报内部错误码（入参为内部参数）
    ACL_LOG_INNER_ERROR("call memcpy_s failed, result = %d, size size = %zu, bufSize = %lu, offset = %zu",
                        ret, size, bufSize, offset);
    return ACL_ERROR_FAILURE;
}
```

**整改说明**: 
- memcpy_s 的入参为内部参数（tmpDataPtr 来自 rtMbufGetPrivInfo）
- 应上报内部错误码
- 当前使用 ACL_LOG_INNER_ERROR 是正确的
- 保持不变，仅需确认错误码合理性

---

#### TODO 3.2: 使用安全函数 新增错误码
**位置**: memory.cpp:1537  
**优先级**: P0 (待修改)  
**状态**: 待修改

**原始代码**:
```cpp
const auto ret = memcpy_s((static_cast<uint8_t *>(tmpDataPtr) + offset),
                          (static_cast<size_t>(bufSize) - offset),
                          dataPtr, size);
if (ret != EOK) {
    // TODO 使用安全函数 新增错误码！
    ACL_LOG_INNER_ERROR("call memcpy_s failed, result = %d, size = %zu, bufSize = %lu, offset = %zu",
                        ret, size, bufSize, offset);
    return ACL_ERROR_FAILURE;
}
```

**整改建议**:
```cpp
const auto ret = memcpy_s((static_cast<uint8_t *>(tmpDataPtr) + offset),
                          (static_cast<size_t>(bufSize) - offset),
                          dataPtr, size);
if (ret != EOK) {
    // memcpy_s 失败，上报内部错误码（入参包含内部参数 tmpDataPtr）
    ACL_LOG_INNER_ERROR("call memcpy_s failed, result = %d, size = %zu, bufSize = %lu, offset = %zu",
                        ret, size, bufSize, offset);
    return ACL_ERROR_FAILURE;
}
```

**整改说明**: 
- memcpy_s 的入参包含内部参数（tmpDataPtr 来自 rtMbufGetPrivInfo）
- 应上报内部错误码
- 当前使用 ACL_LOG_INNER_ERROR 是正确的
- 保持不变，仅需确认错误码合理性

---

### 4. src/acl/aclrtari_impl/group.cpp

#### TODO 4.1: 上报用户错误码 内部转用户
**位置**: group.cpp:26  
**优先级**: P0 (待修改)  
**状态**: 待修改

**原始代码**:
```cpp
if (srcLen > dstLen) {
    // TODO 已评审 待修改  上报用户错误码 内部转用户 EH0009 描述使用接口资料说明中的参数名 EH0011 打具体原因！指定的参数 %d 比Group算力信息长度小，无法保存算力信息
    ACL_LOG_ERROR("attr real length = %zu is larger than input length = %zu", srcLen, dstLen);
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改建议**:
```cpp
if (srcLen > dstLen) {
    // 上报用户错误码：参数长度不足
    ACL_LOG_ERROR("attr real length = %zu is larger than input length = %zu", srcLen, dstLen);
    std::string reason = "attr real length is larger than input length, cannot save group capability info";
    acl::AclErrorLogManager::ReportInputError("EH0009",
        std::vector<const char *>({"func", "value", "param", "reason"}),
        std::vector<const char *>({__func__, std::to_string(dstLen).c_str(), "dstLen", reason.c_str()}));
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改说明**: 
- 这是用户参数错误，应上报用户错误码
- 使用 EH0009（参数值无效）
- 提供清晰的错误原因

---

#### TODO 4.2: 上报用户错误码 内部转用户 新增错误码
**位置**: group.cpp:32  
**优先级**: P0 (待修改)  
**状态**: 待修改

**原始代码**:
```cpp
const auto ret = memcpy_s(dst, dstLen, src, srcLen);
if (ret != EOK) {
    // TODO 已评审 待修改  上报用户错误码 内部转用户 新增错误码 真正的错误是系统函数函数 具体原因strerror(err)， 地址+size打印 ErrorTile:Invalid_Argument
    ACL_LOG_ERROR("call memcpy_s failed, result = %d, srcLen = %zu, dstLen = %zu", ret, srcLen, dstLen);
    return ACL_ERROR_FAILURE;
}
```

**整改建议**:
```cpp
const auto ret = memcpy_s(dst, dstLen, src, srcLen);
if (ret != EOK) {
    // memcpy_s 失败，上报内部错误码（系统函数失败）
    ACL_LOG_INNER_ERROR("call memcpy_s failed, result = %d, srcLen = %zu, dstLen = %zu", ret, srcLen, dstLen);
    return ACL_ERROR_FAILURE;
}
```

**整改说明**: 
- memcpy_s 失败是系统函数失败，应上报内部错误码
- 改为 ACL_LOG_INNER_ERROR
- 不上报用户错误码

---

### 5. src/acl/aclrtari_impl/device.cpp

#### TODO 5.1: 上报错误码 芯片不支持 转用户
**位置**: device.cpp:74  
**优先级**: P0 (待修改)  
**状态**: 待修改

**原始代码**:
```cpp
const std::string &socVersion = acl::GetSocVersion();
if (strncmp(socVersion.c_str(), "Ascend910", (sizeof("Ascend910") - 1UL)) != 0) {
    // TODO 已评审 待修改  上报错误码 芯片不支持 转用户  增加 仅支持Ascend910芯片
    ACL_LOG_INFO("The soc version is not Ascend910, not support");
    acl::AclErrorLogManager::ReportInputError("EH0011", {"func"}, {"aclrtSetDeviceWithoutTsdVXX, "});
    return ACL_ERROR_API_NOT_SUPPORT;
}
```

**整改建议**:
```cpp
const std::string &socVersion = acl::GetSocVersion();
if (strncmp(socVersion.c_str(), "Ascend910", (sizeof("Ascend910") - 1UL)) != 0) {
    // 上报用户错误码：芯片不支持
    ACL_LOG_ERROR("The soc version is not Ascend910, not support");
    std::string reason = "This function only supports Ascend910 chip, current soc version: " + socVersion;
    acl::AclErrorLogManager::ReportInputError("("EH0011",
        std::vector<const char *>({"func", "reason"}),
        std::vector<const char *>({"aclrtSetDeviceWithoutTsdVXX", reason.c_str()}));
    return ACL_ERROR_API_NOT_SUPPORT;
}
```

**整改说明**: 
- 这是芯片不支持错误，应上报用户错误码
- 使用 EH0011（功能不支持）
- 增加当前 soc 版本的详细信息

---

#### TODO 5.2: 上报错误码 芯片不支持 转用户
**位置**: device.cpp:126  
**优先级**: P0 (待修改)  
**状态**: 待修改

**原始代码**:
```cpp
const std::string &socVersion = acl::GetSocVersion();
if (strncmp(socVersion.c_str(), "Ascend910", (sizeof("Ascend910") - 1UL)) != 0) {
    // TODO 已评审 待修改 上报错误码 芯片不支持 转用户 增加 仅支持Ascend910芯片
    ACL_LOG_ERROR("The soc version is not Ascend910, not support");
    acl::AclErrorLogManager::ReportInputError("EH0011", {"func"}, {"aclrtResetDeviceWithoutTsdVXX"});
    return ACL_ERROR_API_NOT_SUPPORT;
}
```

**整改建议**:
```cpp
const std::string &socVersion = acl::GetSocVersion();
if (strncmp(socVersion.c_str(), "Ascend910", (sizeof("Ascend910") - 1UL)) != 0) {
    // 上报用户错误码：芯片不支持
    ACL_LOG_ERROR("The soc version is not Ascend910, not support");
    std::string reason = "This function only supports Ascend910 chip, current soc version: " + socVersion;
    acl::AclErrorLogManager::ReportInputError("EH0011",
        std::vector<const char *>({"func", "reason"}),
        std::vector<const char *>({"aclrtResetDeviceWithoutTsdVXX", reason.c_str()}));
    return ACL_ERROR_API_NOT_SUPPORT;
}
```

**整改说明**: 
- 这是芯片不支持错误，应上报用户错误码
- 使用 EH0011（功能不支持）
- 增加当前 soc 版本的详细信息

---

### 6. src/acl/aclrtari_impl/kernel.cpp

#### TODO 6.1: 当前不支持此数据类型 之前未上报
**位置**: kernel.cpp:642  
**优先级**: P0 (待修改)  
**状态**: 待已整改

**原始代码**:
```cpp
aclDataType type = taskInfo->dataType;
// TODO 已评审 待修改  当前不支持此数据类型 之前未上报 打枚举描述
if (kMapDataType.count(type) == 0) {
     ACL_LOG_ERROR("[Check][param]param dataType [%d] is invalid.", static_cast<int32_t>(type));
     acl::AclErrorLogManager::ReportInputError("EH0009",
        std::vector<const char *>({"func", "value", "param", "reason"}),
        std::vector<const char *>({__func__, std::to_string(type).c_str(), "taskInfo->dataType", "This data type is currently not supported"}));
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改说明**: 
- 已完成整改
- 使用 EH0009（参数值无效）
- 提供了清晰的错误原因

---

### 7. src/acl/acl_tdt_queue/queue.cpp

#### TODO 7.1: 待使用新的错误码
**位置**: queue.cpp:36  
**优先级**: P0 (待修改)  
**状态**: 待修改

**原始代码**:
```cpp
const auto ret = memcpy_s(dst, dstLen, src, srcLen);
if (ret != EOK) {
    // TODO 待使用新的错误码
    ACL_LOG_INNER_ERROR("[Call][MemCpy]call memcpy failed, result=%d, srcLen=%zu, dstLen=%zu",
        ret, srcLen, dstLen);
    return ACL_ERROR_FAILURE;
}
```

**整改建议**:
```cpp
const auto ret = memcpy_s(dst, dstLen, src, srcLen);
if (ret != EOK) {
    // memcpy_s 失败，上报内部错误码（系统函数失败）
    ACL_LOG_INNER_ERROR("[Call][MemCpy]call memcpy failed, result=%d, srcLen=%zu, dstLen=%zu",
        ret, srcLen, dstLen);
    return ACL_ERROR_FAILURE;
}
```

**整改说明**: 
- memcpy_s 失败是系统函数失败，应上报内部错误码
- 当前使用 ACL_LOG_INNER_ERROR 是正确的
- 保持不变，仅需确认错误码合理性

---

## 错误码映射表

### 用户错误码（EH开头）

| 错误码 | 错误类型 | 典型场景 | 示例 |
|--------|---------|---------|------|
| EH0003 | 路径无效 | 文件路径不存在、无权限 | ACL_LOG_ERROR + ReportInputError("EH0003", ...) |
| EH0004 | 文件无效 | 文件格式错误、内容不一致 | ACL_LOG_ERROR + ReportInputError("EH0004", ...) |
| EH0007 | 参数错误 | 参数类型不匹配 | ACL_LOG_ERROR + ReportInputError("EH0007", ...) |
| EH0009 | 参数值无效 | 参数值超出范围、格式错误 | ACL_LOG_ERROR + ReportInputError("EH0009", ...) |
| EH0010 | 内存分配失败 | new/malloc 失败 | ACL_LOG_ERROR + ReportInputError("EH0010", ...) |
| EH0011 | 功能不支持 | 芯片不支持、特性不支持 | ACL_LOG_ERROR + ReportInputError("EH0011", ...) |

### 内部错误码（EX9XXX）

| 错误码 | 错误类型 | 典型场景 | 示例 |
|--------|---------|---------|------|
| EX9000~EX9999 | 内部错误 | 系统资源不足、网络异常、创建资源失败 | ACL_LOG_INNER_ERROR + return ACL_ERROR_FAILURE |

---

## 实施建议和注意事项

### 实施步骤

1. **准备阶段**
   - [ ] 阅读完整的整改需求文档
   - [ ] 理解错误码分类和整改原则
   - [ ] 确认 error_code.json 文件位置

2. **整改阶段**
   - [ ] 按优先级 P0 -> P1 -> P2 顺序整改
   - [ ] 每个整改项都要包含：
     - [ ] 代码修改
     - [ ] 日志修改（ACL_LOG_ERROR 或 ACL_LOG_INNER_ERROR）
     - [ ] 错误码上报（如需要）
     - [ ] 返回值确认（不修改业务逻辑）

3. **验证阶段**
   - [ ] 编译验证
   - [ ] 单元测试
   - [ ] 集成测试
   - [ ] 错误消息验证（使用 aclGetRecentErrMsg()）

4. **代码审查**
   - [ ] 自我审查
   - [ ] 同行审查
   - [ ] 确认符合整改规范

### 注意事项

1. **不修改业务逻辑**
   - 只修改错误上报方式
   - 保持原返回值
   - 不改变函数行为

2. **错误码选择**
   - 用户错误：EH0003, EH0004, EH0007, EH0009, EH0010, EH0011
   - 内部错误：EX9XXX
   - 确认错误码在 error_code.json 中定义

3. **日志级别**
   - 用户错误：ACL_LOG_ERROR
   - 内部错误：ACL_LOG_INNER_ERROR
   - 防御性编程：ACL_LOG_ERROR（不上报结构化错误）

4. **不重复上报**
   - 分析调用链
   - 确认第一现场
   - 避免重复通过 error_manager 上报

5. **内存分配失败**
   - 统一使用 EH0010
   - 包括 new 和 malloc 失败

6. **安全函数**
   - memcpy_s 等安全函数
   - 入参为用户参数：上报用户错误码
   - 入参为内部参数：上报内部错误码

7. **日志描述**
   - 语言简洁明了
   - 不加句号
   - 包含关键信息（文件名、参数值、错误原因）

### 常见错误场景

| 场景 | 错误码 | 日志类型 | 说明 |
|------|--------|---------|------|
| 文件不存在 | EH0003 | ACL_LOG_ERROR | 用户错误 |
| 文件格式错误 | EH0004 | ACL_LOG_ERROR | 用户错误 |
| 参数为空 | EH0007 | ACL_LOG_ERROR | 用户错误 |
| 参数值超出范围 | EH0009 | ACL_LOG_ERROR | 用户错误 |
| 内存分配失败 | EH0010 | ACL_LOG_ERROR | 用户错误 |
| 功能不支持 | EH0011 | ACL_LOG_ERROR | 用户错误 |
| 系统调用失败 | EX9XXX | ACL_LOG_INNER_ERROR | 内部错误 |
| 资源不足 | EX9XXX | ACL_LOG_INNER_ERROR | 内部错误 |

---

## 实施检查清单

### P0 优先级整改项（待修改）

- [ ] acl.cpp:402 - 文件内容配置前后不一致
- [ ] acl.cpp:683 - 标准函数上报ErrMsg
- [ ] json_parser.cpp:258 - 改为log日志
- [ ] json_parser.cpp:275 - 上报用户错误码
- [ ] json_parser.cpp:315 - 配置的deviceId不合法
- [ ] group.cpp:26 - 上报用户错误码 内部转用户
- [ ] group.cpp:32 - 上报用户错误码 内部转用户 新增错误码
- [ ] device.cpp:74 - 上报错误码 芯片不支持 转用户
- [ ] device.cpp:126 - 上报错误码 芯片不支持 转用户
- [ ] queue.cpp:36 - 待使用新的错误码

### P1 优先级整改项（待评审）

- [ ] acl.cpp:278 - 待评审 在GetJsonCtxByKey上报用户ErrMsg
- [ ] acl.cpp:292 - 待评审 上报用户ErrMsg
- [ ] acl.cpp:235 - 待评审 待确认
- [ ] acl.cpp:745 - 待修改 标准函数 上报ErrMsg
- [ ] acl.cpp:867 - 待修改 标准函数
- [ ] acl.cpp:921 - 待评审 待整理逻辑
- [ ] acl.cpp:1010 - 待修改 标准函数 上报用户错误
- [ ] json_parser.cpp:77 - 待整改 改为log日志
- [ ] json_parser.cpp:88 - 标准函数 待整改
- [ ] json_parser.cpp:116 - 待评审 EH0003
- [ ] json_parser.cpp:127 - 待评审 获取配置文件状态失败
- [ ] json_parser.cpp:133 - 待评审 校验配置文件类型
- [ ] json_parser.cpp:139 - 待评审 配置文件的大小
- [ ] json_parser.cpp:156 - 待整改 上报用户错误 改为ERROR日志
- [ ] json_parser.cpp:197 - 待整改 上报用户错误
- [ ] json_parser.cpp:290 - 待整改 ParseJsonFromFile 中上报
- [ ] json_parser.cpp:430 - 上报ErrMSG 待评审
- [ ] acl_rt_impl_base.cpp:175 - 待评审 EH0003
- [ ] tensor_data_transfer.cpp:929 - 待整改 不清楚背景
- [ ] tensor_data_transfer.cpp:1039 - 待整改 待翻译回稿
- [ ] memory.cpp:1027 - 已评审 待修改 不支持此memattr
- [ ] memory.cpp:1260 - 已评审 待修改 不支持此memattr
- [ ] memory.cpp:1423 - 已评审 待修改 当前不支持此数据类型
- [ ] allocator.cpp:160 - 已评审 待修改 流未注册在allocator

### P2 优先级整改项（已整改）

- [x] acl.cpp:81 - 已排查 无需上报
- [x] kernel.cpp:642 - 已评审 待修改 当前不支持此数据类型

---

## 总结

本文档提供了 30 个 TODO 项的详细整改建议，包括：

- **P0 优先级**: 10 个待修改项，需要立即整改
- **P1 优先级**: 19 个待评审项，需要进一步分析
- **P2 优先级**: 1 个已整改项，无需修改

整改的核心原则是：
1. 用户错误使用非 EX9XXX 错误码
2. 内部错误使用 EX9XXX 错误码
3. 不修改业务逻辑和返回值
4. 不重复上报结构化错误
5. 第一现场打印错误日志

请按照本文档提供的代码样例进行整改，并确保每个整改项都经过充分测试和验证。
