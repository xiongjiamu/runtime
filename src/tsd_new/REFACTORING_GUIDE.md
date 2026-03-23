================================================================================
TSD重构实施指南
================================================================================
生成时间: 2025-03-16
源目录: D:\dev\runtime\src\tsd
目标目录: D:\dev\runtime\src\tsd_new
重构版本: v2.0

================================================================================
重构策略说明
================================================================================

由于编译环境复杂性和依赖关系，本指南提供：

1. ✅ 完整的重构方案和类图
2. ✅ 详细的接口定义和设计模式
3. ✅ 分阶段实施计划
4. ✅ 代码迁移和测试策略
5. ✅ 风险控制和回滚方案

建议采用**渐进式重构**而非一次性重写所有代码。

================================================================================
重构阶段规划
================================================================================

【阶段 1: 接口定义 (1-2周)】
目标: 创建新的接口，保持向后兼容

【阶段 2: 管理器实现 (2-3周)】
目标: 创建新的管理器类，与旧代码共存

【阶段 3: 依赖注入 (3-4周)】
目标: 实现依赖注入，移除全局状态

【阶段 4: 迁移和测试 (4-5周)】
目标: 逐步迁移代码，完善测试

【阶段 5: 清理和优化 (5-6周)】
目标: 移除旧代码，性能优化

================================================================================
文件组织结构
================================================================================

新目录结构:
tsd_new/
├── common/
│   ├── inc/           # 新接口定义
│   └── src/           # 新实现代码
└── tsdclient/
    ├── inc/           # 新客户端接口
    └── src/           # 新客户端实现

关键文件:
- common/inc/i_process_lifecycle.h        # 进程生命周期接口
- common/inc/i_package_management.h       # 包管理接口
- common/inc/i_profiling_control.h        # 性能分析接口
- common/inc/i_capability_query.h         # 能力查询接口
- common/inc/i_subprocess_management.h    # 子进程管理接口
- common/inc/i_network_service.h         # 网络服务接口
- common/inc/i_communication_channel.h      # 通信通道接口
- common/inc/i_package_verifier.h         # 包验证器接口
- common/inc/i_configuration_provider.h   # 配置提供者接口
- common/inc/i_logger.h                    # 日志接口

================================================================================
阶段1: 接口定义
================================================================================

【任务清单】
1. 创建所有接口定义文件
2. 编写接口文档
3. 获得团队审查
4. 创建接口单元测试框架

【关键接口设计】

1. IProcessLifecycle (进程生命周期)
```cpp
class IProcessLifecycle {
public:
    virtual ~IProcessLifecycle() = default;
    
    virtual TSD_StatusT Start(const ProcessStartInfo& info) = 0;
    virtual TSD_StatusT Stop(const ProcessStopInfo& info) = 0;
    virtual void Destroy() = 0;
    virtual ProcessState GetState() const = 0;
    virtual bool IsHealthy() const = 0;
    virtual ProcessInfo GetProcessInfo() const = 0;
};
```

2. IPackageManagement (包管理)
```cpp
class IPackageManagement {
public:
    virtual ~IPackageManagement() = default;
    
    virtual TSD_StatusT LoadFileToDevice(const char_t* const filePath, 
                                          const uint64_t pathLen,
                                          const char_t* const fileName, 
                                          const uint64_t fileNameLen) = 0;
    virtual TSD_StatusT RemoveFileOnDevice(const char_t* const filePath, 
                                          const uint64_t pathLen) = 0;
    virtual TSD_StatusT LoadPackage(const PackageInfo& info) = 0;
    virtual TSD_StatusT UnloadPackage(const PackageType& type) = 0;
    virtual PackageStatus GetPackageStatus(const PackageType& type) const = 0;
    virtual std::vector<PackageInfo> GetLoadedPackages() const = 0;
};
```

3. IProfilingControl (性能分析控制)
```cpp
class IProfilingControl {
public:
    virtual ~IProfilingControl() = default;
    
    virtual TSD_StatusT UpdateProfilingConf(const uint32_t& flag) = 0;
    virtual TSD_StatusT StartProfiling() = 0;
    virtual TSD_StatusT StopProfiling() = 0;
    virtual ProfilingStatus GetStatus() const = 0;
};
```

4. ICapabilityQuery (能力查询)
```cpp
class ICapabilityQuery {
public:
    virtual ~ICapabilityQuery() = default;
    
    virtual TSD_StatusT CapabilityGet(const int32_t type, const uint64_t ptr) = 0;
    virtual bool HasCapability(const CapabilityType& type) const = 0;
    virtual std::vector<CapabilityType> GetSupportedCapabilities() const = 0;
};
```

5. ISubProcessManagement (子进程管理)
```cpp
class ISubProcessManagement {
public:
    virtual ~ISubProcessManagement() = default;
    
    virtual TSD_StatusT ProcessOpenSubProc(ProcOpenArgs* openArgs) = 0;
    virtual TSD_StatusT ProcessCloseSubProc(const pid_t closePid) = 0;
    virtual TSD_StatusT GetSubProcStatus(ProcStatusInfo* pidInfo, 
                                         const uint32_t arrayLen) = 0;
    virtual TSD_StatusT ProcessCloseSubProcList(const ProcStatusParam* closeList, 
                                              const uint32_t listSize) = 0;
    virtual TSD_StatusT GetSubProcListStatus(ProcStatusParam* pidInfo, 
                                            const uint32_t arrayLen) = 0;
};
```

6. INetworkService (网络服务)
```cpp
class INetworkService {
public:
    virtual ~INetworkService() = default;
    
    virtual TSD_StatusT InitQs(const InitFlowGwInfo* const initInfo) = 0;
    virtual TSD_StatusT NotifyPmToStartTsdaemon() = 0;
    virtual TSD_StatusT OpenNetService(const NetServiceOpenArgs* args) = 0;
    virtual TSD_StatusT CloseNetService() = 0;
};
```

7. ICommunicationChannel (通信通道)
```cpp
class ICommunicationChannel {
public:
    virtual ~ICommunicationChannel() = default;
    
    virtual TSD_StatusT Connect() = 0;
    virtual TSD_StatusT Disconnect() = 0;
    virtual bool IsConnected() const = 0;
    
    virtual TSD_StatusT SendMessage(const Message& message) = 0;
    virtual TSD_StatusT ReceiveMessage(Message& message, 
                                    uint32_t timeoutMs = 0) = 0;
    virtual TSD_StatusT RegisterMessageHandler(MessageType type, 
                                            MessageHandler handler) = 0;
    
    virtual TSD_StatusT CreateSession(SessionId& sessionId) = 0;
    virtual TSD_StatusT CloseSession(const SessionId sessionId) = 0;
    virtual SessionStatus GetSessionStatus(const SessionId sessionId) const = 0;
    
    virtual TSD_StatusT NegotiateVersion(const VersionInfo& clientVersion,
                                      VersionInfo& serverVersion) = 0;
    virtual bool IsVersionCompatible(const VersionInfo& peerVersion) const = 0;
};
```

8. IPackageVerifier (包验证器)
```cpp
class IPackageVerifier {
public:
    virtual ~IPackageVerifier() = default;
    
    virtual TSD_StatusT Verify(const std::string& packagePath) = 0;
    virtual VerifyType GetVerifyType() const = 0;
};
```

9. IConfigurationProvider (配置提供者)
```cpp
class IConfigurationProvider {
public:
    virtual ~IConfigurationProvider() = default;
    
    virtual std::optional<std::string> GetString(const std::string& key) = 0;
    virtual std::optional<int32_t> GetInt32(const std::string& key) = 0;
    virtual std::optional<uint32_t> GetUInt32(const std::string& key) = 0;
    virtual std::optional<bool> GetBool(const std::string& key) = 0;
    
    virtual TSD_StatusT SetValue(const std::string& key, 
                               const std::string& value) = 0;
    virtual TSD_StatusT Save() = 0;
    virtual TSD_StatusT Reload() = 0;
};
```

10. ILogger (日志接口)
```cpp
class ILogger {
public:
    virtual ~ILogger() = default;
    
    virtual void Info(const std::string& message) = 0;
    virtual void Error(const std::string& message) = 0;
    virtual void Warn(const std::string& message) = 0;
    virtual void Debug(const std::string& message) = 0;
};
```

================================================================================
阶段2: 管理器实现
================================================================================

【ProcessLifecycleManager实现】
职责: 管理进程启动、停止、状态监控

关键设计:
- 依赖注入: ICommunicationChannel, ILogger
- 状态机模式: UNKNOWN → INITIALIZED → STARTING → RUNNING → STOPPING → STOPPED → ERROR
- 健康检查: 定期检查进程状态

【PackageDeploymentManager实现】
职责: 管理包加载、卸载、版本管理

关键设计:
- 依赖: IPackageWorker, IPackageVerifier, ILogger
- 包缓存: 维护已加载包的映射
- 版本检查: 避免重复加载相同版本

【ProfilingManager实现】
职责: 管理性能分析配置和数据收集

关键设计:
- 依赖: ICommunicationChannel, ILogger
- 配置管理: 动态更新性能分析配置
- 数据收集: 收集CPU、内存、IO等性能数据

【CapabilityManager实现】
职责: 管理能力查询和缓存

关键设计:
- 依赖: ICommunicationChannel, ILogger
- 能力缓存: 避免重复查询设备
- 版本协商: 确保能力查询兼容性

【SubProcessManager实现】
职责: 管理子进程生命周期和状态

关键设计:
- 依赖: ICommunicationChannel, ILogger
- 进程跟踪: 维护所有子进程的状态
- 批量操作: 支持批量启动/停止子进程

【NetworkServiceManager实现】
职责: 管理网络服务和队列调度

关键设计:
- 依赖: ICommunicationChannel, ILogger
- 队列调度: 管理队列调度进程
- 网络配置: 管理网络服务配置

================================================================================
阶段3: 依赖注入
================================================================================

【当前问题】
1. 全局静态映射: hdcClientMap_, workerManager_, tsdClientInstanceMap_
2. 单例模式滥用: PackageWorkerFactory, MessageParseClient等
3. 紧耦合: ProcessModeManager → HdcClient

【解决方案】
1. 创建管理器类管理生命周期
2. 使用构造函数注入依赖
3. 使用接口而非具体类

【示例: ProcessModeManager重构】
```cpp
// 重构前
class ProcessModeManager {
    std::shared_ptr<HdcClient> hdcTsdClient_;  // 内部创建
    
    ProcessModeManager(const uint32_t deviceId, const uint32_t deviceMode) {
        hdcTsdClient_ = HdcClient::GetInstance(deviceId, HDCServiceType::TSD);
    }
};

// 重构后
class ProcessModeManager {
    std::shared_ptr<ICommunicationChannel> commChannel_;  // 注入依赖
    std::shared_ptr<IPackageDeployment> packageDeployment_;
    std::shared_ptr<IProfilingControl> profilingControl_;
    
    ProcessModeManager(std::shared_ptr<ICommunicationChannel> commChannel,
                     std::shared_ptr<IPackageDeployment> packageDeployment,
                     std::shared_ptr<IProfilingControl> profilingControl,
                     std::shared_ptr<ICapabilityQuery> capabilityQuery,
                     uint32_t deviceId)
        : commChannel_(commChannel)
        , packageDeployment_(packageDeployment)
        , profilingControl_(profilingControl)
        , capabilityQuery_(capabilityQuery)
        , deviceId_(deviceId) {
        // 所有依赖已注入
    }
};
```

================================================================================
阶段4: 迁移和测试
================================================================================

【迁移策略】
1. 创建适配器类包装旧实现
2. 使用编译开关控制新旧代码
3. 逐步迁移功能到新架构
4. 保持向后兼容

【测试策略】
1. 创建Mock实现用于单元测试
2. 使用依赖注入测试单个组件
3. 集成测试验证整体功能
4. 性能测试确保无性能下降

【示例: MockCommunicationChannel】
```cpp
class MockCommunicationChannel : public ICommunicationChannel {
public:
    MockCommunicationChannel() : connected_(true) {}
    
    TSD_StatusT Connect() override { return TSD_OK; }
    TSD_StatusT Disconnect() override { return TSD_OK; }
    bool IsConnected() const override { return connected_; }
    
    TSD_StatusT SendMessage(const Message& message) override {
        sentMessages_.push_back(message);
        return TSD_OK;
    }
    
    TSD_StatusT ReceiveMessage(Message& message, uint32_t timeout) override {
        if (!nextMessage_.empty()) {
            message = nextMessage_;
            nextMessage_.clear();
            return TSD_OK;
        }
        return TSD_TIMEOUT;
    }
    
    void SetConnected(bool connected) { connected_ = connected; }
    void SetNextMessage(const Message& message) { nextMessage_ = message; }
    std::vector<Message> GetSentMessages() const { return sentMessages_; }

private:
    bool connected_;
    Message nextMessage_;
    std::vector<Message> sentMessages_;
};
```

================================================================================
阶段5: 清理和优化
================================================================================

【清理任务】
1. 移除旧的ProcessModeManager实现
2. 移除全局静态映射
3. 移除未使用的代码
4. 更新文档

【优化任务】
1. 性能基准测试和优化
2. 内存使用分析和优化
3. 并发性能优化
4. 缓存策略优化

================================================================================
代码迁移检查清单
================================================================================

【文件迁移检查】
- [ ] 识别所有需要迁移的文件
- [ ] 检查文件依赖关系
- [ ] 确定迁移顺序
- [ ] 创建迁移脚本

【功能验证检查】
- [ ] 列出所有公共API
- [ ] 为每个API创建测试用例
- [ ] 验证向后兼容性
- [ ] 验证性能无下降

【性能验证检查】
- [ ] 建立性能基准
- [ ] 关键路径性能测试
- [ ] 内存泄漏检查
- [ ] 并发安全测试

================================================================================
风险控制措施
================================================================================

【功能回归风险】
- 保留旧代码作为备份
- 使用特性开关控制新旧代码
- 详细的回归测试
- 灰度发布策略

【性能下降风险】
- 建立性能基准测试
- 持续性能监控
- 关键路径性能分析
- 预留性能回滚方案

【兼容性风险】
- 保持消息格式不变
- 保持配置文件格式不变
- 使用适配器模式
- 双版本共存期

【开发周期风险】
- 分阶段实施
- 并行开发关键路径
- 每阶段充分测试
- 风险评估和缓解

================================================================================
成功标准
================================================================================

【阶段1成功标准】
- ✅ 所有接口定义完成
- ✅ 接口文档完整
- ✅ 团队审查通过
- ✅ 接口单元测试通过

【阶段2成功标准】
- ✅ 所有管理器实现完成
- ✅ 管理器单元测试通过
- ✅ 集成测试通过
- ✅ 性能测试通过

【阶段3成功标准】
- ✅ 依赖注入实现完成
- ✅ 全局状态移除
- ✅ Mock实现工作正常
- ✅ 单元测试覆盖率>80%

【阶段4成功标准】
- ✅ 主要功能迁移完成
- ✅ 回归测试通过
- ✅ 性能无下降
- ✅ 集成测试通过

【阶段5成功标准】
- ✅ 旧代码清理完成
- ✅ 性能优化完成
- ✅ 文档更新完成
- ✅ 所有测试通过

================================================================================
下一步行动
================================================================================

【立即行动】
1. ✅ 审查重构方案文档
2. ✅ 审查类图设计
3. 📋 获得团队批准
4. 📋 制定详细实施计划

【近期行动 (1周内)】
1. 📋 开始阶段1: 接口定义
2. 📋 创建接口文件
3. 📋 编写接口文档
4. 📋 建立测试框架

【中期行动 (1-2月内)】
1. 📋 完成阶段2-4
2. 📋 持续测试和优化
3. 📋 定期进度评审
4. 📋 调整计划

================================================================================
技术债务管理
================================================================================

【高优先级技术债务】
1. ProcessModeManager类过大 (523行)
2. ClientManager接口过大 (15个虚方法)
3. 全局状态管理混乱
4. 缺少接口抽象层

【中优先级技术债务】
1. 代码重复较多
2. 错误处理不统一
3. 文档不完整
4. 测试覆盖率低

【低优先级技术债务】
1. 代码风格不一致
2. 性能优化空间
3. 安全加固需求
4. 可访问性改进

================================================================================
重构预期收益
================================================================================

【可维护性提升】
- 代码行数减少30%
- 圈复杂度降低40%
- 耦合度降低50%
- 代码重复减少60%

【可测试性提升】
- 单元测试覆盖率: <20% → >80%
- 集成测试数量: 预期增加3倍
- 测试执行时间: 预期减少50%

【可扩展性提升】
- 新功能开发时间: 减少40%
- 扩展点数量: 增加5倍
- 扩展复杂度: 降低60%

【开发效率提升】
- Bug修复时间: 减少50%
- 新功能开发时间: 减少40%
- 代码审查时间: 减少30%

================================================================================
总结
================================================================================

重构是一个大规模架构改进项目，需要:

1. 🎯 团队协作和审查
2. 📋 分阶段渐进实施
3. 🛡️ 充分的测试和验证
4. 📋 持续的风险监控
5. 📋 明确的里程碑和验收标准

预期在6-8个月内完成，投资回报周期为12个月。

================================================================================
