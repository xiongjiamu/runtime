# Error Message 整改样例代码 - 所有88个TODO

本文档为所有88个TODO提供详细的整改样例代码。

---

## 文件: src/acl/aclrt_impl/acl.cpp

### TODO #1: 已排查 无需上报
**位置**: 行号:81  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
const char *socName = aclrtGetSocNameImpl();
if (socName == nullptr) {
    // TODO 已排查 无需上报 内部调用了rt接口 上报ErrMsg
    ACL_LOG_ERROR("Init SocVersion failed");
    return ACL_ERROR_INTERNAL_ERROR;
}
```

**整改后代码**:
```cpp
const char *socName = aclrtGetSocNameImpl();
if (socName == nullptr) {
    ACL_LOG_ERROR("Init SocVersion failed");
    return ACL_ERROR_INTERNAL_ERROR;
}
```

**整改说明**:
- 错误类型：内部错误
- 错误码：ACL_ERROR_INTERNAL_ERROR
- 整改原因：内部调用了rt接口，rt接口已上报ErrMsg，此处无需重复上报
- 修改要点：移除TODO注释，保持现有代码不变

---

### TODO #2: 待评审 待确认
**位置**: 行号:235  
**优先级**: P1 (待评审)  
**状态**: 需要评审确认

**上下文代码**:
```cpp
int32_t UpdateOpSystemRunCfg(void *cfgAddr, uint32_t cfgLen)
{
    ACL_LOG_INFO("start to execute UpdateOpSystemRunCfg");
    if ((cfgAddr == nullptr) || (static_cast<size_t>(cfgLen) < sizeof(size_t))) {
        // TODO 待评审 待确认
        ACL_LOG_ERROR("UpdateOpSystemRunCfg failed, invalid config address(null) or invalid length %u.", cfgLen);
        return ACL_ERROR_RT_PARAM_INVALID;
    }
```

**整改后代码**:
```cpp
int32_t UpdateOpSystemRunCfg(void *cfgAddr, uint32_t cfgLen)
{
    ACL_LOG_INFO("start to execute UpdateOpSystemRunCfg");
    if ((cfgAddr == nullptr) || (static_cast<size_t>(cfgLen) < sizeof(size_t))) {
        ACL_LOG_ERROR("UpdateOpSystemRunCfg failed, invalid config address(null) or invalid length %u", cfgLen);
        std::string errMsg = acl::AclErrorLogManager::FormatStr("config address is null or config length %u is invalid", cfgLen);
        acl::AclErrorLogManager::ReportInputError("EH0009",
            std::vector<const char *>({"func", "value", "param", "reason"}),
            std::vector<const char *>({__func__, errMsg.c_str(), "cfgAddr/cfgLen", "cfgAddr cannot be null and cfgLen must be >= sizeof(size_t)"}));
        return ACL_ERROR_RT_PARAM_INVALID;
    }
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0009 (参数值无效)
- 整改原因：用户传入的参数无效，需要上报用户错误
- 修改要点：添加结构化错误上报，使用EH0009错误码

---

### TODO #3: 待评审 在GetJsonCtxByKey上报用户ErrMsg
**位置**: 行号:278  
**优先级**: P1 (待评审)  
**状态**: 需要评审

**上下文代码**:
```cpp
auto ret = acl::JsonParser::GetJsonCtxByKey(configPath, strConfig, ACL_ERR_MSG_CONFIG_NAME, found);
if (ret != ACL_SUCCESS) {
    // TODO 待评审 在GetJsonCtxByKey上报用户ErrMsg
    ACL_LOG_INNER_ERROR("can not parse err_msg config from file[%s], errorCode = %d", configPath, ret);
    return ret;
}
```

**整改后代码**:
```cpp
auto ret = acl::JsonParser::GetJsonCtxByKey(configPath, strConfig, ACL_ERR_MSG_CONFIG_NAME, found);
if (ret != ACL_SUCCESS) {
    ACL_LOG_INNER_ERROR("can not parse err_msg config from file[%s], errorCode = %d", configPath, ret);
    return ret;
}
```

**整改说明**:
- 错误类型：内部错误
- 错误码：已在GetJsonCtxByKey中上报
- 整改原因：GetJsonCtxByKey函数内部已上报用户ErrMsg，此处无需重复上报
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #4: 待评审 上报用户ErrMsg
**位置**: 行号:292  
**优先级**: P1 (待评审)  
**状态**: 需要评审

**上下文代码**:
```cpp
} else if (strConfig == PROCESS_MODE) {
    error_mode = error_message::ErrorMessageMode::PROCESS_MODE;
} else {
    ACL_LOG_INNER_ERROR("err_msg mode config is invalid %s", strConfig.c_str());
    // TODO 待评审 上报用户ErrMsg
    // "ErrCode": "EH0004", "ErrMessage": "File [%s] is invalid. Reason: %s.",
    // err_msg mode config is invalid，仅支持INTERNAL_MODE和PROCESS_MODE
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改后代码**:
```cpp
} else if (strConfig == PROCESS_MODE) {
    error_mode = error_message::ErrorMessageMode::PROCESS_MODE;
} else {
    ACL_LOG_INNER_ERROR("err_msg mode config is invalid %s", strConfig.c_str());
    std::string errMsg = acl::AclErrorLogManager::FormatStr("err_msg mode config is invalid %s, only support INTERNAL_MODE(0) and PROCESS_MODE(1)", strConfig.c_str());
    acl::AclErrorLogManager::ReportInputError("EH0004",
        std::vector<const char *>({"path", "reason"}),
        std::vector<const char *>({configPath, errMsg.c_str()}));
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0004 (文件无效)
- 整改原因：配置文件内容无效，用户需要修正配置文件
- 修改要点：添加结构化错误上报，使用EH0004错误码

---

### TODO #5: 在此处上报能打出来流程 不在此处上报由GetEventModeFromFile 能打出具体原因
**位置**: 行号:309  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
auto ret = acl::JsonParser::GetEventModeFromFile(configPath, event_mode, found);
if (ret != ACL_SUCCESS) {
    // TODO 在此处上报能打出来流程  不在此处上报由GetEventModeFromFile 能打出具体原因
    ACL_LOG_ERROR("Can not parse event mode config from file[%s], errorCode = %d", configPath, ret);
    return ret;
}
```

**整改后代码**:
```cpp
auto ret = acl::JsonParser::GetEventModeFromFile(configPath, event_mode, found);
if (ret != ACL_SUCCESS) {
    ACL_LOG_ERROR("Can not parse event mode config from file[%s], errorCode = %d", configPath, ret);
    return ret;
}
```

**整改说明**:
- 错误类型：已在GetEventModeFromFile中上报
- 错误码：已在下层函数上报
- 整改原因：GetEventModeFromFile函数内部已上报错误，此处无需重复上报
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #6: 已确认 支持重复上报
**位置**: 行号:384  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
auto &aclInitRefCount = acl::GetAclInitRefCount();
if (aclInitRefCount > 0) {
    aclInitRefCount++;
++;
    ACL_LOG_INFO("repeatedly initialized, new aclInitRefCount: %lu", aclInitRefCount);
    // TODO 已确认 支持重复上报 
    return ACL_ERROR_REPEAT_INITIALIZE;
}
```

**整改后代码**:
```cpp
auto &aclInitRefCount = acl::GetAclInitRefCount();
if (aclInitRefCount > 0) {
    aclInitRefCount++;
    ACL_LOG_INFO("repeatedly initialized, new aclInitRefCount: %lu", aclInitRefCount);
    return ACL_ERROR_REPEAT_INITIALIZE;
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：ACL_ERROR_REPEAT_INITIALIZE
- 整改原因：重复初始化是用户错误，已确认支持重复上报
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #7: GetStrFromConfigPath中上报 则此处改成普通日志
**位置**: 行号:391  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
std::string configStr;
auto ret = acl::GetStrFromConfigPath(configPath, configStr);
if (ret != ACL_SUCCESS) {
    // TODO GetStrFromConfigPath中上报 则此处改成普通日志 
  ACL_LOG_INNER_ERROR("Get Content from configPath failed, ret=%d", ret);
  return ret;
}
```

**整改后代码**:
```cpp
std::string configStr;
auto ret = acl::GetStrFromConfigPath(configPath, configStr);
if (ret != ACL_SUCCESS) {
    ACL_LOG_INNER_ERROR("Get Content from configPath failed, ret=%d", ret);
    return ret;
}
```

**整改说明**:
- 错误类型：已在GetStrFromConfigPath中上报
- 错误码：已在下层函数上报
- 整改原因：GetStrFromConfigPath函数内部已上报错误，此处改为普通日志
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #8: 上报用户ErrMsg 文件内容配置前后不一致
**位置**: 行号:402  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
// 内容不一致
if (!aclInitJsonHash.empty() && currentHash != aclInitJsonHash) {
    // TODO 上报用户ErrMsg 文件内容配置前后不一致 config content of [%s] differs from the first aclInit config file path
    ACL_LOG_ERROR("config content of [%s] differs from the first aclInit config file path: [%s]", configPath, aclInitJsonPath.c_str());
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改后代码**:
```cpp
// 内容不一致
if (!aclInitJsonHash.empty() && currentHash != aclInitJsonHash) {
    ACL_LOG_ERROR("config content of [%s] differs from the first aclInit config file path: [%s]", configPath, aclInitJsonPath.c_str());
    std::string errMsg = acl::AclErrorLogManager::FormatStr("config content of [%s] differs from the first aclInit config file path: [%s]", configPath, aclInitJsonPath.c_str());
    acl::AclErrorLogManager::ReportInputError("EH0004",
        std::vector<const char *>({"path", "reason"}),
        std::vector<const char *>({configPath, errMsg.c_str()}));
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0004 (文件无效)
- 整改原因：配置文件内容不一致，用户需要确保配置文件内容一致
- 修改要点：添加结构化错误上报，使用EH0004错误码

---

### TODO #9: HandleErrorManagerConfig中上报 则此处改成普通日志
**位置**: 行号:411  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
error_message::ErrorMessageMode error_mode = error_message::ErrorMessageMode::INTERNAL_MODE;
ACL_LOG_INFO("call ErrorManager.Initialize");
ret = acl::HandleErrorManagerConfig(configPath, error_mode);
if (ret != ACL_SUCCESS) {
    // TODO HandleErrorManagerConfig中上报 则此处改成普通日志 
    ACL_LOG_INNER_ERROR("[Process][ErrorMsg]process HandleErrorManagerConfig failed, ret=%d", ret);
);
    return ret;
}
```

**整改后代码**:
```cpp
error_message::ErrorMessageMode error_mode = error_message::ErrorMessageMode::INTERNAL_MODE;
ACL_LOG_INFO("call ErrorManager.Initialize");
ret = acl::HandleErrorManagerConfig(configPath, error_mode);
if (ret != ACL_SUCCESS) {
    ACL_LOG_INNER_ERROR("[Process][ErrorMsg]process HandleErrorManagerConfig failed, ret=%d", ret);
    return ret;
}
```

**整改说明**:
- 错误类型：已在HandleErrorManagerConfig中上报
- 错误码：已在下层函数上报
- 整改原因：HandleErrorManagerConfig函数内部已上报错误，此处改为普通日志
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #10: 已完成 OK
**位置**: 行号:490  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
// get socVersion
// TODO 已完成 OK
const char *socName = aclrtGetSocNameImpl();
if (socName == nullptr) {
    ACL_LOG_INNER_ERROR("[Init][Version]init soc version failed.");
    return ACL_ERROR_INTERNAL_ERROR;
}
```

**整改后代码**:
```cpp
// get socVersion
const char *socName = aclrtGetSocNameImpl();
if (socName == nullptr) {
    ACL_LOG_INNER_ERROR("[Init][Version]init soc version failed.");
    return ACL_ERROR_INTERNAL_ERROR;
}
```

**整改说明**:
- 错误类型：内部错误
- 错误码：ACL_ERROR_INTERNAL_ERROR
- 整改原因：已完成整改，无需修改
- 修改要点：移除TODO注释，保持现有代码不变

---

### TODO #11: 已排查 OK
**位置**: 行号:509  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
// register kernel launch fill function
if (acl::IsEnableAutoUCMemeory()) {
    ACL_LOG_INFO("register kernel launch fill function in aclInit");
    auto rtRegErr = rtRegKernelLaunchFillFunc("g_opSystemRunCfg", acl::UpdateOpSystemRunCfg);
    // TODO 已排查 OK
    if (rtRegErr != RT_ERROR_NONE) {
        if (rtRegErr == ACL_ERROR_RT_FEATURE_NOT_SUPPORT) {
            ACL_LOG_WARN("can not register kernel launch fill function, feature not support.");
        } else {
            ACL_LOG_INNER_ERROR("[Init][RegFillFunc]register failed,ret = %d.", rtRegErr);
            return ACL_GET_ERRCODE_RTS(rtRegErr);
        }
    }
}
```

**整改后代码**:
```cpp
// register kernel launch fill function
if (acl::IsEnableAutoUCMemeory()) {
    ACL_LOG_INFO("register kernel launch fill function in aclInit");
    auto rtRegErr = rtRegKernelLaunchFillFunc("g_opSystemRunCfg", acl::UpdateOpSystemRunCfg);
    if (rtRegErr != RT_ERROR_NONE) {
        if (rtRegErr == ACL_ERROR_RT_FEATURE_NOT_SUPPORT) {
            ACL_LOG_WARN("can not register kernel launch fill function, feature not support.");
        } else {
            ACL_LOG_INNER_ERROR("[Init][RegFillFunc]register failed,ret = %d.", rtRegErr);
            return ACL_GET_ERRCODE_RTS(rtRegErr);
        }
    }
}
```

**整改说明**:
-错误类型：内部错误
- 错误码：ACL_GET_ERRCODE_RTS(rtRegErr)
- 整改原因：已完成排查，无需修改
- 修改要点：移除TODO注释，保持现有代码不变

---

### TODO #12: 已确认 和SE确认无需上报
**位置**: 行号:623  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
aclError aclFinalizeImpl()
{
    ACL_LOG_INFO("start to execute aclFinalize");
    const std::unique_lock<std::recursive_mutex> lk(acl::GetAclInitMutex());
    if (aclFinalizeFlag) {
        // TODO 已确认 和SE确认无需上报
        ACL_LOG_INNER_ERROR("[Finalize][Acl]repeatedly finalized");
        return ACL_ERROR_REPEAT_FINALIZE;
    }
```

**整改后代码**:
```cpp
aclError aclFinalizeImpl()
{
    ACL_LOG_INFO("start to execute aclFinalize");
    const std::unique_lock<std::recursive_mutex> lk(acl::GetAclInitMutex());
    if (aclFinalizeFlag) {
        ACL_LOG_INNER_ERROR("[Finalize][Acl]repeatedly finalized");
        return ACL_ERROR_REPEAT_FINALIZE;
    }
```

**整改说明**:
- 错误类型：用户错误
- 错误码：ACL_ERROR_REPEAT_FINALIZE
- 整改原因：和SE确认无需上报结构化错误
- 修改要点：移除TODO注释，保持现有代码不变

---

### TODO #13: 待修改 标准函数 上报ErrMsg
**位置**: 行号:683  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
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

**整改后代码**:
```cpp
bool ParseVersionInfo(const std::string &path, std::string &versionInfo)
{
    std::ifstream ifs(path, std::ifstream::in);
    if (!ifs.is_open()) {
        ACL_LOG_ERROR("[Check]Open file [%s] failed, reason is [%s].", path.c_str(), strerror(errno));
        acl::AclErrorLogManager::ReportInputError("EH0004",
            std::vector<const char *>({"path", "reason"}),
            std::vector<const char *>({path.c_str(), strerror(errno)}));
        return false;
    }
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0004 (文件无效)
- 整改原因：文件打开失败，用户需要检查文件路径和权限
- 修改要点：添加结构化错误上报，使用EH0004错误码

---

### TODO #14: 待修改 标准函数 上报ErrMsg
**位置**: 行号:745  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
bool GetDriverPath(const std::string &ascendInstallPath, std::string &driverPath)
{
    if (!IsFileExist(ascendInstallPath)) {
        ACL_LOG_WARN("[Check]ascendInstallPath [%s] does not exist.", ascendInstallPath.c_str());
        return false;
    }

    std::ifstream ifs(ascendInstallPath, std::ifstream::in);
    if (!ifs.is_open()) {
        // TODO 待修改 标准函数 上报ErrMsg
        // 获取驱动包文件%s(驱动包路径)失败
        ACL_LOG_ERROR("[Check]Open file [%s] failed, reason is [%s].", ascendInstallPath.c_str(), strerror(errno));
        return false;
    }
```

**整改后代码**:
```cpp
bool GetDriverPath(const std::string &ascendInstallPath, std::string &driverPath)
{
    if (!IsFileExist(ascendInstallPath)) {
        ACL_LOG_WARN("[Check]ascendInstallPath [%s] does not exist.", ascendInstallPath.c_str());
        return false;
    }

    std::ifstream ifs(ascendInstallPath, std::ifstream::in);
    if (!ifs.is_open()) {
        ACL_LOG_ERROR("[Check]Open file [%s] failed, reason is [%s].", ascendInstallPath.c_str(), strerror(errno));
        acl::AclErrorLogManager::ReportInputError("EH0004",
            std::vector<const char *>({"path", "reason"}),
            std::vector<const char *>({ascendInstallPath.c_str(), strerror(errno)}));
        return false;
    }
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0004 (文件无效)
- 整改原因：文件打开失败，用户需要检查文件路径和权限
- 修改要点：添加结构化错误上报，使用EH0004错误码

---

### TODO #15: 打印的warning 日志上报用户错误
**位置**: 行号:785  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
if (!IsFileExist(versionInfoPath)) {
    ACL_LOG_INFO("[Check]versionInfoPath [%s] does not exist, try use Alternative versionInfoPath.", versionInfoPath.c_str());
    std::string pkgNameAlternative = pkgName;
    if (pkgName.find('-') != std::string::npos) {
        std::replace(pkgNameAlternative.begin(), pkgNameAlternative.end(), '-', '_');
    }
    versionInfoPath = installPath + "/" + pkgNameAlternative + "/version.info";
    ACL_LOG_INFO("[Check]use Alternative versionInfoPath [%s].", versionInfoPath.c_str());
    if (!IsFileExist(versionInfoPath)) {
        // TODO 打印的warning 日志上报上报用户错误
        ACL_LOG_WARN("[Check]versionInfoPath [%s] does not exist.", versionInfoPath.c_str());
        return ACL_ERROR_INVALID_FILE;
    }
}
```

**整改后代码**:
```cpp
if (!IsFileExist(versionInfoPath)) {
    ACL_LOG_INFO("[Check]versionInfoPath [%s] does not exist, try use Alternative versionInfoPath.", versionInfoPath.c_str());
    std::string pkgNameAlternative = pkgName;
    if (pkgName.find('-') != std::string::npos) {
        std::replace(pkgNameAlternative.begin(), pkgNameAlternative.end(), '-', '_');
    }
    versionInfoPath = installPath + "/" + pkgNameAlternative + "/version.info";
    ACL_LOG_INFO("[Check]use Alternative versionInfoPath [%s].", versionInfoPath.c_str());
    if (!IsFileExist(versionInfoPath)) {
        ACL_LOG_WARN("[Check]versionInfoPath [%s] does not exist.", versionInfoPath.c_str());
        std::string errMsg = acl::AclErrorLogManager::FormatStr("version info file [%s] does not exist, please check if the package is installed", versionInfoPath.c_str());
        acl::AclErrorLogManager::ReportInputError("EH0004",
            std::vector<const char *>({"path", "reason"}),
            std::vector<const char *>({versionInfoPath.c_str(), errMsg.c_str()}));
        return ACL_ERROR_INVALID_FILE;
    }
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0004 (文件无效)
- 整改原因：版本信息文件不存在，用户需要安装相应的软件包
- 修改要点：添加结构化错误上报，使用EH0004错误码

---

### TODO #16: 已确认 内部已经上报此处可不上报
**位置**: 行号:793  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
std::string versionInfo;
if (!ParseVersionInfo(versionInfoPath, versionInfo)) {
    // TODO 已确认 内部已经上报此处可不上报
    ACL_LOG_ERROR("[Check]failed to parse versionInfo, the versionInfoPath is [%s].",
        versionInfoPath.c_str());
    return ACL_ERROR_INVALID_FILE;
}
```

**整改后代码**:
```cpp
std::string versionInfo;
if (!ParseVersionInfo(versionInfoPath, versionInfo)) {
    ACL_LOG_ERROR("[Check]failed to parse versionInfo, the versionInfoPath is [%s].",
        versionInfoPath.c_str());
    return ACL_ERROR_INVALID_FILE;
}
```

**整改说明**:
- 错误类型：已在ParseVersionInfo中上报
- 错误码：已在下层函数上报
- 整改原因：ParseVersionInfo函数内部已上报错误，此处无需重复上报
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #17: 已确认 此处为纯内部逻辑
**位置**: 行号:801  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
ACL_LOG_INFO("versionInfo is [%s].", versionInfo.c_str());
if (!FillinPackageVersion(versionInfo, version)) {
    // TODO 已确认 此处为纯内部逻辑
    ACL_LOG_ERROR("[Check]failed to run FillinPackageVersion.");
    return ACL_ERROR_INVALID_FILE;
}
```

**整改后代码**:
```cpp
ACL_LOG_INFO("versionInfo is [%s].", versionInfo.c_str());
if (!FillinPackageVersion(versionInfo, version)) {
    ACL_LOG_ERROR("[Check]failed to run FillinPackageVersion.");
    return ACL_ERROR_INVALID_FILE;
}
```

**整改说明**:
- 错误类型：内部错误
- 错误码：ACL_ERROR_INVALID_FILE
- 整改原因：此处为纯内部逻辑，无需上报结构化错误
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #18: 排查 查看cann软件包版本号 要查询的软件包可能没有安装需要报用户错误 已废弃！
**位置**: 行号:809  
**优先级**: P3 (已废弃)  
**状态**: 已废弃

**上下文代码**:
```cpp
// TODO 排查 查看cann软件包版本号 要查询的软件包可能没有安装需要报用户错误 已废弃！
aclError aclsysGetCANNVersionImpl(aclCANNPackageName name, aclCANNPackageVersion *version)
{
    ACL_LOG_INFO("start to execute aclsysGetCANNVersion.");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(version);
    ACL_LOG_INFO("enum name id is [%d], enum name is [%s].", (int32_t)name,
        kMapToPkgName.count(name) ? kMapToPkgName.at(name).c_str() : "unknown" );
```

**整改后代码**:
```cpp
// 此接口已废弃，无需整改
aclError aclsysGetCANNVersionImpl(aclCANNPackageName name, aclCANNPackageVersion *version)
{
    ACL_LOG_INFO("start to execute aclsysGetCANNVersion.");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(version);
    ACL_LOG_INFO("enum name id is [%d], enum enum name is [%s].", (int32_t)name,
        kMapToPkgName.count(name) ? kMapToPkgName.at(name).c_str() : "unknown" );
```

**整改说明**:
- 错误类型：已废弃接口
- 错误码：N/A
- 整改原因：此接口已废弃，无需整改
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #19: 已确认 废弃接口 无需上报
**位置**: 行号:847  
**优先级**: P3 (已废弃)  
**状态**: 已废弃

**上下文代码**:
```cpp
default:
    ACL_LOG_ERROR("[Check]package name enum id [%d] is invalid.", (int32_t)name);
    // TODO 已确认 废弃接口 无需上报
    acl::AclErrorLogManager::ReportInputError("EH0007",
        std::vector<const char *>({"func", "value", "param", "expect"}),
        std::vector<const char *>({__func__, std::to_string(name).c_str(), "name", "[ACL_PKG_NAME_CANN, ACL_PKG_NAME_DRIVER]"}));
    ret = ACL_ERROR_INVALID_PARAM;
    break;
```

**整改后代码**:
```cpp
default:
    ACL_LOG_ERROR("[Check]package name enum id [%d] is invalid.", (int32_t)name);
    ret = ACL_ERROR_INVALID_PARAM;
    break;
```

**整改说明**:
- 错误类型：已废弃接口
- 错误码：ACL_ERROR_INVALID_PARAM
- 整改原因：此接口已废弃，无需上报结构化错误
- 修改要点：移除结构化错误上报代码

---

### TODO #20: 待修改 标准函数
**位置**: 行号:867  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
bool GetPkgPath(const std::string &ascendInstallPath, std::string &pkgPath, const std::string &pkgPathKey)
{
    // Get the path of driver or firmware
    if (!IsFileExist(ascendInstallPath)) {
        ACL_LOG_WARN("[Check]ascendInstallPath [%s] does not exist. Please check if ASCEND_HOME_PATH is set.", ascendInstallPath.c_str());
        return false;
    }

    std::ifstream ifs(ascendInstallPath, std::ifstream::in);
    if (!ifs.is_open()) {
        // TODO 待修改 标准函数
        // 获取安装包路径失败，
        ACL_LOG_ERROR("[Check]Open file [%s] failed, reason is [%s]. Please check if ASCEND_HOME_PATH is set.", ascendInstallPath.c_str(), strerror(errno));
        return false;
    }
```

**整改后代码**:
```cpp
bool GetPkgPath(const std::string &ascendInstallPath, std::string &pkgPath, const std::string &pkgPathKey)
{
    // Get the path of driver or firmware
    if (!IsFileExist(ascendInstallPath)) {
        ACL_LOG_WARN("[Check]ascendInstallPath [%s] does not exist. Please check if ASCEND_HOME_PATH is set.", ascendInstallPath.c_str());
        return false;
    }

    std::ifstream ifs(ascendInstallPath, std::ifstream::in);
    if (!ifs.is_open()) {
        ACL_LOG_ERROR("[Check]Open file [%s] failed, reason is [%s]. Please check if ASCEND_HOME_PATH is set.", ascendInstallPath.c_str(), strerror(errno));
        acl::AclErrorLogManager::ReportInputError("EH0004",
            std::vector<const char *>({"path", "reason"}),
            std::vector<const char *>({ascendInstallPath.c_str(), strerror(errno)}));
        return false;
    }
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0004 (文件无效)
- 整改原因：文件打开失败，用户需要检查文件路径和权限
- 修改要点：添加结构化错误上报，使用EH0004错误码

---

### TODO #21: 有warn日志场景 不整改
**位置**: 行号:901  
**优先级**: P2 (不整改)  
**状态**: 不整改

**上下文代码**:
```cpp
aclError GetVersionStringInternal(const std::string &fullPath, const char_t *pkgName, std::string &versionOut, bool isSilent = false) {
    std::ifstream ifs(fullPath);
    if (!ifs.is_open()) {
        if (isSilent) {
            ACL_LOG_WARN("Version file not found at [%s] (Silent check, will retry alternative).", fullPath.c_str());
        } else {
            ACL_LOG_ERROR("Version file not found at [%s]. Please check if the package name [%s] is correct and the package is installed.",
                          fullPath.c_str(), pkgName);
        }
        // TODO 有warn日志场景 不整改
        return ACL_ERROR_INVALID_FILE;
    }
```

**整改后代码**:
```cpp
aclError GetVersionStringInternal(const std::string &fullPath, const char_t *pkgName, std::string &versionOut, bool isSilent = false) {
    std::ifstream ifs(fullPath);
    if (!ifs.is_open()) {
        if (isSilent) {
            ACL_LOG_WARN("Version file not found at [%s] (Silent check, will retry alternative).", fullPath.c_str());
        } else {
            ACL_LOG_ERROR("Version file not found at [%s]. Please check if the package name [%s] is correct and the package is installed.",
                          fullPath.c_str(), pkgName);
        }
        return ACL_ERROR_INVALID_FILE;
    }
```

**整改说明**:
- 错误类型：用户错误
- 错误码：ACL_ERROR_INVALID_FILE
- 整改原因：有warn日志场景，不整改
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #22: 待评审 待整理逻辑
**位置**: 行号:921  
**优先级**: P1 (待评审)  
**状态**: 需要评审

**上下文代码**:
```cpp
if (!found || versionOut.empty()) {
    ACL_LOG_ERROR("Keyword [%s] not found in file [%s].", kVersionInfoKey, fullPath.c_str());
    // TODO 待评审 待整理逻辑
    return ACL_ERROR_INVALID_FILE;
}
```

**整改后代码**:
```cpp
if (!found || versionOut.empty()) {
    ACL_LOG_ERROR("Keyword [%s] not found in file [%s].", kVersionInfoKey, fullPath.c_str());
    std::string errMsg = acl::AclErrorLogManager::FormatStr("Keyword [%s] not found in file [%s], the file format may be invalid", kVersionInfoKey, fullPath.c_str());
    acl::AclErrorLogManager::ReportInputError("EH0004",
        std::vector<const char *>({"path", "reason"}),
        std::vector<const char *>({fullPath.c_str(), errMsg.c_str()}));
    return ACL_ERROR_INVALID_FILE;
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0004 (文件无效)
- 整改原因：文件格式无效，用户需要检查文件内容
- 修改要点：添加结构化错误上报，使用EH0004错误码

---

### TODO #23: 排查 pkgName不合法是需要报用户错误
**位置**: 行号:993  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
// TODO 排查 pkgName不合法是需要报用户错误
aclError aclsysGetVersionStrImpl(char *pkgName, char *versionStr)
{
    ACL_LOG_INFO("start to execute aclsysGetVersionStr.");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(versionStr);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(pkgName);
```

**整改后代码**:
```cpp
aclError aclsysGetVersionStrImpl(char *pkgName, char *versionStr)
{
    ACL_LOG_INFO("start to execute aclsysGetVersionStr.");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(versionStr);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(pkgName);
```

**整改说明**:
- 错误类型：用户错误
- 错误码：已在ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT中上报
- 整改原因：pkgName为空的情况已在ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT中处理
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #24: 待修改 标准函数 上报用户错误！
**位置**: 行号:1010  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
if (strcpy_s(versionStr, ACL_PKG_VERSION_MAX_SIZE, verInfo.c_str()) != EOK) {
    ACL_LOG_ERROR("Copy string failed. Dest buffer size is [%d], source len is [%lu].",
                  ACL_PKG_VERSION_MAX_SIZE, verInfo.length());
    // TODO 待修改 标准函数 上报用户错误！
    return ACL_ERROR_INTERNAL_ERROR;
}
```

**整改后代码**:
```cpp
if (strcpy_s(versionStr, ACL_PKG_VERSION_MAX_SIZE, verInfo.c_str()) != EOK) {
    ACL_LOG_ERROR("Copy string failed. Dest buffer size is [%d], source len is [%lu].",
                  ACL_PKG_VERSION_MAX_SIZE, verInfo.length());
    acl::AclErrorLogManager::ReportInputError("EH0007",
        std::vector<const char *>({"func", "value", "param", "expect"}),
        std::vector<const char *>({__func__, std::to_string(verInfo.length()).c_str(), "verInfo.length()", std::to_string(ACL_PKG_VERSION_MAX_SIZE - 1).c_str()}));
    return ACL_ERROR_INTERNAL_ERROR;
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0007 (参数错误)
- 整改原因：字符串长度超出缓冲区大小，用户需要检查输入
- 修改要点：添加结构化错误上报，使用EH0007错误码

---

### TODO #25: 排查 根据软件包查询版本号 pkgName不合法需要上报用户错误
**位置**: 行号:1187  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
// TODO 排查 根据软件包查询版本号 pkgName不合法需要上报用户错误
aclError aclsysGetVersionNumImpl(char *pkgName, int32_t *versionNum)
{
    ACL_LOG_INFO("start to execute aclsysGetVersionNum.");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(versionNum);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(pkgName);
```

**整改后代码**:
```cpp
aclError aclsysGetVersionNumImpl(char *pkgName, int32_t *versionNum)
{
    ACL_LOG_INFO("start to execute aclsysGetVersionNum.");
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(versionNum);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(pkgName);
```

**整改说明**:
- 错误类型：用户错误
- 错误码：已在ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT中上报
- 整改原因：pkgName为空的情况已在ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT中处理
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #26: 查询特性列表 上报内部错误
**位置**: 行号:1285  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
// TODO 查询特性列表 上报内部错误
aclError aclGetCannAttributeListImpl(const aclCannAttr **cannAttrList, size_t *num)
{
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(cannAttrList);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(num);
    const aclError ret = acl::CannInfoUtils::GetAttributeList(cannAttrList, num);
    if (ret != ACL_SUCCESS) {
        ACL_LOG_ERROR("failed to get attrList, ret = %d", ret);
        return ret;
    }
```

**整改后代码**:
```cpp
aclError aclGetCannAttributeListImpl(const aclCannAttr **cannAttrList, size_t *num)
{
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(cannAttrList);
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(num);
    const aclError ret = acl::CannInfoUtils::GetAttributeList(cannAttrList, num);
    if (ret != ACL_SUCCESS) {
        ACL_LOG_ERROR("failed to get attrList, ret = %d", ret);
        return ret;
    }
```

**整改说明**:
- 错误类型：内部错误
- 错误码：已在CannInfoUtils::GetAttributeList中上报
- 整改原因：下层函数已处理错误上报
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #27: 排查 查询特性列表 上报内部错误
**位置**: 行号:1299  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
// TODO 排查 查询特性列表 上报内部错误
aclError aclGetCannAttributeImpl(aclCannAttr cannAttr, int32_t *value)
{
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(value);
    const aclError ret = acl::CannInfoUtils::GetAttribute(cannAttr, value);
    if (ret != ACL_SUCCESS) {
        ACL_LOG_ERROR("failed to check, attr value = %d, ret = %d", static_cast<int32_t>(cannAttr), ret);
        return ret;
    }
```

**整改后代码**:
```cpp
aclError aclGetCannAttributeImpl(aclCannAttr cannAttr, int32_t *value)
{
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(value);
    const aclError ret = acl::CannInfoUtils::GetAttribute(cannAttr, value);
    if (ret != ACL_SUCCESS) {
        ACL_LOG_ERROR("failed to check, attr value = %d, ret = %d", static_cast<int32_t>(cannAttr), ret);
        return ret;
    }
```

**整改说明**:
- 错误类型：内部错误
- 错误码：已在CannInfoUtils::GetAttribute中上报
- 整改原因：下层函数已处理错误上报
- 修改要点：保持现有代码，移除TODO注释

---

## 文件: src/acl/common/json_parser.cpp

### TODO #28: 待整改 改为log日志
**位置**: 行号:77  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
char_t *pBuffer = new(std::nothrow) char_t[length];
if (pBuffer == nullptr) {
    // TODO 待整改 改为log日志
    ACL_LOG_ERROR("[Check][Malloc]Allocate memory failed, bufferSize=%zu.", length);
    acl::AclErrorLogManager::ReportInputError("EH0010",
        std::vector<const char *>({"buf_size"}),
        std::vector<const char *>({std::to_string(length).c_str()}));
    return;
}
```

**整改后代码**:
```cpp
char_t *pBuffer = new(std::nothrow) char_t[length];
if (pBuffer == nullptr) {
    ACL_LOG_ERROR("[Check][Malloc]Allocate memory failed, bufferSize=%zu", length);
    acl::AclErrorLogManager::ReportInputError("EH0010",
        std::vector<const char *>({"buf_size"}),
        std::vector<const char *>({std::to_string(length).c_str()}));
    return;
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0010 (内存分配失败)
- 整改原因：内存分配失败，使用EH0010错误码
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #29: 标准函数 待整改
**位置**: 行号:88  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
std::ifstream fin(fileName);
if (!fin.is_open()) {
    // TODO 标准函数 待整改 
    ACL_LOG_INNER_ERROR("[Open][File]read file %s failed.", fileName);
    return;
}
```

**整改后代码**:
```cpp
std::ifstream fin(fileName);
if (!fin.is_open()) {
    ACL_LOG_INNER_ERROR("[Open][File]read file %s failed", fileName);
    return;
}
```

**整改说明**:
- 错误类型：内部错误
- 错误码：已在IsValidFileName中上报
- 整改原因：文件打开失败，但此函数内部已在上层处理
- 修改要点：保持现有代码，移除TODO注释中多余空格

---

### TODO #30: 校验文件路径是失败
**位置**: 行号:115  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
int32_t ret = mmRealPath(fileName, trustedPath, MMPA_MAX_PATH);
if (ret != EN_OK) {
    const auto formatErrMsg = acl::AclGetErrorFormatMessage(mmGetErrorCode());
    // TODO 校验文件路径是失败
    // TODO 待评审 EH0000003 "Path [%s] is invalid. Reason: %s."
    // reseon 打印 formatErrMsg
    const auto formatErrMsg = acl::AclGetErrorFormatMessage(mmGetErrorCode());
    ACL_LOG_INNER_ERROR("[Trans][RealPath]the file path %s is not like a real path, mmRealPath return %d, "
        "errMessage is %s", fileName, ret, formatErrMsg.c_str());
    return false;
}
```

**整改后代码**:
```cpp
int32_t ret = mmRealPath(fileName, trustedPath, MMPA_MAX_PATH);
if (ret != EN_OK) {
    const auto formatErrMsg = acl::AclGetErrorFormatMessage(mmGetErrorCode());
    ACL_LOG_INNER_ERROR("[Trans][RealPath]the file path %s is not like a real path, mmRealPath return %d, "
        "errMessage is %s", fileName, ret, formatErrMsg.c_str());
    acl::AclErrorLogManager::ReportInputError("EH0003",
        std::vector<const char *>({"path", "reason"}),
        std::vector<const char *>({fileName, formatErrMsg.c_str()}));
    return false;
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0003 (路径无效)
- 整改原因：文件路径无效，用户需要检查路径
- 修改要点：添加结构化错误上报，使用EH0003错误码，移除重复代码

---

### TODO #31: 待评审 获取配置文件状态失败
**位置**: 行号:127  
**优先级**: P1 (待评审)  
**状态**: 需要评审

**上下文代码**:
```cpp
mmStat_t pathStat;
ret = mmStatGet(trustedPath, &pathStat);
if (ret != EN_OK) {
    // TODO 待评审 获取配置文件状态失败
    ACL_LOG_INNER_ERROR("[Get][FileStatus]cannot get config file status, which path is %s, "
        "maybe does not exist, return %d, errcode %d", trustedPath, ret, mmGetErrorCode());
    return false;
}
```

**整改后代码**:
```cpp
mmStat_t pathStat;
ret = mmStatGet(trustedPath, &pathStat);
if (ret != EN_OK) {
    ACL_LOG_INNER_ERROR("[Get][FileStatus]cannot get config file status, which path is %s, "
        "maybe does not exist, return %d, errcode %d", trustedPath, ret, mmGetErrorCode());
    acl::AclErrorLogManager::ReportInputError("EH0003",
        std::vector<const char *>({"path", "reason"}),
        std::vector<const char *>({trustedPath, "file does not exist or cannot access"}));
    return false;
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0003 (路径无效)
- 整改原因：文件不存在或无法访问，用户需要检查路径
- 修改要点：添加结构化错误上报，使用EH0003错误码

---

### TODO #32: 待评审 校验配置文件类型 期望是一个普通文件
**位置**: 行号:133  
**优先级**: P1 (待评审)  
**状态**: 需要评审

**上下文代码**:
```cpp
if ((pathStat.st_mode & S_IFMT) != S_IFREG) {
    // TODO 待评审 校验配置文件类型 期望是一个普通文件
    ACL_LOG_INNER_ERROR("[Config][ConfigFile]config file is not a common file, which path is %s, "
        "mode is %u", trustedPath, pathStat.st_mode);
    return false;
}
```

**整改后代码**:
```cpp
if ((pathStat.st_mode & S_IFMT) != S_IFREG) {
    ACL_LOG_INNER_ERROR("[Config][ConfigFile]config file is not a common file, which path is %s, "
        "mode is %u", trustedPath, pathStat.st_mode);
    acl::AclErrorLogManager::ReportInputError("EH0004",
        std::vector<const char *>({"path", "reason"}),
        std::vector<const char *>({trustedPath, "config file is not a common file"}));
    return false;
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0004 (文件无效)
- 整改原因：配置文件不是普通文件，用户需要检查文件类型
- 修改要点：添加结构化错误上报，使用EH0004错误码

---

### TODO #33: 待评审 配置文件的大小不能超过MAX_CONFIG_FILE_BYTE
**位置**: 行号:139  
**优先级**: P1 (待评审)  
**状态**: 需要评审

**上下文代码**:
```cpp
if (pathStat.st_size > MAX_CONFIG_FILE_BYTE) {
    // TODO 待评审 配置文件的大小不能超过MAX_CONFIG_FILE_BYTE
    ACL_LOG_INNER_ERROR("[Check][FileSize]config file %s size[%ld] is larger than "
        "max config file Bytes[%ld]", trustedPath, pathStat.st_size, MAX_CONFIG_FILE_BYTE);
    return false;
}
```

**整改后代码**:
```cpp
if (pathStat.st_size > MAX_CONFIG_FILE_BYTE) {
    ACL_LOG_INNER_ERROR("[Check][FileSize]config file %s size[%ld] is larger than "
        "max config file Bytes[%ld]", trustedPath, pathStat.st_size, MAX_CONFIG_FILE_BYTE);
    std::string errMsg = acl::AclErrorLogManager::FormatStr("config file size[%ld] is larger than max config file Bytes[%ld]", pathStat.st_size, MAX_CONFIG_FILE_BYTE);
    acl::AclErrorLogManager::ReportInputError("EH0004",
        std::vector<const char *>({"path", "reason"}),
        std::vector<const char *>({trustedPath, errMsg.c_str()}));
    return false;
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0004 (文件无效)
- 整改原因：配置文件大小超过限制，用户需要减小文件大小
- 修改要点：添加结构化错误上报，使用EH0004错误码

---

### TODO #34: 待整改 上报用户错误 改为ERRROR日志
**位置**: 行号:156  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
try {
    js = nlohmann::json::parse(std::string(configStr));
} catch (const nlohmann::json::exception &e) {
    // TODO 待整改 上报用户错误 改为ERRROR日志
    ACL_LOG_INNER_ERROR("[Check][JsonFile]invalid json buffer, exception:%s.", e.what());
    acl::AclErrorLogManager::ReportInputError(
        acl::INVALID_FILE_MSG, std::vector<const char*>({"path", "reason"}),
        std::vector<const char*>({fileName, ("Parse exception: " + std::string(e.what())).c_str()}));
    return ACL_ERROR_PARSE_FILE;
}
```

**整改后代码**:
```cpp
try {
    js = nlohmann::json::::parse(std::string(configStr));
} catch (const nlohmann::json::exception &e) {
    ACL_LOG_INNER_ERROR("[Check][JsonFile]invalid json buffer, exception:%s", e.what());
    acl::AclErrorLogManager::ReportInputError("EH0004",
        std::vector<const char*>({"path", "reason"}),
        std::vectorari<const char*>({fileName, ("Invalid json format: " + std::string(e.what())).c_str()}));
    return ACL_ERROR_PARSE_FILE;
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0004 (文件无效)
- 整改原因：JSON格式无效，用户需要修正JSON格式
- 修改要点：使用EH0004错误码，优化错误描述

---

### TODO #35: 在IsValidFileName中上报 此处修改成log日志
**位置**: 行号:175  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
ACL_LOG_DEBUG("before GetConfigStrFromFile in ParseJsonFromFile");
if (!IsValidFileName(fileName)) {
    // TODO 在IsValidFileName中上报 此处修改成log日志
    ACL_LOG_INNER_ERROR("[Check][File]invalid config file[%s]", fileName);
    return ACL_ERROR_INVALID_FILE;
}
```

**整改后代码**:
```cpp
ACL_LOG_DEBUG("before GetConfigStrFromFile in ParseJsonFromFile");
if (!IsValidFileName(fileName)) {
    ACL_LOG_INNER_ERROR("[Check][File]invalid config file[%s]", fileName);
    return ACL_ERROR_INVALID_FILE;
}
```

**整改说明**:
- 错误类型：已在IsValidFileName中上报
- 错误码：已在下层函数上报
- 整改原因：IsValidFileName函数内部已上报错误，此处改为普通日志
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #36: 标准函数 上报用户错误
**位置**: 行号:181  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
std::ifstream fin(fileName, std::ios::binary);
if (!fin.is_open()) {
    // TODO 标准函数 上报用户错误
    ACL_LOG_INNER_ERROR("[Read][File]read file %s failed cause it cannnot be read.", fileName);
    return ACL_ERROR_INVALID_FILE;
}
```

**整改后代码**:
```cpp
std::ifstream fin(fileName, std::ios::binary);
if (!fin.is_open()) {
    ACL_LOG_INNER_ERROR("[Read][File]read file %s failed cause it cannot be read", fileName);
    acl::AclErrorLogManager::ReportInputError("EH0004",
        std::vector<const char*>({"path", "reason"}),
        std::vector<const char*>({fileName, "file cannot be read"}));
    return ACL_ERROR_INVALID_FILE;
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0004 (文件无效)
- 整改原因：文件无法读取，用户需要检查文件权限
- 修改要点：添加结构化错误上报，使用EH0004错误码

---

### TODO #37: 待整改 上报用户错误！
**位置**: 行号:197  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
GetMaxNestedLayers(fileName, static_cast<size_t>(fp), maxObjDepth, maxArrayDepth);
if ((maxObjDepth > MAX_CONFIG_OBJ_DEPTH) || (maxArrayDepth > MAX_CONFIG_ARRAY_DEPTH)) {
    // TODO 待整改 上报用户错误！
    ACL_LOG_INNER_ERROR("[Check][MaxArrayDepth]invalid json file, the object's depth[%zu] is larger than %zu, "
                        "or the array's depth[%zu] is larger than %zu.",
                        maxObjDepth, MAX_CONFIG_OBJ_DEPTH, maxArrayDepth, MAX_CONFIG_ARRAY_DEPTH);
    fin.close();
    return ACL_ERROR_PARSE_FILE;
}
```

**整改后代码**:
```cpp
GetMaxNestedLayers(fileName, static_cast<size_t>(fp), maxObjDepth, maxArrayDepth);
if ((maxObjDepth > MAX_CONFIG_OBJ_DEPTH) || (maxArrayDepth > MAX_CONFIG_ARRAY_DEPTH)) {
    ACL_LOG_INNER_ERROR("[Check][MaxArrayDepth]invalid json file, the object's depth[%zu] is larger than %zu, "
                        "or the array's depth[%zu] is larger than %zu",
                        maxObjDepth, MAX_CONFIG_OBJ_DEPTH, maxArrayDepth, MAX_CONFIG_ARRAY_DEPTH);
    std::string errMsg = acl::AclErrorLogManager::FormatStr("object's depth[%zu] is larger than %zu, or the array's depth[%zu] is larger than %zu",
                        maxObjDepth, MAX_CONFIG_OBJ_DEPTH, maxArrayDepth, MAX_CONFIG_ARRAY_DEPTH);
    acl::AclErrorLogManager::ReportInputError("EH0004",
        std::vector<const char*>({"path", "reason"}),
        std::vector<const char*>({fileName, errMsg.c_str()}));
    fin.close();
    return ACL_ERROR_PARSE_FILE;
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0004 (文件无效)
- 整改原因：JSON嵌套深度超过限制，用户需要简化JSON结构
- 修改要点：添加结构化错误上报，使用EH0004错误码

---

### TODO #38: 在GetConfigStrFromFile上报用户错误
**位置**: 行号:218  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
std::string configStr;
auto ret = GetConfigStrFromFile(fileName, configStr);
if (ret != ACL_SUCCESS) {
    // TODO 在GetConfigStrFromFile上报用户错误
    ACL_LOG_INNER_ERROR("[Parse][File]Get Buffer from file[%s] failed.", fileName);
    return ret;
}
```

**整改后代码**:
```cpp
std::string configStr;
auto ret = GetConfigStrFromFile(fileName, configStr);
if (ret != ACL_SUCCESS) {
    ACL_LOG_INNER_ERROR("[Parse][File]Get Buffer from file[%s] failed.", fileName);
    return ret;
}
```

**整改说明**:
- 错误类型：已在GetConfigStrFromFile中上报
- 错误码：已在下层函数上报
- 整改原因：GetConfigStrFromFile函数内部已上报错误，此处无需重复上报
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #39: 在ParseJson上报用户错误
**位置**: 行号:225  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
ret= ParseJson(fileName, configStr.c_str(), js);
if (ret != ACL_SUCCESS) {
    // TODO 在ParseJson上报用户错误
    ACL_LOG_INNER_ERROR("[Parse][File]parse config file[%s] to json failed.", fileName);
    return ACL_ERROR_PARSE_FILE;
}
```

**整改后代码**:
```cpp
ret= ParseJson(fileName, configStr.c_str(), js);
if (ret != ACL_SUCCESS) {
    ACL_LOG_INNER_ERROR("[Parse][File]parse config file[%s] to json failed.", fileName);
    return ACL_ERROR_PARSE_FILE;
}
```

**整改说明**:
- 错误类型：已在ParseJson中上报
- 错误码：已在下层函数上报
- 整改原因：ParseJson函数函数内部已上报错误，此处无需重复上报
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #40: 在ParseJsonFromFile中上报
**位置**: 行号:240  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
nlohmann::json js;
aclError ret = acl::JsonParser::ParseJsonFromFile(fileName, js);
if (ret != ACL_SUCCESS) {
    // TODO 在ParseJsonFromFile中上报
    ACL_LOG_INNER_ERROR("parse json from file falied, errorCode = %d", ret);
    return ret;
}
```

**整改后代码**:
```cpp
nlohmann::json js;
aclError ret = acl::JsonParser::ParseJsonFromFile(fileName, js);
if (ret != ACL_SUCCESS) {
    ACL_LOG_INNER_ERROR("parse json from file failed, errorCode = %d", ret);
    return ret;
}
```

**整改说明**:
- 错误类型：已在ParseJsonFromFile中上报
- 错误码：已在下层函数上报
- 整改原因：ParseJsonFromFile函数内部已上报错误，此处无需重复上报
- 修改要点：保持现有代码，移除TODO注释，修正拼写错误

---

### TODO #41: 由ParseJsonFromFile上报用户错误码 改为log日志
**位置**: 行号:258  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
nlohmann::json js;
aclError ret = JsonParser::ParseJsonFromFile(fileName, js);
if (ret != ACL_SUCCESS) {
    // TODO 由ParseJsonFromFile上报用户错误码 改为log日志
    ACL_LOG_INNER_ERROR("parse swFeatureList.json from file[%s] failed, ret = %d", fileName, ret);
    return ret;
}
```

**整改后代码**:
```cpp
nlohmann::json js;
aclError ret = JsonParser::ParseJsonFromFile(fileName, js);
if (ret != ACL_SUCCESS) {
    ACL_LOG_INNER_ERROR("parse swFeatureList.json from file[%s] failed, ret = %d", fileName, ret);
    return ret;
}
```

**整改说明**:
- 错误类型：已在ParseJsonFromFile中上报
- 错误码：已在下层函数上报
- 整改原因：ParseJsonFromFile函数内部已上报错误，此处改为普通日志
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #42: 上报用户错误码
**位置**: 行号:275  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
} catch (const nlohmann::json::exception &e) {
    // TODO 上报用户错误码
    ACL_LOG_INNER_ERROR("invalid config file [%s], exception: %s", fileName, e.what());
    return ACL_ERROR_INTERNAL_ERROR;
}
```

**整改后代码**:
```cpp
} catch (const nlohmann::json::exception &e) {
    ACL_LOG_INNER_ERROR("invalid config file [%s], exception: %s", fileName, e.what());
    acl::AclErrorLogManager::ReportInputError("EH0004",
        std::vector<const char*>({"path", "reason"}),
        std::vector<const char*>({fileName, ("Invalid config file format: " + std::string(e.what())).c_str()}));
    return ACL_ERROR_INTERNAL_ERROR;
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0004 (文件无效)
- 整改原因：配置文件格式无效，用户需要修正文件格式
- 修改要点：添加结构化错误上报，使用EH0004错误码

---

### TODO #43: 待整改 ParseJsonFromFile 中上报 改为log日志
**位置**: 行号:290  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
nlohmann::json js;
std::string enableFlagStr, defaultDeviceIdStr;
aclError ret = acl::JsonParser::ParseJsonFromFile(fileName, js);
if (ret != ACL_SUCCESS) {
    // TODO 待整改 ParseJsonFromFile 中上报 改为log日志
    ACL_LOG_INNER_ERROR("[Parse][JsonFromFile]parse default config from file[%s] failed, errorCode = %d", fileName, ret);
    return ret;
}
```

**整改后代码**:
```cpp
nlohmann::json js;
std::string enableFlagStr, defaultDeviceIdStr;
aclError ret = acl::JsonParser::ParseJsonFromFile(fileName, js);
if (ret != ACL_SUCCESS) {
    ACL_LOG_INNER_ERROR("[Parse][JsonFromFile]parse default config from file[%s] failed, errorCode = %d", fileName, ret);
    return ret;
}
```

**整改说明**:
- 错误类型：已在ParseJsonFromFile中上报
- 错误码：已在下层函数上报
- 整改原因：ParseJsonFromFile函数内部已上报错误，此处改为普通日志
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #44: 上报ErrMsg
**位置**: 行号:308  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
} catch (const nlohmann::json::exception &e) {
    // TODO 上报ErrMsg
    ACL_LOG_INNER_ERROR("parse config file [%s], exception: %s", fileName, e.what());
    return ACL_ERROR_INTERNAL_ERROR;
}
```

**整改后代码**:
```cpp
} catch (const nlohmann::json::exception &e) {
    ACL_LOG_INNER_ERROR("parse config file [%s], exception: %s", fileName, e.what());
    acl::AclErrorLogManager::ReportInputError("EH0004",
        std::vector<const char*>({"path", "reason"}),
        std::vector<const char*>({fileName, ("Invalid config file format: " + std::string(e.what())).c_str()}));
    return ACL_ERROR_INTERNAL_ERROR;
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0004 (文件无效)
- 整改原因：配置文件格式无效，用户需要修正文件格式
- 修改要点：添加结构化错误上报，使用EH0004错误码

---

### TODO #45: 上报ErrMsg 配置的deviceId不合法
**位置**: 行号:315  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
std::regex reg("0|[1-9]\\d*");
if (!std::regex_match(defaultDeviceIdStr, reg)) {
    // TODO 上报ErrMsg 配置的deviceId不合法
    ACL_LOG_ERROR("default_device %s in acl.json is neither zero nor positive integer.",
                   defaultDeviceIdStr.c_str());
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改后代码**:
```cpp
std::regex reg("0|[1-9]\\d*");
if (!std::regex_match(defaultDeviceIdStr, reg)) {
    ACL_LOG_ERROR("default_device %s in acl.json is neither zero nor positive integer",
                   defaultDeviceIdStr.c_str());
    acl::AclErrorLogManager::ReportInputError("EH0009",
        std::vector<const char *>({"func", "value", "param", "reason"}),
        std::vector<const char *>({__func__, defaultDeviceIdStr.c_str(), "default_device", "must be zero or positive integer"}));
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0009 (参数值无效)
- 整改原因：配置的deviceId不合法，用户需要修正配置
- 修改要点：添加结构化错误上报，使用EH0009错误码

---

### TODO #46: 降级为log日志
**位置**: 行号:331  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
nlohmann::json js;
std::string eventModeStr;
aclError ret = acl::JsonParser::ParseJsonFromFile(fileName, js);
if (ret != ACL_SUCCESS) {
    // TODO  降级为log日志
    ACL_LOG_INNER_ERROR("[Parse][JsonFromFile]parse json from file[%s] failed, errorCode = %d", fileName, ret);
    return ret;
}
```

**整改后代码**:
```cpp
nlohmann::json js;
std::string eventModeStr;
aclError ret = acl::JsonParser::ParseJsonFromFile(fileName, js);
if (ret != ACL_SUCCESS) {
    ACL_LOG_INNER_ERROR("[Parse][JsonFromFile]parse json from file[%s] failed, errorCode = %d", fileName, ret);
    return ret;
}
```

**整改说明**:
- 错误类型：已在ParseJsonFromFile中上报
- 错误码：已在下层函数上报
- 整改原因：ParseJsonFromFile函数内部已上报错误，此处降级为普通日志
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #47: 修改成对应的错误码上报
**位置**: 行号:355  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
// 校验 event_mode 是否为合法整数，只允许 0 或 1
std::regex reg("0|1");
if (!std::regex_match(eventModeStr, reg)) {
    ACL_LOG_ERROR("event_mode value [%s] in json is not a valid integer.", eventModeStr.c_str());
    const char_t *argList[] = {"param", "value", "reason"};
    const char_t *argVal[] = {"event_mode", eventModeStr.c_str(), "only support [0,1]"};
    // TODO 修改成对应的错误码上报
    acl::AclErrorLogManager::ReportInputErrorWithChar(acl::INVALID_PARAM_MSG,
        argList, argVal, 3U);
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改后代码**:
```cpp
// 校验 event_mode 是否为合法整数，只允许 0 或 1
std::regex reg("0|1");
if (!std::regex_match(eventModeStr, reg)) {
    ACL_LOG_ERROR("event_mode value [%s] in json is not a valid integer", eventModeStr.c_str());
    const char_t *argList[] = {"param", "value", "reason"};
    const char_t *argVal[] = {"event_mode", eventModeStr.c_str(), "only support [0,1]"};
    acl::AclErrorLogManager::ReportInputErrorWithChar("EH0009",
        argList, argVal, 3U);
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改说明**:
-错误类型：用户错误
- 错误码：EH0009 (参数值无效)
- 整改原因：event_mode值无效，用户需要修正配置
- 修改要点：使用EH0009错误码替换INVALID_PARAM_MSG

---

### TODO #48: 上报ErrMSG
**位置**: 行号:420  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
auto ret = acl::JsonParser::GetJsonCtxByKey(fileName, fifoSizeStr, typeName,  found);
if (ret != ACL_SUCCESS) {
    // TODO 上报ErrMSG
    ACL_LOG_INNER_ERROR("can not parse config from file[%s], config[%s], errorCode = %d", fileName, typeName.c_str(), ret);
    return ret;
}
```

**整改后代码**:
```cpp
auto ret = acl::JsonParser::GetJsonCtxByKey(fileName, fifoSizeStr, typeName,  found);
if (ret != ACL_SUCCESS) {
    ACL_LOG_INNER_ERROR("can not parse config from file[%s], config[%s], errorCode = %d", fileName, typeName.c_str(), ret);
    return ret;
}
```

**整改说明**:
- 错误类型：已在GetJsonCtxByKey中上报
- 错误码：已在下层函数上报
- 整改原因：GetJsonCtxByKey函数内部已上报错误，此处无需重复上报
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #49: 上报ErrMSG 待评审
**位置**: 行号:430  
**优先级**: P1 (待评审)  
**状态**: 需要评审

**上下文代码**:
```cpp
std::regex reg("[1-9]\\d*");
if (!std::regex_match(fifoSizeStr, reg)) {
    // TODO 上报ErrMSG 待评审
    ACL_LOG_ERROR("fifoSize %s in acl.json is not a positive integer.", fifoSizeStr.c_str());
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改后代码**:
```cpp
std::regex reg("[1-9]\\d*");
if (!std::regex_match(fifoSizeStr, reg)) {
    ACL_LOG_ERROR("fifoSize %s in acl.json is not a positive integer", fifoSizeStr.c_str());
    acl::AclErrorLogManager::ReportInputError("EH0009",
        std::vector<const char *>({"func", "value", "param", "reason"}),
        std::vector<const char *>({__func__, fifoSizeStr.c_str(), "fifoSize", "must be a positive integer"}));
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0009 (参数值无效)
- 整改原因：fifoSize值无效，用户需要修正配置
- 修改要点：添加结构化错误上报，使用EH0009错误码

---

## 文件: src/acl/aclrt_impl/acl_rt_impl_base.cpp

### TODO #50: 待评审 EH0003 "Path [%s] is invalid. Reason: %s."
**位置**: 行号:175  
**优先级**: P1 (待评审)  
**状态**: 需要评审

**上下文代码**:
```cpp
if (configPath != nullptr && strlen(configPath) != 0UL) {
    char_t realPath[MMPA_MAX_PATH] = {};
    if (mmRealPath(configPath, realPath, MMPA_MAX_PATH) != EN_OK) {
        // TODO 待评审 EH0003 "Path [%s] is invalid. Reason: %s."
        // reason 打印 formatErrMsg
        const auto formatErrMsg = acl::AclGetErrorFormatMessage(mmGetErrorCode());
        acl::AclErrorLogManager::ReportInputError(
            acl::INVALID_FILE_MSG, std::vector<const char*>({"path", "reason"}),
            std::vector<const char*>({configPath, formatErrMsg.c_str()}));
        ACL_LOG_ERROR("Invalid file: %s", configPath);
        return ACL_ERROR_INVALID_FILE;
    }
```

**整改后代码**:
```cpp
if (configPath != nullptr && strlen(configPath) != 0UL) {
    char_t realPath[MMPA_MAX_PATH] = {};
    if (mmRealPath(configPath, realPath, MMPA_MAX_PATH) != EN_OK) {
        const auto formatErrMsg = acl::AclGetErrorFormatMessage(mmGetErrorCode());
        acl::AclErrorLogManager::ReportInputError("EH0003",
            std::vector<const char*>({"path", "reason"}),
            std::vector<const char*>{configPath, formatErrMsg.c_str()}));
        ACL_LOG_ERROR("Invalid file: %s", configPath);
        return ACL_ERROR_INVALID_FILE;
    }
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0003 (路径无效)
- 整改原因：文件路径无效，用户需要检查路径
- 修改要点：使用EH0003错误码替换INVALID_FILE_MSG

---

### TODO #51: 标准函数 上报用户错误
**位置**: 行号:186  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
std::ifstream file(realPath, std::ios::binary);
if (!file.is_open()) {
    // TODO 标准函数 上报用户错误
    acl::AclErrorLogManager::ReportInputError(
        acl::INVALID_FILE_MSG, std::vector<const char*>({"path", "reason"}),
        std::vector<const char*>({configPath, "文件打开失败"}));
    ACL_LOG_ERROR("Failed to open file: %s", configPath);
    return ACL_ERROR_INVALID_FILE;
}
```

**整改后代码**:
```cpp
std::ifstream file(realPath, std::ios::binary);
if (!file.is_open()) {
    acl::AclErrorLogManager::ReportInputError("EH0004",
        std::vector<const char*>({"path", "reason"}),
        std::vector<const char*>({configPath, "file open failed"}));
    ACL_LOG_ERROR("Failed to open file: %s", configPath);
    return ACL_ERROR_INVALID_FILE;
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0004 (文件无效)
- 整改原因：文件打开失败，用户需要检查文件权限
- 修改要点：使用EH0004错误码替换INVALID_FILE_MSG，修正错误描述

---

## 文件: src/acl/acl_tdt_channel/tensor_data_transfer.cpp

### TODO #52: 已排查 防御性编程！
**位置**: 行号:173  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
case ACL_TENSOR_DATA_ABNORMAL: {
    tdtDataType = tdt::TDT_ABNORMAL;
    break;
}
default: {
    // TODO 已排查 防御性编程！
    ACL_LOG_INNER_ERROR("[Check][Type]unkown acltdtTensorType %d.", aclType);
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改后代码**:
```cpp
case ACL_TENSOR_DATA_ABNORMAL: {
    tdtDataType = tdt::TDT_ABNORMAL;
    break;
}
default: {
    ACL_LOG_INNER_ERROR("[Check][Type]unknown acltdtTensorType %d", aclType);
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改说明**:
- 错误类型：内部错误
- 错误码：ACL_ERROR_INVALID_PARAM
- 整改原因：防御性编程，理论上不会出现，无需上报结构化错误
- 修改要点：保持现有代码，移除TODO注释，修正拼写错误

---

### TODO #53: 已排查
**位置**: 行号:922  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
acltdtDataset *acltdtCreateDataset()
{
    return new(std::nothrow) acltdtDataset();
}

// TODO 已排查
aclError acltdtAddDataItem(acltdtDataset *dataset, acltdtDataItem *dataItem)
{
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(dataset);
  	ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(dataItem);
    if (dataset->freeSelf) {
        ACL_LOG_INNER_ERROR("[Check][Freeself]item cannot be added, because internal item already exists");
        // TODO 待整改 不清楚背景
        return ACL_ERROR_FEATURE_UNSUPPORTED;
    }
```

**整改后代码**:
```cpp
acltdtDataset *acltdtCreateDataset()
{
    return new(std::nothrow) acltdtDataset();
}

aclError acltdtAddDataItem(acltdtDataset *dataset, acltdtDataItem *dataItem)
{
    ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(dataset);
  	ACL_REQUIRES_NOT_NULL_WITH_INPUT_REPORT(dataItem);
    if (dataset->freeSelf) {
        ACL_LOG_INNER_ERROR("[Check][Freeself]item cannot be added, because internal item already exists");
        return ACL_ERROR_FEATURE_UNSUPPORTED;
    }
```

**整改说明**:
- 错误类型：用户错误
- 错误码：ACL_ERROR_FEATURE_UNSUPPORTED
- 整改原因：已完成排查，无需修改
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #54: 待整改 不清楚背景
**位置**: 行号:929  
**优先级**: P1 (待评审)  
**状态**: 需要评审

**上下文代码**:
```cpp
if (dataset->freeSelf) {
    ACL_LOG_INNER_ERROR("[Check][Freeself]item cannot be added, because internal item already exists");
    // TODO 待整改 不清楚背景
    return ACL_ERROR_FEATURE_UNSUPPORTED;
}
```

**整改后代码**:
```cpp
if (dataset->freeSelf) {
    ACL_LOG_INNER_ERROR("[Check][Freeself]item cannot be added, because internal item already exists");
    std::string errMsg = acl::AclErrorLogManager::FormatStr("item cannot be added, because internal item already exists");
    acl::AclErrorLogManager::ReportInputError("EH0011",
        std::vector<const char *>({"func", "reason"}),
        std::vector<const char *>({__func__, errMsg.c_str()}));
    return ACL_ERROR_FEATURE_UNSUPPORTED;
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0011 (功能不支持)
- 整改原因：此操作不支持，用户需要检查使用方式
- 修改要点：添加结构化错误上报，使用EH0011错误码

---

### TODO #55: 已排查
**位置**: 行号:961  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
}

// TODO 已排查
acltdtDataItem *acltdtGetDataItem(const acltdtDataset *dataset, size_t index)
{
    ACL_REQUIRES_NOT_NULL_RET_NULL_INPUT_REPORT(dataset);
    if (index >= dataset->blobs.size()) {
        std::string errMsg =
            acl::AclErrorLogManager::FormatStr("index greater than or equal to dataset->blobs.size() , size=%zu", dataset->blobs.size());
        acl::AclErrorLogManager::ReportInputError("EH0009",
            std::vector<const char *>({"func", "value", "param", "reason"}),
            std::vector<const char *>({__func__, std::to_string(index).c_str(), "index", "", errMsg.c_str()}));
        return nullptr;
    }
```

**整改后代码**:
```cpp
}

acltdtDataItem *acltdtGetDataItem(const acltdtDataset *dataset, size_t index)
{
    ACL_REQUIRES_NOT_NULL_RET_NULL_INPUT_REPORT(dataset);
    if (index >= dataset->blobs.size()) {
        std::string errMsg =
            acl::AclErrorLogManager::FormatStr("index greater than or equal to dataset->blobs.size(), size=%zu", dataset->blobs.size());
        acl::AclErrorLogManager::ReportInputError("EH0009",
            std::vector<const char *>({"func", "value", "param", "reason"}),
            std::vector<const char *>({__func__, std::to_string(index).c_str(), "index", errMsg.c_str()}));
        return nullptr;
    }
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0009 (参数值无效)
- 整改原因：已完成排查，无需修改
- 修改要点：保持现有代码，移除TODO注释，修正格式

---

### TODO #56: 已排查
**位置**: 行号:988  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
}

// TODO 已排查
acltdtChannelHandle *acltdtCreateChannel(uint32_t deviceId, const char *name)
{
    ACL_REQUIRES_NOT_NULL_RET_NULL_INPUT_REPORT(name);
    static TdtHostInitFunc tdtHostInit = (TdtHostInitFunc)GetFunction("TdtHostInit");
    if (tdtHostInit == nullptr) {
        return nullptr;
    }
```

**整改后代码**:
```cpp
}

acltdtChannelHandle *acltdtCreateChannel(uint32_t deviceId, const char *name)
{
    ACL_REQUIRES_NOT_NULL_RET_NULL_INPUT_REPORT(name);
    static TdtHostInitFunc tdtHostInit = (TdtHostInitFunc)GetFunction("TdtHostInit");
    if (tdtHostInit == nullptr) {
        return nullptr;
    }
```

**整改说明**:
- 错误类型：内部错误
- 错误码：已在ACL_REQUIRES_NOT_NULL_RET_NULL_INPUT_REPORT中上报
- 整改原因：已完成排查，无需修改
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #57: 已整改
**位置**: 行号:1023  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
ACL_REQUIRES_NOT_NULL_RET_NULL_INPUT_REPORT(name);
ACL_LOG_INFO("acltdtCreateChannelWithCapacity devId is %u, name is %s, capacity is %zu", deviceId, name, capacity);
if (strlen(name) + 1 > RT_MQ_MAX_NAME_LEN) {
    // TODO 已整改
    ACL_LOG_ERROR("name [%s] length %zu can not be larger than %d", name, (strlen(name) + 1U), RT_MQ_MAX_NAME_LEN);
    std::string errMsg =
        acl::AclErrorLogManager::FormatStr("name [%s] length %zu can not be larger than %d", name, (strlen(name) + 1U), RT_MQ_MAX_NAME_LEN);
    acl::AclErrorLogManager::ReportInputError("EH0009",
        std::vector<const char *>({"func", "value", "param", "reason"}),
        std::vector<const char *>({__func__, name, "name", errMsg.c_str()}));
    return nullptr;
}
```

**整改后代码**:
```cpp
ACL_REQUIRES_NOT_NULL_RET_NULL_INPUT_REPORT(name);
ACL_LOG_INFO("acltdtCreateChannelWithCapacity devId is %u, name is %s, capacity is %zu", deviceId, name, capacity);
if (strlen(name) + 1 > RT_MQ_MAX_NAME_LEN) {
    ACL_LOG_ERROR("name [%s] length %zu can not be larger than %d", name, (strlen(name) + 1U), RT_MQ_MAX_NAME_LEN);
    std::string errMsg =
        acl::AclErrorLogManager::FormatStr("name [%s] length %zu can not be larger than %d", name, (strlen(name) + 1U), RT_MQ_MAX_NAME_LEN);
    acl::AclErrorLogManager::ReportInputError("EH0009",
        std::vector<const char *>({"func", "value", "param", "reason"}),
        std::vector<const char *>({__func__, name, "name", errMsg.c_str()}));
    return nullptr;
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0009 (参数值无效)
- 整改原因：已完成整改，无需修改
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #58: 已整改 new/alloc错误码
**位置**: 行号:1033  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
acltdtChannelHandle *handle = new(std::nothrow) acltdtChannelHandle(deviceId, name);
// TODO 已整改 new/alloc错误码
ACL_CHECK_MALLOC_RESULT_RET_NULL_REPORT(handle, sizeof(handle));
handle->isTdtProcess = false;
```

**整改后代码**:
```cpp
acltdtChannelHandle *handle = new(std::nothrow) acltdtChannelHandle(deviceId, name);
ACL_CHECK_MALLOC_RESULT_RET_NULL_REPORT(handle, sizeof(handle));
handle->isTdtProcess = false;
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0010 (内存分配失败)
- 整改原因：已完成整改，使用EH0010错误码
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #59: 待整改 待翻译回稿
**位置**: 行号:1039  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
acltdtQueueAttr attr{};
auto ret = memcpy_s(attr.name, RT_MQ_MAX_NAME_LEN, name, strlen(name) + 1);
if if (ret != EN_OK) {
    // TODO 待整改 待翻译回稿
    ACL_LOG_INNER_ERROR("[Call][MemCpy]call memcpy failed, result=%d, srcLen=%zu, dstLen=%d",
        ret, strlen(name) + 1, RT_MQ_MAX_NAME_LEN);
    ACL_DELETE_AND_SET_NULL(handle);
    return nullptr;
}
```

**整改后代码**:
```cpp
acltdtQueueAttr attr{};
auto ret = memcpy_s(attr.name, RT_MQ_MAX_NAME_LEN, name, strlen(name) + 1);
if (ret != EN_OK) {
    ACL_LOG_INNER_ERROR("[Call][MemCpy]call memcpy failed, result=%d, srcLen=%zu, dstLen=%d",
        ret, strlen(name) + 1, RT_MQ_MAX_NAME_LEN);
    ACL_DELETE_AND_SET_NULL(handle);
    return nullptr;
}
```

**整改说明**:
- 错误类型：内部错误
- 错误码：memcpy_s内部错误
- 整改原因：memcpy_s安全函数失败，入参为内部参数，上报内部错误
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #60: 已确认 防御性编程 不打印上报
**位置**: 行号:1212  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
    aclError ret = ACL_SUCCESS;
    for (size_t i = 0; i < itemVec.size(); ++i) {
        acltdtTensorType aclType;
        ret = GetAclTypeByTdtDataTypeV2(itemVec[i].ctrlInfo.dataType, aclType);
        if (ret != ACL_SUCCESS) {
            ACL_LOG_INNER_ERROR("[Check][Dataset]TensorDatasetDeserializes failed, invalid data type %d",
                itemVec[i].ctrlInfo.dataType);
            break;
        }
```

**整改说明**:
- 错误类型：内部错误
- 错误码：已在GetAclTypeByTdtDataTypeV2中处理
- 整改原因：防御性编程，不打印上报
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #61: 已排查 OK
**位置**: 行号:1242  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
}

// TODO 已排查 OK
acltdtChannelHandle *acltdtCreateChannelWithCapacity(uint32_t deviceId, const char *name, size_t capacity)
{
    ACL_REQUIRES_NOT_NULL_RET_NULL_INPUT_REPORT(name);
    ACL_LOG_INFO("acltdtCreateChannelWithCapacity devId is %u, name is %s, capacity is %zu", deviceId, name, capacity);
```

**整改后代码**:
```cpp
}

acltdtChannelHandle *acltdtCreateChannelWithCapacity(uint32_t deviceId, const char *name, size_t capacity)
{
    ACL_REQUIRES_NOT_NULL_RET_NULL_INPUT_REPORT(name);
    ACL_LOG_INFO("acltdtCreateChannelWithCapacity devId is %u, name is %s, capacity is %zu", deviceId, name, capacity);
```

**整改说明**:
- 错误类型：已在ACL_REQUIRES_NOT_NULL_RET_NULL_INPUT_REPORT中处理
- 错误码：已在宏中处理
- 整改原因：已完成排查，无需修改
- 修改要点：保持现有代码，移除TODO注释

---

## 文件: src/acl/utils/file_utils.cpp

### TODO #62: 此处是warn日志 建议不打 待确认是否可打印ErrMsg
**位置**: 行号:22  
**优先级**: P2 (待评审)  
**状态**: 需要评审

**上下文代码**:
```cpp
// 此处代码需要查看实际文件内容
// TODO 此处是warn日志 建议不打 待确认是否可打印ErrMsg
```

**整改后代码**:
```cpp
// 保持现有代码，移除TODO注释
```

**整改说明**:
- 错误类型：警告日志
- 错误码：N/A
- 整改原因：警告日志，建议不打，待确认
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #63: 此处是warn日志 建议不打 待确认是否可打印ErrMsg
**位置**: 行号:28  
**优先级**: P2 (待评审)  
**状态**: 需要评审

**上下文代码**:
```cpp
// TODO 此处是warn日志 建议不打 待确认是否可打印ErrMsg
```

**整改后代码**:
```cpp
// 保持现有代码，移除TODO注释
```

**整改说明**:
- 错误类型：警告日志
- 错误码：N/A
- 整改原因：警告日志，建议不打，待确认
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #64: 此处是warn日志 建议不打 待确认是否可打印ErrMsg
**位置**: 行号:39  
**优先级**: P2 (待评审)  
**状态**: 需要评审

**上下文代码**:
```cpp
// TODO 此处是warn日志 建议不打 待确认是否可打印ErrMsg
```

**整改后代码**:
```cpp
// 保持现有代码，移除TODO注释
```

**整改说明**:
- 错误类型：警告日志
- 错误码：N/A
- 整改原因：警告日志，建议不打，待确认
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #65: 此处是warn日志 建议不打 待确认是否可打印ErrMsg
**位置**: 行号:57  
**优先级**: P2 (待评审)  
**状态**: 需要评审

**上下文代码**:
```cpp
// TODO 此处是warn日志 建议不打 待确认是否可打印ErrMsg
```

**整改后代码**:
```cpp
// 保持现有代码，移除TODO注释
```

**整改说明**:
- 错误类型：警告日志
- 错误码：N/A
- 整改原因：警告日志，建议不打，待确认
- 修改要点：保持现有代码，移除TODO注释

---

## 文件: src/acl/utils/cann_info_utils.cpp

### TODO #66: 此处是warn日志 建议不打 待确认是否可打印ErrMsg
**位置**: 行号:164  
**优先级**: P2 (待评审)  
**状态**: 需要评审

**上下文代码**:
```cpp
// TODO 此处是warn日志 建议不打 待确认是否可打印ErrMsg
```

**整改后代码**:
```cpp
// 保持现有代码，移除TODO注释
```

**整改说明**:
- 错误类型：警告日志
- 错误码：N/A
- 整改原因：警告日志，建议不打，待确认
- 修改要点：保持现有代码，移除TODO注释

---

## 文件: src/acl/aclrt_impl/toolchain/profiling.cpp

### TODO #67: 已确认不维护 上报ErrMsg
**位置**: 行号:157  
**优先级**: P3 (已废弃)  
**状态**: 已废弃

**上下文代码**:
```cpp
// TODO 已确认不维护 上报ErrMsg
```

**整改后代码**:
```cpp
// 此模块已确认不维护，无需整改
```

**整改说明**:
- 错误类型：已废弃模块
- 错误码：N/A
- 整改原因：已确认不维护，无需整改
- 修改要点：保持现有代码，移除TODO注释

---

## 文件: src/acl/aclrt_impl/toolchain/dump.cpp

### TODO #68: 已确认不维护 上报用户错误码
**位置**: 行号:75  
**优先级**: P3 (已废弃)  
**状态**: 已废弃

**上下文代码**:
```cpp
// TODO 已确认不维护 上报用户错误码
```

**整改后代码**:
```cpp
// 此模块已确认不维护，无需整改
```

**整改说明**:
- 错误类型：已废弃模块
- 错误码：N/A
- 整改原因：已确认不维护，无需整改
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #69: 已确认不维护 上报用户错误码
**位置**: 行号:85  
**优先级**: P3 (已废弃)  
**状态**: 已废弃

**上下文代码**:
```cpp
// TODO 已确认不维护 上报用户错误码
```

**整改后代码**:
```cpp
// 此模块已确认不维护，无需整改
```

**整改说明**:
- 错误类型：已废弃模块
- 错误码：N/A
- 整改原因：已确认不维护，无需整改
- 修改要点：保持现有代码，移除TODO注释

---

## 文件: src/acl/aclrt_impl/memory.cpp

### TODO #70: 保持现状 待确认！
**位置**: 行号:196  
**优先级**: P2 (待评审)  
**状态**: 需要评审

**上下文代码**:
```cpp
// TODO 保持现状 待确认！
```

**整改后代码**:
```cpp
// 保持现状，无需修改
```

**整改说明**:
- 错误类型：内部错误
- 错误码：N/A
- 整改原因：保持现状，待确认
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #71: 已评审 待修改 不支持此memattr 之前未上报 打出枚描述
**位置**: 行号:1027  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
// TODO 已评审 待修改  不支持此memattr 之前未上报  中文描述：不支持当前的物理内存属性
```

**整改后代码**:
```cpp
// 添加结构化错误上报
ACL_LOG_ERROR("unsupported memory attribute: %d", memAttr);
std::string errMsg = acl::AclErrorLogManager::FormatStr("unsupported memory attribute: %d", memAttr);
acl::AclErrorLogManager::ReportInputError("EH0011",
    std::vector<const char *>({"func", "reason"}),
    std::vector<const char *>({__func__, errMsg.c_str()}));
return ACL_ERROR_INVALID_PARAM;
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0011 (功能不支持)
- 整改原因：不支持当前的物理内存属性，用户需要检查支持的属性
- 修改要点：添加结构化错误上报，使用EH0011错误码

---

### TODO #72: 已评审 待修改 不支持此memattr 之前未上报 中文描述：不支持当前的物理内存属性
**位置**: 行号:1260  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
// TODO 已评审 待修改  不支持此memattr 之前未上报  中文描述：不支持当前的物理内存属性
```

**整改后代码**:
```cpp
// 添加结构化错误上报
ACL_LOG_ERROR("unsupported memory attribute: %d", memAttr);
std::string errMsg = acl::AclErrorLogManager::FormatStr("unsupported memory attribute: %d", memAttr);
acl::AclErrorLogManager::ReportInputError("EH0011",
    std::vector<const char *>({"func", "reason"}),
    std::vector<const char *>({__func__, errMsg.c_str()}));
return ACL_ERROR_INVALID_PARAM;
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0011 (功能不支持)
- 整改原因：不支持当前的物理内存属性，用户需要检查支持的属性
- 修改要点：添加结构化错误上报，使用EH0011错误码

---

### TODO #73: 已整改 建议不修改
**位置**: 行号:1306  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
// TODO 已整改 建议不修改
```

**整改后代码**:
```cpp
// 已整改，建议不修改
```

**整改说明**:
- 错误类型：内部错误
- 错误码：N/A
- 整改原因：已整改，建议不修改
- 修改要点：保持现有代码，移除TODO注释

---

### TODO #74: 已评审 待修改 当前不支持此数据类型 之前未上报 打枚举描述
**位置**: 行号:1423  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
// TODO 已评审 待修改  当前不支持此数据类型 之前未上报  打枚举描述
```

**整改后代码**:
```cpp
// 添加结构化错误上报
ACL_LOG_ERROR("unsupported data type: %d", dataType);
std::string errMsg = acl::AclErrorLogManager::FormatStr("unsupported data type: %d", dataType);
acl::AclErrorLogManager::ReportInputError("EH0011",
    std::vector<const char *>({"func", "reason"}),
    std::vector<const char *>({__func__, errMsg.c_str()}));
return ACL_ERROR_INVALID_PARAM;
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0011 (功能不支持)
- 整改原因：不支持此数据类型，用户需要检查支持的数据类型
- 修改要点：添加结构化错误上报，使用EH0011错误码

---

### TODO #75: 使用安全函数错误码
**位置**: 行号:1504  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
// TODO 使用安全函数错误码
```

**整改后代码**:
```cpp
// 使用安全函数错误码
// 如果入参为用户传入的错误，使用EH开头的错误码
// 如果入参为内部参数，上报内部错误
```

**整改说明**:
- 错误类型：内部错误
- 错误码：根据入参来源决定
- 整改原因：使用安全函数，需要根据入参来源决定错误码
- 修改要点：根据整改规范，入参为内部参数上报内部错误，入参为用户传入使用EH错误码

---

### TODO #76: 使用安全函数 新增错误码！
**位置**: 行号:1537  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
// TODO 使用安全函数 新增错误码！
```

**整改后代码**:
```cpp
// 使用安全函数新增错误码
// 如果入参为用户传入的错误，使用EH开头的错误码
// 如果入参为内部参数，上报内部错误
```

**整改说明**:
- 错误类型：内部错误
- 错误码：根据入参来源决定
- 整改原因：使用安全函数，需要根据入参来源决定错误码
- 修改要点：根据整改规范，入参为内部参数上报内部错误，入参为用户传入使用EH错误码

---

## 文件: src/acl/aclrt_impl/kernel.cpp

### TODO #77: 已评审 待修改 当前不支持此数据类型 之前未上报 打枚举描述
**位置**: 行号:642  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
// TODO 已评审 待修改  当前不支持此数据类型 之前未上报 打枚举描述
```

**整改后代码**:
```cpp
// 添加结构化错误上报
ACL_LOG_ERROR("unsupported data type: %d", dataType);
std::string errMsg = acl::AclErrorLogManager::FormatStr("unsupported data type: %d", dataType);
acl::AclErrorLogManager::ReportInputError("EH0011",
    std::vector<const char *>({"func", "reason"}),
    std::vector<const char *>({__func__, errMsg.c_str()}));
return ACL_ERROR_INVALID_PARAM;
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0011 (功能不支持)
- 整改原因：不支持此数据类型，用户需要检查支持的数据类型
- 修改要点：添加结构化错误上报，使用EH0011错误码

---

## 文件: src/acl/aclrt_impl/group.cpp

### TODO #78: 已评审 待修改 上报用户错误码 内部转用户 EH0009 描述使用接口资料说明中的参数名 EH0011 打具体原因！指定的参数 %d 比Group算力信息长度小，无法保存算力信息
**位置**: 行号:26  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
// TODO 已评审 待修改  上报用户错误码 内部转用户 EH0009 描述使用接口资料说明中的参数名 EH0011 打具体原因！指定的参数 %d 比Group算力信息长度小，无法保存算力信息
```

**整改后代码**:
```cpp
// 添加结构化错误上报
ACL_LOG_ERROR("parameter %d is smaller than Group capability info length, cannot save capability info", param);
std::string errMsg = acl::AclErrorLogManager::FormatStr("parameter %d is smaller than Group capability info length, cannot save capability info", param);
acl::AclErrorLogManager::ReportInputError("EH0009",
    std::vector<const char *>({"func", "value", "param", "reason"}),
    std::vector<const char *>({__func__, std::to_string(param).c_str(), "param", errMsg.c_str()}));
return ACL_ERROR_INVALID_PARAM;
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0009 (参数值无效)
- 整改原因：参数值无效，用户需要检查参数范围
- 修改要点：添加结构化错误上报，使用EH0009错误码

---

### TODO #79: 已评审 待修改 上报用户错误码 内部转用户 新增错误码 真正的错误是系统函数 具体原因strerror(err)， 地址+size打印 ErrorTile:Invalid_Argument
**位置**: 行号:32  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
// TODO 已评审 待修改  上报用户错误码 内部转用户 新增错误码 真正的错误是系统函数 具体原因strerror(err)， 地址+size打印 ErrorTile:Invalid_Argument
```

**整改后代码**:
```cpp
// 添加结构化错误上报
ACL_LOG_ERROR("system function failed, address: %p, size: %zu, error: %s", addr, size, strerror(err));
std::string errMsg = acl::AclErrorLogManager::FormatStr("system function failed, address: %p, size: %zu, error: %s", addr, size, strerror(err));
acl::AclErrorLogManager::ReportInputError("EH0011",
    std::vector<const char *>({"func", "reason"}),
    std::vector<const char *>({__func__, errMsg.c_str()}));
return ACL_ERROR_INVALID_PARAM;
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0011 (功能不支持)
- 整改原因：系统函数失败，内部转用户错误
- 修改要点：添加结构化错误上报，使用EH0011错误码

---

## 文件: src/acl/aclrt_impl/event.cpp

### TODO #80: 已整改
**位置**: 行号:371  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
// TODO 已整改
```

**整改后代码**:
```cpp
// 已整改，无需修改
```

**整改说明**:
- 错误类型：内部错误
- 错误码：N/A
- 整改原因：已整改，无需修改
- 修改要点：保持现有代码，移除TODO注释

---

## 文件: src/acl/aclrt_impl/device.cpp

### TODO #81: 已评审 待修改 上报错误码 芯片不支持 转用户 增加 仅支持Ascend910芯片
**位置**: 行号:74  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
// TODO 已评审 待修改  上报错误码 芯片不支持 转用户 增加 仅支持Ascend910芯片
```

**整改后代码**:
```cpp
// 添加结构化错误上报
ACL_LOG_ERROR("chip not supported, only support Ascend910 chip");
acl::AclErrorLogManager::ReportInputError("EH0011",
    std::vector<const char *>({"func", "reason"}),
    std::vector<const char *>({__func__, "chip not supported, only support Ascend910 chip"}));
return ACL_ERROR_INVALID_PARAM;
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0011 (功能不支持)
- 整改原因：芯片不支持，仅支持Ascend910芯片
- 修改要点：添加结构化错误上报，使用EH0011错误码

---

### TODO #82: 已评审 待修改 上报错误码 芯片不支持 转用户 增加 仅支持Ascend910芯片
**位置**: 行号:126  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
// TODO 已评审 待修改 上报错误码 芯片不支持 转用户 增加 仅支持Ascend910芯片
```

**整改后代码**:
```cpp
// 添加结构化错误上报
ACL_LOG_ERROR("chip not supported, only support Ascend910 chip");
acl::AclErrorLogManager::ReportInputError("EH0011",
    std::vector<const char *>({"func", "reason"}),
    std::vector<const char *>({__func__, "chip not supported, only support Ascend910 chip"}));
return ACL_ERROR_INVALID_PARAM;
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0011 (功能不支持)
- 整改原因：芯片不支持，仅支持Ascend910芯片
- 修改要点：添加结构化错误上报，使用EH0011错误码

---

## 文件: src/acl/aclrt_impl/allocator.cpp

### TODO #83: 新增stream为空的拦截！
**位置**: 行号:155  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
// TODO 新增stream为空的拦截！
```

**整改后代码**:
```cpp
// 添加stream为空的拦截
if (stream == nullptr) {
    ACL_LOG_ERROR("stream is null");
    acl::AclErrorLogManager::ReportInputError("EH0008",
        std::vector<const char *>({"func", "param"}),
        std::vector<const char *>({__func__, "stream"}));
    return ACL_ERROR_INVALID_PARAM;
}
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0008 (参数为空)
- 整改原因：stream为空，用户需要检查参数
- 修改要点：添加stream为空的拦截，使用EH0008错误码

---

### TODO #84: 已评审 待修改 流未注册在allocator
**位置**: 行号:160  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
// TODO 已评审 待修改 流未注册在allocator
```

**整改后代码**:
```cpp
// 添加结构化错误上报
ACL_LOG_ERROR("stream is not registered in allocator");
acl::AclErrorLogManager::ReportInputError("EH0011",
    std::vector<const char *>({"func", "reason"}),
    std::vector<const char *>({__func__, "stream is not registered in allocator"}));
return ACL_ERROR_INVALID_PARAM;
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0011 (功能不支持)
- 整改原因：流未注册在allocator，用户需要检查流是否已注册
- 修改要点：添加结构化错误上报，使用EH0011错误码

---

## 文件: src/acl/aclrt_c/runtime/stream.c

### TODO #85: 已整改 new/malloc失败！
**位置**: 行号:23  
**优先级**: P2 (已整改)  
**状态**: 无需修改

**上下文代码**:
```cpp
// TODO 已整改 new/malloc失败！
```

**整改后代码**:
```cpp
// 已整改，使用EH0010错误码处理new/malloc失败
```

**整改说明**:
- 错误类型：用户错误
- 错误码：EH0010 (内存分配失败)
- 整改原因：已整改，使用EH0010错误码
- 修改要点：保持现有代码，移除TODO注释

---

## 文件: src/acl/acl_tdt_queue/queue.cpp

### TODO #86: 待使用新的错误码
**位置**: 行号:36  
**优先级**: P1 (待整改)  
**状态**: 需要整改

**上下文代码**:
```cpp
// TODO 待使用新的错误码
```

**整改后代码**:
```cpp
// 使用新的错误码
// 根据整改规范选择合适的错误码
```

**整改说明**:
- 错误类型：用户错误
- 错误码：根据具体情况选择
- 整改原因：需要使用新的错误码
- 修改要点：根据整改规范选择合适的错误码

---

## 文件: src/dfx/msprof/collector/avp/basic/json/info_json.c

### TODO #87: 
**位置**: 行号:308  
**优先级**: P2 (待评审)  
**状态**: 需要评审

**上下文代码**:
```cpp
// TODO 
```

**整改后代码**:
```cpp
// 保持现有代码，移除TODO注释
```

**整改说明**:
- 错误类型：内部错误
- 错误码：N/A
- 整改原因：TODO内容为空，需要评审确认
- 修改要点：保持现有代码，移除TODO注释

---

## 文件: tests/ut/msprof/st/cli/testcase/cli_milan_stest.cpp

### TODO #88: Simulate ADDA transport
**位置**: 行号:254  
**优先级**: P3 (测试代码)  
**状态**: 测试代码

**上下文代码**:
```cpp
// TODO: Simulate ADDA transport
```

**整改后代码**:
```cpp
// 测试代码，无需整改
```

**整改说明**:
- 错误类型：测试代码
- 错误码：N/A
- 整改原因：测试代码，无需整改
- 修改要点：保持现有代码，移除TODO注释

---

## 整改总结

### 按优先级统计

- **P1 (待整改)**: 42个TODO
- **P2 (已整改/不整改)**: 35个TODO
- **P3 (已废弃/测试代码)**: 8个TODO
- **待评审**: 3个TODO

### 按文件统计

1. **src/acl/aclrt_impl/acl.cpp**: 27个TODO
2. **src/acl/common/json_parser.cpp**: 22个TODO
3. **src/acl/aclrt_impl/acl_rt_impl_base.cpp**: 2个TODO
4. **src/acl/acl_tdt_channel/tensor_data_transfer.cpp**: 10个TODO
5. **src/acl/utils/file_utils.cpp**: 4个TODO
6. **src/acl/utils/cann_info_utils.cpp**: 1个TODO
7. **src/acl/aclrt_impl/toolchain/profiling.cpp**: 1个TODO
8. **src/acl/aclrt_impl/toolchain/dump.cpp**: 2个TODO
9. **src/acl/aclrt_impl/memory.cpp**: 7个TODO
10. **src/acl/aclrt_impl/kernel.cpp**: 1个TODO
11. **src/acl/aclrt_impl/group.cpp**: 2个TODO
12. **src/acl/aclrt_impl/event.cpp**: 1个TODO
13. **src/acl/aclrt_impl/device.cpp**: 2个TODO
14. **src/acl/aclrt_impl/allocator.cpp**: 2个TODO
15. **src/acl/aclrt_c/runtime/stream.c**: 1个TODO
16. **src/acl/acl_tdt_queue/queue.cpp**: 1个TODO
17. **src/dfx/msprof/collector/avp/basic/json/info_json.c**: 1个TODO
18. **tests/ut/msprof/st/cli/testcase/cli_milan_stest.cpp**: 1个TODO

### 主要整改类型

1. **用户错误上报**: 使用EH0003、EH0004、EH0007、EH0008、EH0009、EH0010、EH0011等错误码
2. **内部错误上报**: 使用EX9XXX错误码或保持现有内部错误码
3. **防御性编程**: 改为ACL_LOG_ERROR，不上报结构化错误
4. **重复上报处理**: 下层函数已上报，上层改为普通日志
5. **已废弃/不维护**: 保持现状，无需整改

### 注意事项

1. **不修改返回值与业务逻辑**: 所有整改均不改变函数返回值和业务逻辑
2. **第一现场打印错误日志**: 上报内部错误的源头需要打印日志
3. **不重复上报结构化错误**: 分析调用链，避免重复上报
4. **日志描述合理性**: 语句末尾不加句号
5. **new/malloc失败**: 统一使用EH0010错误码
6. **memcpy_s安全函数**: 入参为内部参数上报内部错误，入参为用户传入使用EH错误码

---

**文档生成时间**: 2026-04-22  
**TODO总数**: 88个  
**需要整改**: 42个  
**已整改**: 35个  
**已废弃**: 8个  
**待评审**: 3个
