# CANN Runtime Api 类拆分设计文档

## 文档信息
- 日期：2026-05-06
- 作者：Runtime Team
- 目标：将巨型 Api 类拆分为多个功能域子类，保持性能一致性

---

## 1. 现状分析

### 1.1 Api 类规模统计

| 指标 | 数值 | 影响 |
|------|------|------|
| 头文件行数 | 846 行 | 文件过大，影响可读性和维护效率 |
| 虚函数数量 | 358 个 | 类职责不清晰，违反单一职责原则 |
| 功能域数量 | 15 个 | 跨域修改风险高，耦合严重 |
| 调用点数量 | 上千处 | 影响范围广，重构风险高 |

### 1.2 功能域分布

根据 api.hpp 中的注释标记，Api 类包含以下功能域：

| 功能域 | 方法数估算 | 主要职责 |
|--------|-----------|---------|
| **kernel API** | ~66 | 算子二进制注册、加载、执行、launch |
| **stream API** | ~27 | 流创建、销毁、同步、capture |
| **event API** | ~15 | 事件创建、记录、查询、同步 |
| **memory API** | ~103 | 设备内存分配、拷贝、管理、地址映射 |
| **new memory API** | ~10 | 批量拷贝、预取、写值等待 |
| **device API** | ~60 | 设设管理、信息查询、P2P、reset |
| **context** | ~8 | 上下文创建、切换、查询 |
| **model** | ~40 | 模型创建、绑定、执行、销毁 |
| **IPC API** | ~8 | 跨进程内存共享、事件共享 |
| **Notify api** | ~10 | 通知创建、记录、等待 |
| **CntNotify api** | ~8 | 计数通知创建、记录、等待 |
| **switch api** | ~4 | 流切换、激活 |
| **label API** | ~8 | 标签创建、设置、跳转 |
| **callback api** | ~8 | 回调注册、处理、订阅 |
| **mbuf queue api** | ~30 | 内存队列创建、入队、出队、查询 |
| **其他** | ~15 | profiler、group、timeout等 |

### 1.3 现有装饰器机制

#### 装饰器层次结构

```
装饰器链（从外到内）：
┌─────────────────────────────────────┐
│  apiError_ (ApiErrorDecorator)      │ ← 对外接口
│  ├─ 错误处理、日志记录                │
│  └─────────────────────────────────┘
           ↓ 动态切换 impl_
┌─────────────────────────────────────┐
│  impl (ApiImpl / ProfileDecorator)  │ ← 被包装对象
│  ├─ ApiImpl (默认)                   │
│  ├─ ApiProfileDecorator (性能采集)   │
│  └─ ApiProfileLogDecorator (日志)   │
└─────────────────────────────────────┘
```

#### 装饰器切换机制

**切换触发点**：
- `RuntimeApiProfilerStart()` 开启性能采集
- `RuntimeApiProfilerStop()` 关闭性能采集
- `RuntimeProfileLogStart()` 开启性能日志
- `RuntimeProfileLogStop()` 关闭性能日志

**切换实现**（runtime.cc）：
```cpp
// 开启性能采集：切换装饰器链
apiError_->SetImpl(const_cast<Api *>(impl));  
// impl = ApiProfileDecorator 或 ApiProfileLogDecorator

// 关闭性能采集：恢复原始实现
apiError_->SetImpl(apiImpl_);
```

**装饰器作用**：
1. **ApiErrorDecorator**：统一错误处理、错误码转换、日志记录
2. **ApiProfileDecorator**：API调用性能采集、时间戳记录
3. **ApiProfileLogDecorator**：性能日志、任务跟踪记录

#### Runtime 类成员变量

```cpp
class Runtime {
    // 对外接口（装饰后）
    Api *api_;                      // 主 Api 接口
    ApiMbuf *apiMbuf_;              // Mbuf 接口（无装饰器）
    ApiSoma *apiSoma_;              // Soma 接口（无装饰器）
    
    // 真实实现
    Api *apiImpl_;                  // 主 Api 实现
    ApiMbuf *apiImplMbuf_;          // Mbuf 实现
    ApiSoma *apiImplSoma_;          // Soma 实现
    
    // 装饰器实例
    ApiErrorDecorator *apiError_;   // 错误装饰器
};
```

### 1.4 现有参考模式

#### ApiMbuf 模式（无装饰器）

```cpp
// api_mbuf.hpp (63 行)
class ApiMbuf {
public:
    static ApiMbuf *Instance();
    
    // mbuf API (14 个方法)
    virtual rtError_t MbufInit(...) = 0;
    virtual rtError_t MbufBuild(...) = 0;
    ...
};

// api_impl_mbuf.hpp (46 行)
class ApiImplMbuf : public ApiMbuf {
    // 实现所有 mbuf 方法
};

// Runtime 类管理
ApiMbuf *apiMbuf_;       // 对外接口
ApiMbuf *apiImplMbuf_;   // 真实实现
```

#### ApiSoma 模式（无装饰器）

```cpp
// api_soma.hpp (54 行)
class ApiSoma {
public:
    static ApiSoma *Instance();
    
    // SOMA API (8 个方法)
    virtual rtError_t StreamMemPoolCreate(...) = 0;
    ...
};

// api_impl_soma.hpp
class ApiImplSoma : public ApiSoma {
    // 实现所有 SOMA 方法
};
```

**关键发现**：ApiMbuf 和 ApiSoma **没有装饰器机制**，直接调用实现类。这说明：
1. 装饰器机制主要用于主 Api 类的横切关注点（错误、性能）
2. 部分功能域不需要统一装饰，或者可以独立实现装饰器

---

## 2. 拆分方案对比

### 2.1 方案1：保持现有调用方式不变（聚合转发模式）

#### 架构设计

```
┌─────────────────────────────────────────┐
│  Api (聚合接口类，保留)                   │ ← 对外接口不变
│  ├─ DevMalloc() { return apiMem_->DevMalloc(); }│
│  ├─ StreamCreate() { return apiStream_->StreamCreate(); }│
│  └─ ... (转发所有 358 个方法)              │
└─────────────────────────────────────────┘
           ↓ 组合关系
┌──────────┬──────────┬──────────┬─────┐
│ApiMemory │ApiStream │ApiKernel │... │ ← 15 个子类
└──────────┴──────────┴──────────┴─────┘

装饰器链保持不变：
ApiErrorDecorator -> Api (转发) -> 子类
```

#### 实现要点

```cpp
// api.hpp (保留，约 300-400 行)
class Api {
private:
    ApiMemory *apiMem_;
    ApiStream *apiStream_;
    ApiKernel *apiKernel_;
    ...
    
public:
    // 转发所有方法
    rtError_t DevMalloc(...) override {
        return apiMem_->DevMalloc(...);
    }
    
    rtError_t StreamCreate(...) override {
        return apiStream_->StreamCreate(...);
    }
    ...
};

// api_memory.hpp (新文件，约 100-150 行)
class ApiMemory {
public:
    virtual rtError_t DevMalloc(...) = 0;
    virtual rtError_t MemCopySync(...) = 0;
    ...
};
```

#### 优缺点分析

| 优点 | 缺点 |
|------|------|
| ✓ 完全兼容，无需修改调用代码 | ✗ Api 类仍较大（300-400 行） |
| ✓ 渐进式重构，风险最低 | ✗ 不是真正拆分，只是内部重组 |
| ✓ 装饰器机制无需修改 | ✗ 增加一次转发开销（指针访问+虚函数调用） |
| ✓ Api 作为统一入口便于全局控制 | ✗ 编译性能改善有限 |

#### 性能影响

- **虚函数调用**：增加 1 层转发 → 约 +1-2ns
- **单例访问**：不变 → 0 影响
- **总体性能影响**：+1-2ns（约 +5%）

---

### 2.2 方案2：修改调用方式（完全独立模式）

#### 架构设计

```
取消 Api 聚合类，完全拆分为 15 个独立子类

┌──────────┬──────────┬──────────┬─────┐
│ApiMemory │ApiStream │ApiKernel │... │ ← 15 个独立类
│  ├─ Instance()                         │
│  ├─ DevMalloc()                        │
│  └─ ...                                │
└──────────┴──────────┴──────────┴─────┘
      ↓          ↓          ↓
┌──────────┬──────────┬──────────┬─────┐
│ApiError  │ApiError  │ApiError  │... │ ← 各子类独立装饰器
│Decorator │Decorator │Decorator │    │
│Memory    │Stream    │Kernel    │    │
└──────────┴──────────┴──────────┴─────┘
      ↓          ↓          ↓
┌──────────┬──────────┬──────────┬─────┐
│ApiImpl   │ApiImpl   │ApiImpl   │... │ ← 真实实现类
│Memory    │Stream    │Kernel    │    │
└──────────┴──────────┴──────────┴─────┘
```

#### 实现要点

```cpp
// api_memory.hpp (新文件，约 100-150 行)
class ApiMemory {
public:
    static ApiMemory *Instance();
    
    virtual rtError_t DevMalloc(...) = 0;
    virtual rtError_t MemCopySync(...) = 0;
    ...
};

// api_error_decorator_memory.hpp (新文件，约 120-200 行)
class ApiErrorDecoratorMemory : public ApiMemory {
private:
    ApiMemory *impl_;
    
public:
    explicit ApiErrorDecoratorMemory(ApiMemory *impl) : impl_(impl) {}
    
    rtError_t DevMalloc(...) override {
        // 错误处理逻辑
        rtError_t ret = impl_->DevMalloc(...);
        // 日志记录
        return ret;
    }
    ...
    
    void SetImpl(ApiMemory *impl) { impl_ = impl; }
};

// Runtime 类管理所有子类装饰器
class Runtime {
    ApiMemory *apiMem_;               // 对外接口（装饰后）
    ApiMemory *apiImplMem_;           // 真实实现
    ApiErrorDecoratorMemory *apiErrorMem_;  // 装饰器实例
    
    // 同样管理其他 14 个子类...
};
```

#### 装饰器切换机制改造

```cpp
// Runtime 类方法：统一切换所有子类装饰器
rtError_t Runtime::RuntimeApiProfilerStart(...) {
    // 切换所有子类的装饰器链
    apiErrorMem_->SetImpl(apiProfileMem_);
    apiErrorStream_->SetImpl(apiProfileStream_);
    apiErrorKernel_->SetImpl(apiProfileKernel_);
    ...
    // 15 个子类都需要切换
}
```

#### 调用方式变化

```cpp
// 旧方式（废弃）
Api::Instance()->DevMalloc(...);    // 编译错误

// 新方式（推荐）
ApiMemory::Instance()->DevMalloc(...);
ApiStream::Instance()->StreamCreate(...);
```

#### 优缺点分析

| 优点 | 缺点 |
|------|------|
| ✓ 真正拆分，每个类职责清晰 | ✗ 需修改所有调用代码（上千处） |
| ✓ 文件大小大幅降低（每个类 50-150 行） | ✗ 多个 Instance() 访问，代码略微冗长 |
| ✓ 编译性能最优（修改一个域只需编译对应文件） | ✗ 装饰器管理复杂（15 × 3 = 45 个装饰器类） |
| ✓ 为版本化演进提供最佳支持 | ✗ 缺少统一入口，全局控制需额外机制 |
| ✓ 性能完全一致（单例+虚函数调用） | ✗ 装饰器切换需同步更新 15 个子类 |

#### 性能影响

- **虚函数调用**：不变 → 0 影响
- **单例访问**：不变 → 0 影响
- **总体性能影响**：完全一致

---

### 2.3 方案3：兼容新旧两种方式（双模式）

#### 架构设计

```
完全拆分 15 个子类，Api 类作为兼容层转发

新方式：
┌──────────┬──────────┬──────────┬─────┐
│ApiMemory │ApiStream │ApiKernel │... │ ← 直接调用
└──────────┴──────────┴──────────┴─────┘

旧方式（兼容层）：
┌─────────────────────────────────────────┐
│  Api (兼容层，转发)                       │ ← 渐进废弃
│  ├─ DevMalloc() { return ApiMemory::Instance()->DevMalloc(); }│
│  └─────────────────────────────────────┘
└─────────────────────────────────────────┘
```

#### 实现要点

```cpp
// api.hpp (兼容层，约 300-400 行，标记为 @deprecated)
class Api {
public:
    // 标记为废弃，建议使用 ApiMemory::Instance()
    [[deprecated("Use ApiMemory::Instance()->DevMalloc() instead")]]
    rtError_t DevMalloc(...) override {
        return ApiMemory::Instance()->DevMalloc(...);
    }
    ...
};

// api_memory.hpp (新接口，推荐使用)
class ApiMemory {
public:
    static ApiMemory *Instance();
    virtual rtError_t DevMalloc(...) = 0;
};
```

#### 优缺点分析

| 优点 | 缺点 |
|------|------|
| ✓ 兼容性最佳，新旧代码都支持 | ✗ 维护两套接口，复杂度增加 |
| ✓ 渐进式迁移，可逐步替换旧代码 | ✗ Api 类仍需维护，占用开发资源 |
| ✓ 最终可废弃 Api 类，只保留子类 | ✗ 可能长期并存，难以完全清理 |
| ✓ 性能灵活（新方式最优，旧方式略慢） | ✗ 文档需同时维护两套说明 |

#### 性能影响

- **新方式（直接调用子类）**：完全一致
- **旧方式（通过 Api 转发）**：+1-2ns（+5%）

---

### 2.4 方案选择建议

基于用户需求和长期收益，推荐采用 **方案2（完全独立模式） + 渐进式迁移策略**：

**推荐理由**：
1. 用户需求：完全拆分（15 个类）、保持性能一致
2. 现有模式：ApiMbuf/ApiSoma 已采用独立模式，证明可行
3. 长期收益：真正的拆分才能最大化收益（可维护性、编译性能、版本化）

**渐进式迁移策略**：
- **第一阶段**：创建所有子 API 类，先保持 Api 类作为兼容层（方案3）
- **第二阶段**：逐步迁移调用代码，从 Api::Instance() 改为 ApiMemory::Instance()
- **第三阶段**：废弃 Api 类，只保留子 API 类（达成方案2）

这种策略可以：
- 降低一次性修改的风险
- 让团队有时间适应新接口
- 最终达到最优架构（方案2）

---

## 3. 详细设计方案

### 3.1 子 API 类划分

基于功能域分析，将 Api 类拆分为以下 15 个子类：

#### 核心计算类（3 个）

| 子类名 | 方法数 | 文件位置 | 主要职责 |
|--------|-------|---------|---------|
| **ApiKernel** | ~66 | api_kernel.hpp | 算子二进制注册、加载、执行、launch |
| **ApiModel** | ~40 | api_model.hpp | 模型创建、绑定、执行、销毁 |
| **ApiTask** | ~15 | api_task.hpp | 任务创建、查询、调度（queue、esched） |

#### 资源管理类（4 个）

| 子类名 | 方法数 | 文件位置 | 主要职责 |
|--------|-------|---------|---------|
| **ApiStream** | ~27 | api_stream.hpp | 流创建、销毁、同步、capture |
| **ApiEvent** | ~15 | api_event.hpp | 事件创建、记录、查询、同步 |
| **ApiDevice** | ~60 | api_device.hpp | 设备管理、信息查询、P2P、reset |
| **ApiContext** | ~8 | api_context.hpp | 上下文创建、切换、查询 |

#### 内存管理类（3 个）

| 子类名 | 方法数 | 文件位置 | 主要职责 |
|--------|-------|---------|---------|
| **ApiMemory** | ~103 | api_memory.hpp | 设备内存分配、拷贝、管理、地址映射 |
| **ApiMemoryAdvanced** | ~10 | api_memory_advanced.hpp | 批量拷贝、预取、写值等待（new memory API） |
| **ApiMemoryQueue** | ~30 | api_memory_queue.hpp | 内存队列创建、入队、出队、查询（mbuf queue api） |

#### IPC/通信类（2 个）

| 子类名 | 方法数 | 文件位置 | 主要职责 |
|--------|-------|---------|---------|
| **ApiIpc** | ~8 | api_ipc.hpp | 跨进程内存共享、事件共享 |
| **ApiNotify** | ~18 | api_notify.hpp | 通知、计数通知创建、记录、等待 |

#### 控制流类（2 个）

| 子类名 | 方法数 | 文件位置 | 主要职责 |
|--------|-------|---------|---------|
| **ApiControlFlow** | ~12 | api_control_flow.hpp | 流切换、激活、标签、跳转 |
| **ApiCallback** | ~8 | api_callback.hpp | 回调注册、处理、订阅 |

#### 维测类（1 个）

| 子类名 | 方法数 | 文件位置 | 主要职责 |
|--------|-------|---------|---------|
| **ApiDfx** | ~20 | api_dfx.hpp | profiler、group、timeout、硬件信息 |

#### 已拆分类（2 个，保持不变）

| 子类名 | 方法数 | 文件位置 | 状态 |
|--------|-------|---------|------|
| **ApiMbuf** | ~14 | api_mbuf.hpp | 已存在，保持不变 |
| **ApiSoma** | ~8 | api_soma.hpp | 已存在，保持不变 |

### 3.2 装饰器机制设计（优化方案）

#### 装饰器需求分析（去除性能装饰器）

**关键决策：去除性能装饰器，在 ApiImpl 内部集成性能采集逻辑**

**理由**：
1. 性能装饰器逻辑简单（仅 CallApiBegin/End 埋点）
2. 性能采集通过开关判断即可，无需装饰器切换
3. 减少 26 个装饰器类，大幅降低复杂度

**哪些子类需要装饰器？**

| 子类 | 是否需要错误装饰器 | 性能采集实现方式 | 理由 |
|------|------------------|----------------|------|
| ApiKernel | ✓ 需要 | ApiImpl 内部埋点 | 算子执行性能关键、错误处理重要 |
| ApiModel | ✓ 需要 | ApiImpl 内部埋点 | 模型执行性能关键、错误处理重要 |
| ApiMemory | ✓ 需要 | ApiImpl 内部埋点 | 内存操作性能关键、错误处理重要 |
| ApiStream | ✓ 需要 | ApiImpl 内部埋点 | 流同步性能关键、错误处理重要 |
| ApiEvent | ✓ 需要 | ApiImpl 内部埋点 | 事件同步性能关键、错误处理重要 |
| ApiDevice | ✓ 需要 | ApiImpl 内部埋点 | 设备操作错误处理重要 |
| ApiContext | ✓ 需要 | ApiImpl 内部埋点 | 上下文切换错误处理重要 |
| ApiIpc | ✓ 需要 | ApiImpl 内部埋点 | IPC 错误处理重要 |
| ApiNotify | ✓ 需要 | ApiImpl 内部埋点 | 通知等待性能关键 |
| ApiControlFlow | ✓ 需要 | ApiImpl 内部埋点 | 控制流错误处理重要 |
| ApiCallback | ✓ 需要 | ApiImpl 内部埋点 | 回调处理错误处理重要 |
| ApiMemoryQueue | ✓ 需要 | ApiImpl 内部埋点 | 队列操作错误处理重要 |
| ApiMemoryAdvanced | ✓ 需要 | ApiImpl 内部埋点 | 批量操作错误处理重要 |
| ApiTask | ✓ 需要 | ApiImpl 内部埋点 | 任务调度错误处理重要 |
| ApiDfx | ✗ 不需要 | 无需性能采集 | 维测功能，直接调用实现 |
| ApiMbuf | ✗ 不需要 | 无需性能采集 | 已存在且无装饰器，保持不变 |
| ApiSoma | ✗ 不需要 | 无需性能采集 | 已存在且无装饰器，保持不变 |

**结论**：13 个子类需要错误装饰器，3 个不需要。性能采集统一在 ApiImpl 内部实现。

#### 装饰器类数量估算（优化后）

- **错误装饰器**：13 个（ApiErrorDecoratorXxx）
- **性能装饰器**：✗ 0 个（去除，在 ApiImpl 内部集成）
- **日志装饰器**：✗ 0 个（去除，在 ApiImpl 内部集成）
- **总计**：13 个装饰器类（减少 26 个）

**优化效果**：装饰器数量从 39 个减少到 13 个（减少 67%）

#### 装饰器实现模式（优化：仅错误装饰器）

**统一装饰器基类模板**：

```cpp
// api_decorator_base.hpp (新增，模板基类)
template<typename ApiType>
class ApiDecoratorBase : public ApiType {
protected:
    ApiType *impl_;
    
public:
    explicit ApiDecoratorBase(ApiType *impl) : impl_(impl) {}
    virtual ~ApiDecoratorBase() { impl_ = nullptr; }
    
    void SetImpl(ApiType *impl) { impl_ = impl; }
};
```

**错误装饰器模板**：

```cpp
// api_error_decorator_template.hpp (新增)
template<typename ApiType>
class ApiErrorDecoratorTemplate : public ApiDecoratorBase<ApiType> {
public:
    using ApiDecoratorBase<ApiType>::ApiDecoratorBase;
    
    // 示例：DevMalloc 错误处理
    rtError_t DevMalloc(void **ptr, uint64_t size, rtMemType_t type,
                         uint16_t moduleId = MODULEID_RUNTIME) override {
        // 前置错误检查
        if (unlikely(ptr == nullptr)) {
            RT_LOG_ERROR("Null pointer");
            return ACL_ERROR_RT_INTERNAL_ERROR;
        }
        
        // 调用真实实现
        rtError_t ret = impl_->DevMalloc(ptr, size, type, moduleId);
        
        // 后置错误处理
        if (unlikely(ret != RT_ERROR_NONE)) {
            REPORT_FUNC_ERROR_REASON(ret);
            return GetRtExtErrCodeAndSetGlobalErr(ret);
        }
        
        return ret;
    }
    
    // 其他方法类似...
};
```

**具体装饰器实例**：

```cpp
// api_error_decorator_memory.hpp (新增)
class ApiErrorDecoratorMemory : public ApiErrorDecoratorTemplate<ApiMemory> {
public:
    using ApiErrorDecoratorTemplate<ApiMemory>::ApiErrorDecoratorTemplate;
    
    // 可以覆盖特定方法，添加特殊逻辑
    rtError_t DevMalloc(...) override {
        // 特殊的内存分配错误处理
        ...
    }
};
```

**性能采集集成到 ApiImpl**：

```cpp
// api_impl_memory.cc (改造：集成性能采集)
rtError_t ApiImplMemory::DevMalloc(void **devPtr, uint64_t size, rtMemType_t type, uint16_t moduleId) {
    // 性能采集埋点（如果开启）
    Profiler *profiler = Runtime::Instance()->Profiler_();
    if (unlikely(profiler != nullptr && profiler->GetApiProfEnable())) {
        profiler->CallApiBegin(RT_PROF_API_DEV_MALLOC, size);
    }
    
    // 真实实现逻辑
    rtError_t error = InternalDevMalloc(devPtr, size, type, moduleId);
    
    // 性能采集埋点（如果开启）
    if (unlikely(profiler != nullptr && profiler->GetApiProfEnable())) {
        profiler->CallApiEnd(error);
    }
    
    return error;
}

// api_impl_kernel.cc (改造：集成性能采集)
rtError_t ApiImplKernel::KernelLaunch(const void *stubFunc, uint32_t coreDim, 
    const rtArgsEx_t *argsInfo, Stream *stm, uint32_t flag, 
    const rtTaskCfgInfo_t *cfgInfo, bool isLaunchVec) {
    // 性能采集埋点
    Profiler *profiler = Runtime::Instance()->Profiler_();
    if (unlikely(profiler != nullptr && profiler->GetApiProfEnable())) {
        profiler->CallApiBegin(RT_PROF_API_KERNEL_LAUNCH);
    }
    
    // 真实实现逻辑
    rtError_t error = InternalKernelLaunch(...);
    
    // 性能采集埋点
    if (unlikely(profiler != nullptr && profiler->GetApiProfEnable())) {
        profiler->CallApiEnd(error, stm->Device_()->Id_());
    }
    
    return error;
}
```

**装饰器管理策略优化**：

为了减少装饰器类数量，可采用以下优化：

1. **模板特化**：使用模板生成装饰器，减少手写代码
2. **通用装饰器**：部分子类使用通用装饰器（ApiErrorDecoratorTemplate<ApiType>）
3. **按需特化**：只在需要特殊错误处理逻辑时特化装饰器

**优化后的装饰器数量**：
- **模板基类**：1 个（Error）
- **特化装饰器**：约 5-8 个（仅对关键子类特化，如 ApiMemory、ApiKernel）
- **通用装饰器**：约 5-8 个（直接使用模板，如 ApiControlFlow、ApiCallback）
- **总计**：约 10-15 个文件（减少 24-29 个文件）

### 3.3 Runtime 类改造（简化版）

#### 成员变量变化（优化后）

```cpp
class Runtime {
private:
    // ===== 对外接口（装饰后） =====
    ApiMemory *apiMem_;
    ApiStream *apiStream_;
    ApiKernel *apiKernel_;
    ApiModel *apiModel_;
    ApiEvent *apiEvent_;
    ApiDevice *apiDevice_;
    ApiContext *apiCtx_;
    ApiIpc *apiIpc_;
    ApiNotify *apiNotify_;
    ApiControlFlow *apiControlFlow_;
    ApiCallback *apiCallback_;
    ApiMemoryQueue *apiMemQueue_;
    ApiMemoryAdvanced *apiMemAdvanced_;
    ApiTask *apiTask_;
    ApiDfx *apiDfx_;                 // 无装饰器
    ApiMbuf *apiMbuf_;               // 已存在，无装饰器
    ApiSoma *apiSoma_;               // 已存在，无装饰器
    
    // ===== 真实实现（内部集成性能采集） =====
    ApiMemory *apiImplMem_;
    ApiStream *apiImplStream_;
    ApiKernel *apiImplKernel_;
    ...
    
    // ===== 错误装饰器实例（仅错误装饰器） =====
    ApiErrorDecoratorMemory *apiErrorMem_;
    ApiErrorDecoratorStream *apiErrorStream_;
    ApiErrorDecoratorKernel *apiErrorKernel_;
    ApiErrorDecoratorModel *apiErrorModel_;
    ApiErrorDecoratorEvent *apiErrorEvent_;
    ApiErrorDecoratorDevice *apiErrorDevice_;
    ApiErrorDecoratorContext *apiErrorCtx_;
    ApiErrorDecoratorIpc *apiErrorIpc_;
    ApiErrorDecoratorNotify *apiErrorNotify_;
    ApiErrorDecoratorControlFlow *apiErrorControlFlow_;
    ApiErrorDecoratorCallback *apiErrorCallback_;
    ApiErrorDecoratorMemoryQueue *apiErrorMemQueue_;
    ApiErrorDecoratorMemoryAdvanced *apiErrorMemAdvanced_;
    ApiErrorDecoratorTask *apiErrorTask_;
    
    // ✗ 不需要性能装饰器实例
    // ✗ 不需要日志装饰器实例
    
    Profiler *profiler_;  // 性能采集管理器（统一开关）
};
```

**优化效果**：
- 去除 26 个性能/日志装饰器成员变量
- Runtime 类成员变量减少约 50%

#### Instance() 方法实现

```cpp
// api_memory.hpp
class ApiMemory {
public:
    static ApiMemory *Instance() {
        const Runtime *rt = Runtime::Instance();
        if (unlikely(rt == nullptr)) {
            RT_LOG_ERROR("Runtime::Instance == nullptr");
            return nullptr;
        }
        return rt->ApiMemory_();
    }
};

// Runtime 类提供访问方法
ApiMemory *Runtime::ApiMemory_() const {
    return apiMem_;  // 返回错误装饰后的接口
}
```

#### 装饰器切换机制改造（简化版）

```cpp
// runtime.cc (改造：简化切换机制)
rtError_t Runtime::RuntimeApiProfilerStart(...) {
    // ===== 性能采集开启：只需设置开关 =====
    profiler_->SetApiProfEnable(true);
    
    // ✗ 不需要切换装饰器链！
    // ApiImpl 内部会根据开关判断是否采集性能
    
    // 开启底层性能采集
    profiler_->RuntimeProfilerStart();
    ...
}

rtError_t Runtime::RuntimeApiProfilerStop(...) {
    // ===== 性能采集关闭：只需关闭开关 =====
    profiler_->SetApiProfEnable(false);
    
    // ✗ 不需要恢复装饰器链！
    
    // 关闭底层性能采集
    profiler_->RuntimeProfilerStop();
    ...
}
```

**优化效果**：
- 装饰器切换逻辑大幅简化（从切换 13 个子类到仅设置开关）
- 不需要 Profiler 类管理子类性能装饰器实例
- 性能采集开启/关闭开销降低（无需切换装饰器链）

#### Profiler 类改造（简化版）

```cpp
// profiler.hpp (改造：去除子类装饰器管理)
class Profiler {
private:
    // ✗ 不需要子类性能装饰器实例
    
    bool apiProfEnable_;  // API 性能采集开关
    bool profLogEnable_;  // 性能日志开关
    
public:
    // 提供开关访问方法
    bool GetApiProfEnable() const { return apiProfEnable_; }
    void SetApiProfEnable(bool enable) { apiProfEnable_ = enable; }
    
    bool GetProfLogEnable() const { return profLogEnable_; }
    void SetProfLogEnable(bool enable) { profLogEnable_ = enable; }
    
    // 性能采集接口（供 ApiImpl 调用）
    void CallApiBegin(uint16_t profileType, uint64_t dataSize = 0, uint16_t cpyDirection = 0);
    void CallApiEnd(rtError_t retCode, uint32_t devId = UINT16_MAX);
};
```

**优化效果**：
- Profiler 类不再管理 26 个子类装饰器实例
- Profiler 类职责更清晰（仅管理性能采集开关和底层采集）

### 3.4 文件组织结构（优化版）

#### 新增文件列表（去除性能装饰器）

```
src/runtime/api/
├── api.hpp                     (废弃，保留兼容层)
├── api.cc                      (废弃)
├── api_c.h                     (保持不变)
├── api_c.cc                    (保持不变)
│
├── api_kernel.hpp              (新增，约 100-150 行)
├── api_kernel.cc               (新增)
├── api_model.hpp               (新增，约 80-120 行)
├── api_model.cc                (新增)
├── api_task.hpp                (新增，约 50-80 行)
├── api_task.cc                 (新增)
│
├── api_stream.hpp              (新增，约 60-100 行)
├── api_stream.cc               (新增)
├── api_event.hpp               (新增，约 50-80 行)
├── api_event.cc                (新增)
├── api_device.hpp              (新增，约 120-180 行)
├── api_device.cc               (新增)
├── api_context.hpp             (新增，约 40-60 行)
├── api_context.cc              (新增)
│
├── api_memory.hpp              (新增，约 150-200 行)
├── api_memory.cc               (新增)
├── api_memory_advanced.hpp     (新增，约 40-60 行)
├── api_memory_advanced.cc      (新增)
├── api_memory_queue.hpp        (新增，约 80-120 行)
├── api_memory_queue.cc         (新增)
│
├── api_ipc.hpp                 (新增，约 40-60 行)
├── api_ipc.cc                  (新增)
├── api_notify.hpp              (新增，约 60-100 行)
├── api_notify.cc               (新增)
│
├── api_control_flow.hpp        (新增，约 50-80 行)
├── api_control_flow.cc         (新增)
├── api_callback.hpp            (新增，约 40-60 行)
├── api_callback.cc             (新增)
│
├── api_dfx.hpp                 (新增，约 60-100 行)
├── api_dfx.cc                  (新增)
│
├── api_mbuf.hpp                (已存在，保持不变)
├── api_soma.hpp                (已存在，保持不变)
│
├── api_decorator_base.hpp      (新增模板基类，约 40 行)
├── api_error_decorator_template.hpp (新增模板，约 80 行)

src/runtime/core/src/api_impl/
├── api_impl.hpp                (重构，拆分为子类实现)
├── api_impl.cc                 (重构)
│
├── api_impl_kernel.hpp         (新增，约 150-200 行)
├── api_impl_kernel.cc          (新增，内部集成性能采集)
├── api_impl_model.hpp          (新增，约 100-150 行)
├── api_impl_model.cc           (新增，内部集成性能采集)
├── api_impl_task.hpp           (新增，约 80-120 行)
├── api_impl_task.cc            (新增，内部集成性能采集)
│
├── api_impl_stream.hpp         (新增，约 80-120 行)
├── api_impl_stream.cc          (新增，内部集成性能采集)
├── api_impl_event.hpp          (新增，约 60-100 行)
├── api_impl_event.cc           (新增，内部集成性能采集)
├── api_impl_device.hpp         (新增，约 180-250 行)
├── api_impl_device.cc          (新增，内部集成性能采集)
├── api_impl_context.hpp        (新增，约 50-80 行)
├── api_impl_context.cc         (新增，内部集成性能采集)
│
├── api_impl_memory.hpp         (新增，约 250-350 行)
├── api_impl_memory.cc          (新增，内部集成性能采集)
├── api_impl_memory_advanced.hpp (新增，约 60-100 行)
├── api_impl_memory_advanced.cc (新增，内部集成性能采集)
├── api_impl_memory_queue.hpp   (新增，约 100-150 行)
├── api_impl_memory_queue.cc    (新增，内部集成性能采集)
│
├── api_impl_ipc.hpp            (新增，约 60-100 行)
├── api_impl_ipc.cc             (新增，内部集成性能采集)
├── api_impl_notify.hpp         (新增，约 80-120 行)
├── api_impl_notify.cc          (新增，内部集成性能采集)
│
├── api_impl_control_flow.hpp   (新增，约 80-120 行)
├── api_impl_control_flow.cc    (新增，内部集成性能采集)
├── api_impl_callback.hpp       (新增，约 60-100 行)
├── api_impl_callback.cc        (新增，内部集成性能采集)
│
├── api_impl_dfx.hpp            (新增，约 80-120 行)
├── api_impl_dfx.cc             (新增)
│
├── api_impl_mbuf.hpp           (已存在，保持不变)
├── api_impl_soma.hpp           (已存在，保持不变)
│
├── api_decorator.hpp           (废弃)
├── api_error.hpp               (重构为模板)
│
├── api_error_decorator_memory.hpp  (新增特化装饰器，约 120-200 行)
├── api_error_decorator_kernel.hpp  (新增特化装饰器，约 150-250 行)
├── api_error_decorator_stream.hpp  (新增特化装饰器，约 80-150 行)
├── api_error_decorator_model.hpp   (新增特化装饰器，约 100-180 行)
├── api_error_decorator_device.hpp  (新增特化装饰器，约 120-200 行)
├── ... (其他特化错误装饰器，约 8-10 个)

src/runtime/core/src/profiler/
├── profiler.hpp                (改造，去除子类装饰器管理)
├── profiler.cc                 (改造)
│
├── ✗ 删除所有性能装饰器文件
├── ✗ 删除所有日志装饰器文件
```

#### 文件总数量估算（优化后）

| 类型 | 文件数 | 平均行数 | 总行数估算 | 对比原设计 |
|------|-------|---------|----------|-----------|
| 子 API 接口类 | 15 × 2 = 30 | 60-200 | ~1800-3000 | 相同 |
| 子 API 实现类 | 15 × 2 = 30 | 80-350 | ~3000-4500 | 相同 |
| 装饰器模板基类 | 2 | 40-80 | ~80-160 | 减少 2 个 |
| 特化错误装饰器 | 13 × 2 = 26 | 80-250 | ~2000-3200 | 减少 26 个 |
| ✗ 性能装饰器 | 0 | - | 0 | 减少 26 个（-2600 行） |
| ✗ 日志装饰器 | 0 | - | 0 | 减少 26 个（-1950 行） |
| Runtime/Profiler改造 | 4 | - | ~300-500 | 减少 ~200 行 |
| **总计** | **~92 文件** | - | **~7200-9800 行** | 减少 ~4100-5500 行 |

**对比原 Api 类**：
- 原 api.hpp：846 行
- 原 api_impl.hpp：818 行
- 原 api_error.hpp：~700 行
- 原 api_decorator.hpp：~700 行
- 原 profile 装饰器：~2253 行
- **原总计**：~4517 行

**拆分后总行数对比**：
- 原设计（保留性能装饰器）：~11000-15300 行（增加 3-4 倍）
- 优化设计（去除性能装饰器）：~7200-9800 行（增加 1.6-2.2 倍）

**优化效果**：
- 文件数量减少：146 → 92（减少 37%）
- 代码总行数减少：~4100-5500 行（减少 37-36%）
- 装饰器类数量减少：39 → 13（减少 67%）

### 3.5 调用流程图（补充）

#### 原方案调用流程图（三层装饰器）

```mermaid
graph TD
    A[用户代码<br/>rtMalloc] --> B[Api::Instance]
    B --> C[Runtime::Api_]
    C --> D[apiError_<br/>ApiErrorDecorator]
    D --> E{性能采集<br/>开启?}
    E -->|开启| F[impl_<br/>ApiProfileDecorator]
    E -->|关闭| G[impl_<br/>ApiImpl]
    F --> H[impl_<br/>ApiImpl]
    G --> H
    H --> I[真实实现<br/>InternalDevMalloc]
    
    style A fill:#e1f5ff
    style D fill:#ffe1e1
    style F fill:#e1ffe1
    style G fill:#e1ffe1
    style H fill:#fff4e1
    style I fill:#f0f0f0
    
    注释1: 三层装饰器链<br/>错误装饰 → 性能装饰 → 实现
    注释2: 性能采集开启时需切换装饰器链<br/>apiError_->SetImpl(ApiProfileDecorator)
```

**原方案调用路径**：
```
用户代码 → Api::Instance() → Runtime::Api_() 
→ apiError_ (错误装饰器) → impl_ (性能装饰器或直接到实现)
→ ApiImpl → 真实实现
```

**装饰器切换时机**：
- `RuntimeApiProfilerStart()`：切换装饰器链（apiError_->SetImpl(ApiProfileDecorator))
- `RuntimeApiProfilerStop()`：恢复装饰器链（apiError_->SetImpl(ApiImpl))

#### 优化方案调用流程图（两层装饰器）

```mermaid
graph TD
    A[用户代码<br/>rtMalloc] --> B[ApiMemory::Instance]
    B --> C[Runtime::ApiMemory_]
    C --> D[apiMem_<br/>ApiErrorDecoratorMemory]
    D --> E[impl_<br/>ApiImplMemory]
    E --> F{性能采集<br/>开关判断}
    F -->|开启| G[CallApiBegin]
    F -->|关闭| H[跳过性能采集]
    G --> I[InternalDevMalloc]
    H --> I
    I --> J{性能采集<br/>开关判断}
    J -->|开启| K[CallApiEnd]
    J -->|关闭| L[跳过性能采集]
    K --> M[返回结果]
    L --> M
    
    style A fill:#e1f5ff
    style D fill:#ffe1e1
    style E fill:#fff4e1
    style I fill:#f0f0f0
    
    注释1: 两层装饰器链<br/>错误装饰 → 实现（内部集成性能采集）
    注释2: 性能采集通过开关判断<br/>无需装饰器切换
```

**优化方案调用路径**：
```
用户代码 → ApiMemory::Instance() → Runtime::ApiMemory_()
→ apiMem_ (错误装饰器) → impl_ (ApiImplMemory)
→ 开关判断 → CallApiBegin (可选) → 真实实现 → CallApiEnd (可选) → 返回
```

**性能采集开启/关闭**：
- `RuntimeApiProfilerStart()`：仅设置开关（profiler_->SetApiProfEnable(true))
- `RuntimeApiProfilerStop()`：仅关闭开关（profiler_->SetApiProfEnable(false))

#### 调用流程对比图

```mermaid
graph LR
    subgraph 原方案_三层装饰器
        A1[用户代码] --> B1[Api::Instance]
        B1 --> C1[错误装饰器]
        C1 --> D1{性能装饰器}
        D1 --> E1[ApiImpl]
        E1 --> F1[真实实现]
    end
    
    subgraph 优化方案_两层装饰器
        A2[用户代码] --> B2[ApiMemory::Instance]
        B2 --> C2[错误装饰器]
        C2 --> D2[ApiImpl]
        D2 --> E2{开关判断}
        E2 -->|开启| F2[性能采集]
        E2 -->|关闭| G2[跳过]
        F2 --> H2[真实实现]
        G2 --> H2
    end
    
    style A1 fill:#e1f5ff
    style A2 fill:#e1f5ff
    style C1 fill:#ffe1e1
    style C2 fill:#ffe1e1
    style D1 fill:#e1ffe1
    style D2 fill:#fff4e1
    style E1 fill:#fff4e1
    style F1 fill:#f0f0f0
    style H2 fill:#f0f0f0
```

#### 性能采集开启时调用流程对比

```mermaid
graph TD
    subgraph 原方案_性能采集开启
        A1[DevMalloc调用] --> B1[错误装饰器<br/>前置检查]
        B1 --> C1[性能装饰器<br/>CallApiBegin]
        C1 --> D1[ApiImpl<br/>真实实现]
        D1 --> E1[性能装饰器<br/>CallApiEnd]
        E1 --> F1[错误装饰器<br/>后置处理]
        F1 --> G1[返回结果]
    end
    
    subgraph 优化方案_性能采集开启
        A2[DevMalloc调用] --> B2[错误装饰器<br/>前置检查]
        B2 --> C2[ApiImpl<br/>开关判断]
        C2 --> D2[CallApiBegin]
        D2 --> E2[真实实现]
        E2 --> F2[CallApiEnd]
        F2 --> G2[错误装饰器<br/>后置处理]
        G2 --> H2[返回结果]
    end
    
    style A1 fill:#e1f5ff
    style A2 fill:#e1f5ff
    style B1 fill:#ffe1e1
    style B2 fill:#ffe1e1
    style C1 fill:#e1ffe1
    style C2 fill:#fff4e1
    style D1 fill:#fff4e1
    style D2 fill:#fff4e1
    style E1 fill:#e1ffe1
    style E2 fill:#fff4e1
    style F1 fill:#ffe1e1
    style F2 fill:#fff4e1
    style G1 fill:#f0f0f0
    style G2 fill:#f0f0f0
    
    T1[时间开销<br/>约15-25ns] -.-> G1
    T2[时间开销<br/>约15-25ns] -.-> H2
```

#### 性能采集关闭时调用流程对比

```mermaid
graph TD
    subgraph 原方案_性能采集关闭
        A1[DevMalloc调用] --> B1[错误装饰器<br/>前置检查]
        B1 --> C1[性能装饰器<br/>空调用<br/>开销~5-10ns]
        C1 --> D1[ApiImpl<br/>真实实现]
        D1 --> E1[性能装饰器<br/>空调用<br/>开销~5-10ns]
        E1 --> F1[错误装饰器<br/>后置处理]
        F1 --> G1[返回结果]
    end
    
    subgraph 优化方案_性能采集关闭
        A2[DevMalloc调用] --> B2[错误装饰器<br/>前置检查]
        B2 --> C2[ApiImpl<br/>开关判断<br/>开销~1-2ns]
        C2 --> D2[真实实现]
        D2 --> E2[开关判断<br/>开销~1-2ns]
        E2 --> F2[错误装饰器<br/>后置处理]
        F2 --> G2[返回结果]
    end
    
    style A1 fill:#e1f5ff
    style A2 fill:#e1f5ff
    style B1 fill:#ffe1e1
    style B2 fill:#ffe1e1
    style C1 fill:#e1ffe1
    style C2 fill:#fff4e1
    style D1 fill:#fff4e1
    style D2 fill:#fff4e1
    style E1 fill:#e1ffe1
    style E2 fill:#fff4e1
    style F1 fill:#ffe1e1
    style F2 fill:#ffe1e1
    style G1 fill:#f0f0f0
    style G2 fill:#f0f0f0
    
    T1[时间开销<br/>约15-20ns<br/>性能装饰器开销~5-10ns] -.-> G1
    T2[时间开销<br/>约15-17ns<br/>开关判断开销~1-2ns] -.-> G2
    
    注释: 优化方案性能采集关闭时<br/>开销降低80-90%
```

#### Runtime 初始化流程图（优化版）

```mermaid
graph TD
    A[Runtime::Init] --> B[创建真实实现<br/>apiImplMem_ = new ApiImplMemory]
    B --> C[创建错误装饰器<br/>apiErrorMem_ = new ApiErrorDecoratorMemory<br/>apiImplMem_]
    C --> D[设置对外接口<br/>apiMem_ = apiErrorMem_]
    D --> E{继续创建<br/>其他子类}
    E -->|是| F[创建 ApiImplStream<br/>ApiImplKernel<br/>...]
    F --> G[创建错误装饰器<br/>apiErrorStream_<br/>apiErrorKernel_<br/>...]
    G --> H[设置对外接口<br/>apiStream_<br/>apiKernel_<br/>...]
    H --> E
    E -->|否| I[初始化 Profiler<br/>profiler_ = new Profiler]
    I --> J[完成]
    
    style A fill:#e1f5ff
    style B fill:#fff4e1
    style C fill:#ffe1e1
    style D fill:#e1ffe1
    style I fill:#f0f0f0
    style J fill:#e1f5ff
    
    注释1: 共创建13个子类实现<br/>+ 13个错误装饰器
    注释2: 不创建性能装饰器<br/>性能采集在ApiImpl内部
```

#### Api::Instance() vs ApiMemory::Instance() 对比

```mermaid
graph TD
    subgraph 原方案_Api::Instance
        A1[Api::Instance] --> B1[Runtime::Instance<br/>获取Runtime单例]
        B1 --> C1[Runtime::Api_]
        C1 --> D1[返回 api_<br/>ApiErrorDecorator]
        D1 --> E1[用户调用方法<br/>api_->DevMalloc]
        E1 --> F1[错误装饰器转发<br/>impl_->DevMalloc]
        F1 --> G1[性能装饰器转发<br/>impl_->DevMalloc]
        G1 --> H1[ApiImpl执行<br/>真实实现]
    end
    
    subgraph 优化方案_ApiMemory::Instance
        A2[ApiMemory::Instance] --> B2[Runtime::Instance<br/>获取Runtime单例]
        B2 --> C2[Runtime::ApiMemory_]
        C2 --> D2[返回 apiMem_<br/>ApiErrorDecoratorMemory]
        D2 --> E2[用户调用方法<br/>apiMem_->DevMalloc]
        E2 --> F2[错误装饰器转发<br/>impl_->DevMalloc]
        F2 --> G2[ApiImplMemory执行<br/>开关判断 + 真实实现]
    end
    
    style A1 fill:#e1f5ff
    style A2 fill:#e1f5ff
    style B1 fill:#fff4e1
    style B2 fill:#fff4e1
    style D1 fill:#ffe1e1
    style D2 fill:#ffe1e1
    style F1 fill:#ffe1e1
    style F2 fill:#ffe1e1
    style G1 fill:#e1ffe1
    style G2 fill:#fff4e1
    style H1 fill:#f0f0f0
    style G2 fill:#fff4e1
    
    L1[调用层数<br/>单例 + 3层装饰器] -.-> H1
    L2[调用层数<br/>单例 + 1层装饰器] -.-> G2
    
    注释: 优化方案调用层数更少<br/>性能开销降低
```

#### 装饰器切换机制对比图

```mermaid
graph TD
    subgraph 原方案_装饰器切换
        A1[RuntimeApiProfilerStart] --> B1[获取性能装饰器<br/>profileMem = profiler_->GetProfileDecoratorMemory]
        B1 --> C1[切换13个子类装饰器链<br/>apiErrorMem_->SetImpl profileMem]
        C1 --> D1[切换其他12个子类<br/>apiErrorStream_->SetImpl<br/>apiErrorKernel_->SetImpl<br/>...]
        D1 --> E1[设置性能采集标志<br/>profiler_->SetApiProfEnable true]
        
        A1_stop[RuntimeApiProfilerStop] --> B1_stop[恢复13个子类装饰器链<br/>apiErrorMem_->SetImpl apiImplMem_]
        B1_stop --> C1_stop[恢复其他12个子类<br/>apiErrorStream_->SetImpl<br/>apiErrorKernel_->SetImpl<br/>...]
        C1_stop --> D1_stop[关闭性能采集标志<br/>profiler_->SetApiProfEnable false]
    end
    
    subgraph 优化方案_开关控制
        A2[RuntimeApiProfilerStart] --> B2[仅设置性能采集开关<br/>profiler_->SetApiProfEnable true]
        B2 --> C2[无需切换装饰器<br/>直接返回]
        
        A2_stop[RuntimeApiProfilerStop] --> B2_stop[仅关闭性能采集开关<br/>profiler_->SetApiProfEnable false]
        B2_stop --> C2_stop[无需恢复装饰器<br/>直接返回]
    end
    
    style A1 fill:#e1f5ff
    style A2 fill:#e1f5ff
    style C1 fill:#ffe1e1
    style D1 fill:#ffe1e1
    style B2 fill:#e1ffe1
    style B2_stop fill:#e1ffe1
    style A1_stop fill:#e1f5ff
    style A2_stop fill:#e1f5ff
    
    T1[复杂度<br/>需切换13个装饰器链<br/>代码量大] -.-> D1
    T2[复杂度<br/>仅设置1个开关<br/>代码量小] -.-> C2
    
    注释: 优化方案装饰器切换<br/>复杂度大幅降低
```

#### 完整调用链路图（优化方案示例）

```mermaid
sequenceDiagram
    participant User as 用户代码
    participant ApiMemory as ApiMemory::Instance
    participant Runtime as Runtime::ApiMemory_
    participant ErrorDec as ApiErrorDecoratorMemory
    participant Impl as ApiImplMemory
    participant Profiler as Profiler开关
    participant Internal as InternalDevMalloc
    
    User->>ApiMemory: rtMalloc(ptr, size, type)
    ApiMemory->>Runtime: Instance()
    Runtime-->>ApiMemory: 返回 apiMem_
    ApiMemory-->>User: apiMem_ (错误装饰器)
    
    User->>ErrorDec: DevMalloc(ptr, size, type)
    Note over ErrorDec: 前置错误检查<br/>if (ptr == nullptr) return error
    ErrorDec->>Impl: impl_->DevMalloc(ptr, size, type)
    
    Impl->>Profiler: GetApiProfEnable()
    Profiler-->>Impl: 返回开关状态
    
    alt 性能采集开启
        Impl->>Profiler: CallApiBegin(RT_PROF_API_DEV_MALLOC)
        Note over Profiler: 记录开始时间戳
    else 性能采集关闭
        Note over Impl: 跳过性能采集<br/>开销~1-2ns
    end
    
    Impl->>Internal: InternalDevMalloc(ptr, size, type)
    Note over Internal: 真实内存分配逻辑<br/>~100-1000ns
    Internal-->>Impl: 返回结果
    
    alt 性能采集开启
        Impl->>Profiler: CallApiEnd(retCode)
        Note over Profiler: 记录结束时间戳
    else 性能采集关闭
        Note over Impl: 跳过性能采集
    end
    
    Impl-->>ErrorDec: 返回结果
    Note over ErrorDec: 后置错误处理<br/>if (ret != SUCCESS) log error
    ErrorDec-->>User: 返回最终结果
```

### 3.6 性能保持策略（优化版）

#### 虚函数调用开销分析（优化后）

**调用路径对比**：

| 方案 | 调用路径 | 层数 | 预估开销 | 性能采集开关判断 |
|------|---------|------|---------|---------------|
| 原方案 | Api::Instance()->DevMalloc() | 单例 + 1 层虚函数 | ~15-20ns | ✗ 无（在装饰器内） |
| 方案1 | Api::Instance()->DevMalloc() | 单例 + 2 层虚函数（转发） | ~16-22ns (+5%) | ✗ 无（在装饰器内） |
| 方案2优化 | ApiMemory::Instance()->DevMalloc() | 单例 + 1 层虚函数 | ~15-20ns (一致) | ✓ 有（在 ApiImpl 内） |
| 方案3新 | ApiMemory::Instance()->DevMalloc() | 单例 + 1 层虚函数 | ~15-20ns (一致) | ✓ 有（在 ApiImpl 内） |
| 方案3旧 | Api::Instance()->DevMalloc() | 单例 + 2 层虚函数（转发） | ~16-22ns (+5%) | ✓ 有（在 ApiImpl 内） |

**优化效果**：
- 方案2优化（去除性能装饰器）性能与原方案一致
- 性能采集开关判断开销极小（仅 ~1-2ns，且仅在开启时）

#### 性能采集开关判断开销分析

**ApiImpl 内部性能采集逻辑**：

```cpp
rtError_t ApiImplMemory::DevMalloc(...) {
    // 性能采集开关判断（极小开销）
    Profiler *profiler = Runtime::Instance()->Profiler_();  // ~10-15ns（单例访问）
    if (unlikely(profiler != nullptr && profiler->GetApiProfEnable())) {
        // 仅在开启时才执行以下代码（~5-10ns）
        profiler->CallApiBegin(...);
    }
    
    // 真实实现（主要开销）
    rtError_t error = InternalDevMalloc(...);  // ~100-1000ns
    
    // 性能采集开关判断
    if (unlikely(profiler != nullptr && profiler->GetApiProfEnable())) {
        profiler->CallApiEnd(...);  // ~5-10ns
    }
    
    return error;
}
```

**开销分析**：
- **性能采集关闭时**：仅增加 2 次开关判断 → ~1-2ns（几乎无开销）
- **性能采集开启时**：增加 CallApiBegin/End → ~10-20ns（占主要开销的 1-2%）

**对比原方案**：
- 原方案：性能采集在装饰器内，无论是否开启都有装饰器开销（~5-10ns）
- 优化方案：性能采集在 ApiImpl 内，关闭时几乎无开销（~1-2ns）

**结论**：优化方案性能采集关闭时开销更低。

#### 单例访问开销分析

**Instance() 实现对比**：

```cpp
// 原 Api::Instance()
Api *Api::Instance() {
    const Runtime *rt = Runtime::Instance();  // 1 次单例访问
    if (unlikely(rt == nullptr)) return nullptr;
    return rt->Api_();  // 1 次成员访问
}
// 预估开销：~10-15ns

// 新 ApiMemory::Instance()
ApiMemory *ApiMemory::Instance() {
    const Runtime *rt = Runtime::Instance();  // 1 次单例访问
    if (unlikely(rt == nullptr)) return nullptr;
    return rt->ApiMemory_();  // 1 次成员访问
}
// 预估开销：~10-15ns (完全一致)
```

**结论**：单例访问开销不变。

#### 内存布局优化（去除性能装饰器）

**装饰器内存布局（优化后）**：

```
ApiErrorDecoratorMemory 对象布局：
┌─────────────────────────────────┐
│ vptr (虚函数表指针)               │ 8 bytes
│ impl_ (指向 ApiImpl 实例)         │ 8 bytes
└─────────────────────────────────┘
总大小：约 16 bytes（减少，无性能装饰器）

ApiImplMemory 对象布局：
┌─────────────────────────────────┐
│ vptr (虚函数表指针)               │ 8 bytes
│ (其他成员)                        │ -
└─────────────────────────────────┘
总大小：约 16-32 bytes（增加性能采集逻辑，但逻辑代码不占对象内存）

调用 DevMalloc() 时的内存访问：
1. 访问 apiMem_ 指针 (从 Runtime 对象) → 1 次内存访问
2. 访问 vptr (从 ApiErrorDecoratorMemory 对象) → 1 次内存访问
3. 调用虚函数 DevMalloc() → 虚函数调用开销
4. 在 DevMalloc() 内访问 impl_ → 1 次内存访问
5. 访问 impl_->vptr → 1 次内存访问
6. 调用 impl_->DevMalloc() → 虚函数调用开销
7. 在 impl_->DevMalloc() 内访问 profiler_ → 1 次内存访问（性能采集开关判断）

总内存访问：5 次 + 2 层虚函数调用（性能采集关闭时）
总内存访问：7 次 + 2 层虚函数调用（性能采集开启时）
```

**对比原方案**：
- 原方案（三层装饰器）：7-9 次内存访问 + 3 层虚函数调用
- 优化方案（两层装饰器）：5-7 次内存访问 + 2 层虚函数调用

**结论**：优化方案内存访问次数减少，性能略优。

#### 编译性能改善估算（优化后）

**编译依赖关系变化**：

| 场景 | 原方案 | 拆分后（保留性能装饰器） | 拆分后（去除性能装饰器） | 改善 |
|------|--------|------------------------|-------------------------|------|
| 修改 Memory API | 重编译 api.hpp + api_impl.hpp + api_error.hpp + 性能装饰器 → 4 个大文件 | 重编译 api_memory.hpp + api_impl_memory.hpp + 装饰器 → 3 个小文件 | 重编译 api_memory.hpp + api_impl_memory.hpp + 错误装饰器 → 3 个小文件 | 编译时间减少约 60-70% |
| 修改 Stream API | 同上 | 同上 | 同上 | 编译时间减少约 60-70% |
| 修改性能采集逻辑 | 重编译所有性能装饰器 → 大量文件 | 重编译所有性能装饰器 → 大量文件 | 重编译 api_impl_*.cc → 15 个文件 | 编译时间减少约 50-60% |
| 修改所有 API | 重编译所有大文件 | 重编译所有小文件 | 重编译所有小文件 | 编译时间相近 |

**优化效果**：修改性能采集逻辑时，编译性能显著提升（因无需重编译 26 个装饰器文件）。

**结论**：去除性能装饰器后，编译性能改善更显著。

---

### 3.7 可裁剪设计（新增）

#### 功能域裁剪分类

基于使用频率和场景需求，将 15 个子类分为以下裁剪类别：

| 裁剪类别 | 子类 | 理由 | 默认编译 |
|---------|------|------|---------|
| **核心类（不可裁剪）** | ApiKernel | 算子执行核心功能，所有场景必需 | ✓ 必须编译 |
| | ApiMemory | 内存管理核心功能，所有场景必需 | ✓ 必须编译 |
| | ApiStream | 流同步核心功能，所有场景必需 | ✓ 必须编译 |
| | ApiDevice | 设备管理核心功能，所有场景必需 | ✓ 必须编译 |
| | ApiContext | 上下文管理核心功能，所有场景必需 | ✓ 必须编译 |
| **常用类（可选裁剪）** | ApiEvent | 事件同步常用功能，大部分场景需要 | ✓ 默认编译 |
| | ApiModel | 模型执行常用功能，大部分场景需要 | ✓ 默认编译 |
| **特定场景类（可裁剪）** | ApiMemoryQueue | 内存队列功能，仅特定场景需要 | ✗ 默认裁剪 |
| | ApiNotify | 通知功能，仅特定场景需要 | ✗ 默认裁剪 |
| | ApiControlFlow | 控制流功能，仅特定场景需要 | ✗ 默认裁剪 |
| | ApiCallback | 回调功能，仅特定场景需要 | ✗ 默认裁剪 |
| | ApiIpc | IPC功能，仅特定场景需要 | ✗ 默认裁剪 |
| | ApiTask | 任务调度功能，仅特定场景需要 | ✗ 默认裁剪 |
| | ApiMemoryAdvanced | 批量拷贝功能，仅特定场景需要 | ✗ 默认裁剪 |
| **维测类（可选）** | ApiDfx | 维测功能，生产环境可裁剪 | ✗ 默认裁剪 |
| **已拆分类（独立）** | ApiMbuf | 已存在，保持独立编译选项 | ✓ 默认编译 |
| | ApiSoma | 已存在，保持独立编译选项 | ✓ 默认编译 |

**裁剪类别总结**：
- **不可裁剪**：5 个核心类（Kernel、Memory、Stream、Device、Context）
- **可选裁剪**：2 个常用类（Event、Model）
- **可裁剪**：9 个特定场景类（MemoryQueue、Notify、ControlFlow、Callback、Ipc、Task、MemoryAdvanced、Dfx、+Mbuf/Soma独立）

#### CMake 编译选项设计

```cmake
# cmake/runtime_features.cmake (新增)

# ===== 核心类（不可裁剪） =====
set(RUNTIME_ENABLE_KERNEL ON CACHE BOOL "Enable Kernel API (core feature, cannot disable)")
set(RUNTIME_ENABLE_MEMORY ON CACHE BOOL "Enable Memory API (core feature, cannot disable)")
set(RUNTIME_ENABLE_STREAM ON CACHE BOOL "Enable Stream API (core feature, cannot disable)")
set(RUNTIME_ENABLE_DEVICE ON CACHE BOOL "Enable Device API (core feature, cannot disable)")
set(RUNTIME_ENABLE_CONTEXT ON CACHE BOOL "Enable Context API (core feature, cannot disable)")

# ===== 常用类（可选裁剪） =====
set(RUNTIME_ENABLE_EVENT ON CACHE BOOL "Enable Event API (optional, default ON)")
set(RUNTIME_ENABLE_MODEL ON CACHE BOOL "Enable Model API (optional, default ON)")

# ===== 特定场景类（可裁剪） =====
set(RUNTIME_ENABLE_MEMORY_QUEUE OFF CACHE BOOL "Enable MemoryQueue API (optional, default OFF)")
set(RUNTIME_ENABLE_NOTIFY OFF CACHE BOOL "Enable Notify API (optional, default OFF)")
set(RUNTIME_ENABLE_CONTROL_FLOW OFF CACHE BOOL "Enable ControlFlow API (optional, default OFF)")
set(RUNTIME_ENABLE_CALLBACK OFF CACHE BOOL "Enable Callback API (optional, default OFF)")
set(RUNTIME_ENABLE_IPC OFF CACHE BOOL "Enable IPC API (optional, default OFF)")
set(RUNTIME_ENABLE_TASK OFF CACHE BOOL "Enable Task API (optional, default OFF)")
set(RUNTIME_ENABLE_MEMORY_ADVANCED OFF CACHE BOOL "Enable MemoryAdvanced API (optional, default OFF)")

# ===== 维测类（可选） =====
set(RUNTIME_ENABLE_DFX OFF CACHE BOOL "Enable Dfx API (optional, default OFF)")

# ===== 已拆分类（独立） =====
set(RUNTIME_ENABLE_MBUF ON CACHE BOOL "Enable Mbuf API (independent, default ON)")
set(RUNTIME_ENABLE_SOMA ON CACHE BOOL "Enable Soma API (independent, default ON)")

# ===== 功能组合选项 =====
# 最小裁剪配置（仅核心功能）
option(RUNTIME_MINIMAL "Minimal runtime (core features only)" OFF)

# 完整配置（所有功能）
option(RUNTIME_FULL "Full runtime (all features)" OFF)

# 根据组合选项设置各个功能
if(RUNTIME_MINIMAL)
    set(RUNTIME_ENABLE_EVENT OFF)
    set(RUNTIME_ENABLE_MODEL OFF)
    set(RUNTIME_ENABLE_MBUF OFF)
    set(RUNTIME_ENABLE_SOMA OFF)
    # 其他可选类默认 OFF
endif()

if(RUNTIME_FULL)
    set(RUNTIME_ENABLE_EVENT ON)
    set(RUNTIME_ENABLE_MODEL ON)
    set(RUNTIME_ENABLE_MEMORY_QUEUE ON)
    set(RUNTIME_ENABLE_NOTIFY ON)
    set(RUNTIME_ENABLE_CONTROL_FLOW ON)
    set(RUNTIME_ENABLE_CALLBACK ON)
    set(RUNTIME_ENABLE_IPC ON)
    set(RUNTIME_ENABLE_TASK ON)
    set(RUNTIME_ENABLE_MEMORY_ADVANCED ON)
    set(RUNTIME_ENABLE_DFX ON)
    set(RUNTIME_ENABLE_MBUF ON)
    set(RUNTIME_ENABLE_SOMA ON)
endif()
```

#### 编译文件裁剪策略

```cmake
# src/runtime/api/CMakeLists.txt (改造)

# ===== 核心类（必须编译） =====
list(APPEND API_CORE_FILES
    api_kernel.cpp
    api_memory.cpp
    api_stream.cpp
    api_device.cpp
    api_context.cpp
)

# ===== 常用类（条件编译） =====
if(RUNTIME_ENABLE_EVENT)
    list(APPEND API_COMMON_FILES api_event.cpp)
endif()

if(RUNTIME_ENABLE_MODEL)
    list(APPEND API_COMMON_FILES api_model.cpp)
endif()

# ===== 特定场景类（条件编译） =====
if(RUNTIME_ENABLE_MEMORY_QUEUE)
    list(APPEND API_OPTIONAL_FILES api_memory_queue.cpp)
endif()

if(RUNTIME_ENABLE_NOTIFY)
    list(APPEND API_OPTIONAL_FILES api_notify.cpp)
endif()

if(RUNTIME_ENABLE_CONTROL_FLOW)
    list(APPEND API_OPTIONAL_FILES api_control_flow.cpp)
endif()

if(RUNTIME_ENABLE_CALLBACK)
    list(APPEND API_OPTIONAL_FILES api_callback.cpp)
endif()

if(RUNTIME_ENABLE_IPC)
    list(APPEND API_OPTIONAL_FILES api_ipc.cpp)
endif()

if(RUNTIME_ENABLE_TASK)
    list(APPEND API_OPTIONAL_FILES api_task.cpp)
endif()

if(RUNTIME_ENABLE_MEMORY_ADVANCED)
    list(APPEND API_OPTIONAL_FILES api_memory_advanced.cpp)
endif()

# ===== 维测类（条件编译） =====
if(RUNTIME_ENABLE_DFX)
    list(APPEND API_OPTIONAL_FILES api_dfx.cpp)
endif()

# ===== 已拆分类（独立编译） =====
if(RUNTIME_ENABLE_MBUF)
    list(APPEND API_INDEPENDENT_FILES api_mbuf.cpp)
endif()

if(RUNTIME_ENABLE_SOMA)
    list(APPEND API_INDEPENDENT_FILES api_soma.cpp)
endif()

# ===== 装饰器文件（根据子类裁剪） =====
# 错误装饰器（对应子类裁剪）
if(RUNTIME_ENABLE_MEMORY)
    list(APPEND DECORATOR_FILES api_error_decorator_memory.cpp)
endif()

if(RUNTIME_ENABLE_KERNEL)
    list(APPEND DECORATOR_FILES api_error_decorator_kernel.cpp)
endif()

# ... 其他装饰器文件根据对应子类裁剪

# ===== 合并所有文件 =====
set(API_ALL_FILES
    ${API_CORE_FILES}
    ${API_COMMON_FILES}
    ${API_OPTIONAL_FILES}
    ${API_INDEPENDENT_FILES}
    ${DECORATOR_FILES}
)

# ===== 编译目标 =====
add_library(runtime_api ${API_ALL_FILES})
```

#### Runtime 类裁剪处理

```cpp
// runtime.hpp (改造：条件编译成员变量)
class Runtime {
private:
    // ===== 核心类成员（必须存在） =====
    ApiKernel *apiKernel_;          // 必须存在
    ApiMemory *apiMemory_;          // 必须存在
    ApiStream *apiStream_;          // 必须存在
    ApiDevice *apiDevice_;          // 必须存在
    ApiContext *apiContext_;        // 必须存在
    
    // ===== 常用类成员（条件编译） =====
#ifdef RUNTIME_ENABLE_EVENT
    ApiEvent *apiEvent_;
#endif

#ifdef RUNTIME_ENABLE_MODEL
    ApiModel *apiModel_;
#endif
    
    // ===== 特定场景类成员（条件编译） =====
#ifdef RUNTIME_ENABLE_MEMORY_QUEUE
    ApiMemoryQueue *apiMemoryQueue_;
#endif

#ifdef RUNTIME_ENABLE_NOTIFY
    ApiNotify *apiNotify_;
#endif

#ifdef RUNTIME_ENABLE_CONTROL_FLOW
    ApiControlFlow *apiControlFlow_;
#endif

#ifdef RUNTIME_ENABLE_CALLBACK
    ApiCallback *apiCallback_;
#endif

#ifdef RUNTIME_ENABLE_IPC
    ApiIpc *apiIpc_;
#endif

#ifdef RUNTIME_ENABLE_TASK
    ApiTask *apiTask_;
#endif

#ifdef RUNTIME_ENABLE_MEMORY_ADVANCED
    ApiMemoryAdvanced *apiMemoryAdvanced_;
#endif

#ifdef RUNTIME_ENABLE_DFX
    ApiDfx *apiDfx_;
#endif

#ifdef RUNTIME_ENABLE_MBUF
    ApiMbuf *apiMbuf_;              // 已存在，保持条件编译
#endif

#ifdef RUNTIME_ENABLE_SOMA
    ApiSoma *apiSoma_;              // 已存在，保持条件编译
#endif
    
    // ===== 对应的错误装饰器成员（条件编译） =====
#ifdef RUNTIME_ENABLE_MEMORY
    ApiErrorDecoratorMemory *apiErrorMemory_;
#endif

#ifdef RUNTIME_ENABLE_KERNEL
    ApiErrorDecoratorKernel *apiErrorKernel_;
#endif

// ... 其他装饰器成员根据子类裁剪
    
public:
    // ===== 访问方法（核心类必须提供） =====
    ApiKernel *ApiKernel_() const { return apiKernel_; }
    ApiMemory *ApiMemory_() const { return apiMemory_; }
    ApiStream *ApiStream_() const { return apiStream_; }
    ApiDevice *ApiDevice_() const { return apiDevice_; }
    ApiContext *ApiContext_() const { return apiContext_; }
    
    // ===== 访问方法（条件编译） =====
#ifdef RUNTIME_ENABLE_EVENT
    ApiEvent *ApiEvent_() const { return apiEvent_; }
#endif

#ifdef RUNTIME_ENABLE_MODEL
    ApiModel *ApiModel_() const { return apiModel_; }
#endif

#ifdef RUNTIME_ENABLE_MEMORY_QUEUE
    ApiMemoryQueue *ApiMemoryQueue_() const { return apiMemoryQueue_; }
#endif

// ... 其他访问方法根据子类裁剪
};
```

#### Instance() 方法裁剪处理

```cpp
// api_memory_queue.hpp (裁剪处理)
class ApiMemoryQueue {
public:
#ifdef RUNTIME_ENABLE_MEMORY_QUEUE
    static ApiMemoryQueue *Instance() {
        const Runtime *rt = Runtime::Instance();
        if (unlikely(rt == nullptr)) {
            RT_LOG_ERROR("Runtime::Instance == nullptr");
            return nullptr;
        }
        return rt->ApiMemoryQueue_();
    }
#else
    // 裁剪版本：编译时直接返回 nullptr（调用代码编译错误）
    static ApiMemoryQueue *Instance() {
        RT_LOG_ERROR("ApiMemoryQueue is disabled by RUNTIME_ENABLE_MEMORY_QUEUE=OFF");
        return nullptr;
    }
#endif
    
    // 虚函数声明（裁剪版本也需要声明，否则编译错误）
    virtual rtError_t MemQueueCreate(...) = 0;
    ...
};
```

#### 调用代码裁剪处理策略

**策略1：编译时错误（推荐）**

```cpp
// api_c_memory_queue.cc (裁剪处理)
#ifdef RUNTIME_ENABLE_MEMORY_QUEUE
rtError_t rtMemQueueCreate(int32_t devId, rtMemQueueAttr_t *queAttr, uint32_t *qid) {
    ApiMemoryQueue *api = ApiMemoryQueue::Instance();
    if (unlikely(api == nullptr)) {
        return ACL_ERROR_RT_INTERNAL_ERROR;
    }
    return api->MemQueueCreate(devId, queAttr, qid);
}
#else
// 裁剪版本：编译时直接返回错误（调用代码无法编译）
rtError_t rtMemQueueCreate(int32_t devId, rtMemQueueAttr_t *queAttr, uint32_t *qid) {
    (void)devId;
    (void)queAttr;
    (void)qid;
    RT_LOG_ERROR("rtMemQueueCreate is disabled by RUNTIME_ENABLE_MEMORY_QUEUE=OFF");
    return ACL_ERROR_RT_FEATURE_NOT_SUPPORT;
}
#endif
```

**策略2：运行时错误（可选）**

```cpp
// api_c_memory_queue.cc (裁剪处理 - 运行时错误)
rtError_t rtMemQueueCreate(int32_t devId, rtMemQueueAttr_t *queAttr, uint32_t *qid) {
#ifdef RUNTIME_ENABLE_MEMORY_QUEUE
    ApiMemoryQueue *api = ApiMemoryQueue::Instance();
    if (unlikely(api == nullptr)) {
        return ACL_ERROR_RT_INTERNAL_ERROR;
    }
    return api->MemQueueCreate(devId, queAttr, qid);
#else
    // 裁剪版本：运行时返回功能不支持错误
    return ACL_ERROR_RT_FEATURE_NOT_SUPPORT;
#endif
}
```

#### 裁剪决策流程图

```mermaid
graph TD
    A[场景需求分析] --> B{是否需要<br/>特定功能?}
    B -->|需要| C[启用对应功能<br/>RUNTIME_ENABLE_Xxx=ON]
    B -->|不需要| D[裁剪对应功能<br/>RUNTIME_ENABLE_Xxx=OFF]
    
    C --> E[CMakeLists.txt<br/>添加对应文件到编译列表]
    D --> F[CMakeLists.txt<br/>不添加对应文件到编译列表]
    
    E --> G[Runtime 类<br/>添加对应成员变量和访问方法]
    F --> H[Runtime 类<br/>不添加对应成员变量]
    
    G --> I[Instance 方法<br/>返回真实实例]
    H --> J[Instance 方法<br/>返回 nullptr 或编译错误]
    
    I --> K[调用代码<br/>正常编译和运行]
    J --> L[调用代码<br/>编译错误或运行时错误]
    
    style A fill:#e1f5ff
    style C fill:#e1ffe1
    style D fill:#ffe1e1
    style E fill:#fff4e1
    style F fill:#fff4e1
    style G fill:#fff4e1
    style H fill:#fff4e1
    style I fill:#e1ffe1
    style J fill:#ffe1e1
    style K fill:#e1ffe1
    style L fill:#ffe1e1
    
    注释: 裁剪决策流程<br/>从需求分析到编译配置
```

#### 裁剪配置示例

**示例1：最小裁剪配置（仅核心功能）**

```bash
# 最小配置（适合嵌入式场景）
cmake -DRUNTIME_MINIMAL=ON ..

# 编译结果：
# - 编译：ApiKernel、ApiMemory、ApiStream、ApiDevice、ApiContext（5个核心类）
# - 裁剪：其他 10 个可选类
# - 代码量：约减少 50-60%
# - 编译时间：约减少 50-60%
# - 内存占用：约减少 40-50%
```

**示例2：标准配置（核心+常用功能）**

```bash
# 标准配置（默认）
cmake ..

# 编译结果：
# - 编译：ApiKernel、ApiMemory、ApiStream、ApiDevice、ApiContext（5个核心类）
#         + ApiEvent、ApiModel（2个常用类）
#         + ApiMbuf、ApiSoma（2个已拆分类）
# - 裁剪：其他 7 个特定场景类
# - 代码量：约减少 30-40%
```

**示例3：完整配置（所有功能）**

```bash
# 完整配置（适合研发场景）
cmake -DRUNTIME_FULL=ON ..

# 编译结果：
# - 编译：所有 15 个子类
# - 裁剪：无
# - 代码量：无裁剪
```

**示例4：自定义裁剪配置**

```bash
# 自定义配置（根据需求启用特定功能）
cmake \
  -DRUNTIME_ENABLE_EVENT=ON \
  -DRUNTIME_ENABLE_MODEL=ON \
  -DRUNTIME_ENABLE_MEMORY_QUEUE=ON \
  -DRUNTIME_ENABLE_NOTIFY=ON \
  -DRUNTIME_ENABLE_IPC=OFF \
  -DRUNTIME_ENABLE_DFX=OFF \
  ..

# 编译结果：
# - 编译：5 个核心类 + 2 个常用类 + 2 个特定场景类（MemoryQueue、Notify）
# - 裁剪：其他 7 个类
```

#### 裁剪效果对比

| 配置 | 编译子类数 | 装饰器数 | 文件数 | 代码行数 | 编译时间 | 内存占用 |
|------|-----------|---------|-------|---------|---------|---------|
| **最小裁剪** | 5 个核心类 | 5 个错误装饰器 | ~30 个 | ~3000-4000 行 | 减少 50-60% | 减少 40-50% |
| **标准配置** | 9 个（5 核心+2 常用+2 已拆分） | 9 个错误装饰器 | ~50 个 | ~4500-6000 行 | 减少 30-40% | 减少 20-30% |
| **完整配置** | 15 个全部 | 13 个错误装饰器 | ~92 个 | ~7200-9800 行 | 无裁剪 | 无裁剪 |

#### 裁剪优势分析

| 维度 | 优势 | 说明 |
|------|------|------|
| **编译性能** | 大幅提升 | 最小裁剪可减少 50-60% 编译时间 |
| **二进制大小** | 大幅减小 | 最小裁剪可减少 40-50% 代码体积 |
| **内存占用** | 显著降低 | Runtime 对象成员变量减少，内存占用降低 |
| **启动速度** | 提升 | 初始化时创建实例数量减少，启动更快 |
| **维护成本** | 降低 | 裁剪场景代码量减少，维护更简单 |
| **嵌入式场景** | 支持 | 最小裁剪适合资源受限的嵌入式设备 |

#### 装饰器裁剪配合

**装饰器裁剪原则**：
1. 装饰器文件裁剪与子类裁剪一致
2. 装饰器成员变量裁剪与子类裁剪一致
3. 装饰器模板不受裁剪影响（模板编译时按需实例化）

**示例**：

```cpp
// runtime.cc (裁剪处理 - 装饰器创建)
rtError_t Runtime::Init() {
    // ===== 核心类装饰器创建（必须） =====
    apiImplKernel_ = new ApiImplKernel();
    apiErrorKernel_ = new ApiErrorDecoratorKernel(apiImplKernel_);
    apiKernel_ = apiErrorKernel_;
    
    apiImplMemory_ = new ApiImplMemory();
    apiErrorMemory_ = new ApiErrorDecoratorMemory(apiImplMemory_);
    apiMemory_ = apiErrorMemory_;
    
    // ... 其他核心类
    
    // ===== 常用类装饰器创建（条件编译） =====
#ifdef RUNTIME_ENABLE_EVENT
    apiImplEvent_ = new ApiImplEvent();
    apiErrorEvent_ = new ApiErrorDecoratorEvent(apiImplEvent_);
    apiEvent_ = apiErrorEvent_;
#endif

#ifdef RUNTIME_ENABLE_MODEL
    apiImplModel_ = new ApiImplModel();
    apiErrorModel_ = new ApiErrorDecoratorModel(apiImplModel_);
    apiModel_ = apiErrorModel_;
#endif
    
    // ===== 特定场景类装饰器创建（条件编译） =====
#ifdef RUNTIME_ENABLE_MEMORY_QUEUE
    apiImplMemoryQueue_ = new ApiImplMemoryQueue();
    apiErrorMemoryQueue_ = new ApiErrorDecoratorMemoryQueue(apiImplMemoryQueue_);
    apiMemoryQueue_ = apiErrorMemoryQueue_;
#endif

// ... 其他特定场景类
    
    return RT_ERROR_NONE;
}
```

#### 裁剪与性能采集的关系

**性能采集集成到 ApiImpl**，裁剪不影响性能采集机制：

```cpp
// api_impl_kernel.cc (无论是否裁剪其他子类，性能采集逻辑不变)
rtError_t ApiImplKernel::KernelLaunch(...) {
    // 性能采集逻辑（独立于裁剪）
    Profiler *profiler = Runtime::Instance()->Profiler_();
    if (unlikely(profiler != nullptr && profiler->GetApiProfEnable())) {
        profiler->CallApiBegin(...);
    }
    
    // 真实实现
    rtError_t error = InternalKernelLaunch(...);
    
    // 性能采集逻辑（独立于裁剪）
    if (unlikely(profiler != nullptr && profiler->GetApiProfEnable())) {
        profiler->CallApiEnd(...);
    }
    
    return error;
}
```

**裁剪不影响已编译子类的性能采集功能**。

#### 可裁剪设计总结

**裁剪设计核心要点**：
1. **分类裁剪**：核心类不可裁剪、常用类可选裁剪、特定场景类可裁剪
2. **CMake 控制**：通过 RUNTIME_ENABLE_Xxx 选项控制编译
3. **条件编译**：Runtime 类成员变量、Instance 方法、调用代码条件编译
4. **编译错误**：裁剪功能调用代码编译时直接错误（推荐）
5. **装饰器配合**：装饰器裁剪与子类裁剪一致
6. **性能独立**：性能采集集成到 ApiImpl，裁剪不影响性能采集

**裁剪收益**：
- 编译时间减少 30-60%
- 二进制大小减少 20-50%
- 内存占用减少 20-50%
- 支持嵌入式场景（最小裁剪）

## 4. 实施计划

### 4.1 阶段划分

#### 第一阶段：创建子 API 类框架（约 2-3 周）

**目标**：创建所有子 API 接口类和实现类框架，保持 Api 类作为兼容层。

**任务列表**：

| 任务 | 优先级 | 预估工时 | 依赖 |
|------|-------|---------|------|
| 创建 api_kernel.hpp + api_impl_kernel.hpp | P0 | 3 天 | 无 |
| 创建 api_memory.hpp + api_impl_memory.hpp | P0 | 3 天 | 无 |
| 创建 api_stream.hpp + api_impl_stream.hpp | P0 | 2 天 | 无 |
| 创建 api_model.hpp + api_impl_model.hpp | P1 | 2 天 | 无 |
| 创建 api_device.hpp + api_impl_device.hpp | P1 | 2 天 | 无 |
| 创建 api_event.hpp + api_impl_event.hpp | P1 | 1 天 | 无 |
| 创建其他 8 个子类 | P2 | 5 天 | 无 |
| 创建装饰器模板基类 | P0 | 1 天 | 子类完成 |
| 创建特化错误装饰器（关键类） | P1 | 2 天 | 模板完成 |
| 改造 Runtime 类成员变量 | P0 | 2 天 | 子类完成 |
| 改造 Runtime::Init() 创建子类实例 | P0 | 2 天 | Runtime成员改造完成 |
| 改造装饰器切换机制 | P1 | 1 天 | Runtime改造完成 |
| Api 类改为转发兼容层 | P0 | 1 天 | 子类完成 |
| UT 编写（子类基本功能） | P0 | 2 天 | 子类完成 |

**总计工时**：约 15-18 天（2-3 周）

**交付物**：
- 所有子 API 接口类和实现类（框架，部分方法未完全实现）
- 装饰器模板基类
- Runtime 类改造（支持管理子类实例）
- Api 类兼容层（转发到子类）
- 基础 UT 用例

#### 第二阶段：迁移调用代码（约 3-4 周）

**目标**：逐步将现有代码从 Api::Instance() 迁移到 ApiMemory::Instance() 等。

**迁移策略**：

| 模块 | 调用点数量 | 优先级 | 预估工时 |
|------|-----------|-------|---------|
| api_c.cc（C 接口层） | ~200-300 | P0 | 3 天 |
| acl/（ACL 层） | ~300-500 | P1 | 5 天 |
| tests/（测试用例） | ~100-200 | P2 | 2 天 |
| example/（示例代码） | ~50-100 | P3 | 1 天 |
| 其他内部模块 | ~100-200 | P2 | 3 天 |

**迁移工具**：
- 编写自动化迁移脚本（sed/awk/clang-query）
- 标记 Api 类方法为 `[[deprecated]]`
- 编译器警告帮助识别未迁移代码

**总计工时**：约 14-15 天（2-3 周）

**交付物**：
- 所有调用代码迁移完成
- Api 类标记为 deprecated
- 迁移报告文档

#### 第三阶段：废弃 Api 类（约 1-2 周）

**目标**：删除 Api 类，只保留子 API 类。

**任务列表**：

| 任务 | 优先级 | 预估工时 |
|------|-------|---------|
| 删除 api.hpp + api.cc | P0 | 1 天 |
| 删除 api_decorator.hpp + api.cc | P1 | 1 天 |
| 清理 Runtime 类中 Api 相关成员 | P1 | 1 天 |
| 更新所有文档 | P2 | 2 天 |
| 全量 UT 执行 | P0 | 2 天 |
| 性能测试对比 | P1 | 1 天 |

**总计工时**：约 8-9 天（1-2 周）

**交付物**：
- Api 类完全删除
- 文档更新完成
- UT 100% 通过
- 性能测试报告（证明性能一致）

### 4.2 优先级排序

**优先实现子类顺序**（基于使用频率和重要性）：

| 优先级 | 子类 | 理由 |
|-------|------|------|
| P0 | ApiMemory | 使用最频繁（103 个方法），性能关键 |
| P0 | ApiKernel | 算子执行核心，性能采集关键 |
| P0 | ApiStream | 流同步性能关键，使用频繁 |
| P1 | ApiModel | 模型执行重要 |
| P1 | ApiDevice | 设备管理基础 |
| P1 | ApiEvent | 事件同步重要 |
| P2 | ApiMemoryQueue | 队列功能重要 |
| P2 | ApiNotify | 通知功能重要 |
| P2 | ApiControlFlow | 控制流重要 |
| P2 | ApiCallback | 回调重要 |
| P3 | 其他 4 个子类 | 使用频率较低 |

### 4.3 测试策略

#### 单元测试（UT）

**每个子类必须编写 UT**：

```cpp
// tests/api_memory_test.cpp
TEST(ApiMemoryTest, DevMalloc_Success) {
    ApiMemory *api = ApiMemory::Instance();
    ASSERT_NE(api, nullptr);
    
    void *ptr = nullptr;
    rtError_t ret = api->DevMalloc(&ptr, 1024, RT_MEM_NORMAL);
    ASSERT_EQ(ret, RT_ERROR_NONE);
    ASSERT_NE(ptr, nullptr);
    
    ret = api->DevFree(ptr);
    ASSERT_EQ(ret, RT_ERROR_NONE);
}

TEST(ApiMemoryTest, DevMalloc_NullPointer) {
    ApiMemory *api = ApiMemory::Instance();
    rtError_t ret = api->DevMalloc(nullptr, 1024, RT_MEM_NORMAL);
    ASSERT_NE(ret, RT_ERROR_NONE);
}
```

**覆盖率要求**：
- 每个子类 UT 覆盖率 >= 95%
- 装饰器逻辑覆盖（错误处理、性能采集）

#### 性能测试

**性能对比基准测试**：

```cpp
// tests/performance/api_memory_perf_test.cpp
void BenchmarkDevMalloc() {
    const int iterations = 10000;
    
    // 测试原方案（第一阶段兼容层）
    auto start1 = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < iterations; i++) {
        Api::Instance()->DevMalloc(&ptr, 1024, RT_MEM_NORMAL);
    }
    auto end1 = std::chrono::high_resolution_clock::now();
    
    // 测试新方案（子类直接调用）
    auto start2 = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < iterations; i++) {
        ApiMemory::Instance()->DevMalloc(&ptr, 1024, RT_MEM_NORMAL);
    }
    auto end2 = std::chrono::high_resolution_clock::now();
    
    // 对比性能
    auto duration1 = std::chrono::duration_cast<std::chrono::nanoseconds>(end1 - start1);
    auto duration2 = std::chrono::duration_cast<std::chrono::nanoseconds>(end2 - start2);
    
    std::cout << "Old: " << duration1.count() / iterations << " ns/op" << std::endl;
    std::cout << "New: " << duration2.count() / iterations << " ns/op" << std::endl;
    std::cout << "Difference: " << (duration2 - duration1).count() / iterations << " ns" << std::endl;
}
```

**性能验收标准**：
- 新方案性能与原方案差异 <= 5%
- 装饰器切换开销 <= 10ns

#### 集成测试

**全量集成测试**：
- ACL 层所有接口测试
- Example 代码全量测试
- 性能采集开启/关闭场景测试
- 错误处理场景测试

### 4.4 风险控制

| 风险 | 影响 | 预防措施 | 应对策略 |
|------|------|---------|---------|
| 装饰器切换遗漏 | 性能采集失败 | 单元测试覆盖所有子类切换逻辑 | 发现后立即补充切换逻辑 |
| 调用点遗漏迁移 | 编译错误 | 使用 `[[deprecated]]` 标记 + 编译器警告 | 逐个修复调用点 |
| 性能下降 > 5% | 验收失败 | 性能测试对比每个阶段 | 分析性能热点，优化实现 |
| UT 覆盖率不足 | 代码质量风险 | 每个子类编写完整 UT | 补充 UT 用例 |
| 文件数量过多（146 个） | 维护成本增加 | 使用模板减少手写代码 | 统一代码生成工具 |

---

## 5. 附录

### 5.1 关键代码示例

#### ApiMemory 接口类示例

```cpp
// api_memory.hpp
#ifndef CCE_RUNTIME_API_MEMORY_HPP
#define CCE_RUNTIME_API_MEMORY_HPP

#include "runtime.hpp"
#include "runtime/rt.h"

namespace cce {
namespace runtime {

class ApiMemory {
public:
    ApiMemory() = default;
    virtual ~ApiMemory() = default;
    
    ApiMemory(const ApiMemory &) = delete;
    ApiMemory &operator=(const ApiMemory &) = delete;
    ApiMemory(ApiMemory &&) = delete;
    ApiMemory &operator=(ApiMemory &&) = delete;
    
    // Get ApiMemory instance
    static ApiMemory *Instance();
    
    // memory API
    virtual rtError_t DevMalloc(void ** const devPtr, const uint64_t size, 
        const rtMemType_t type, const uint16_t moduleId = MODULEID_RUNTIME) = 0;
    
    virtual rtError_t DevFree(void * const devPtr) = 0;
    
    virtual rtError_t MemCopySync(void * const dst, uint64_t destMax, 
        const void * const src, const uint64_t cnt, const rtMemcpyKind_t kind,
        const uint32_t checkKind = INVALID_CHECK_KIND) = 0;
    
    virtual rtError_t MemcpyAsync(void * const dst, uint64_t destMax, 
        const void * const src, const uint64_t cnt, const rtMemcpyKind_t kind, 
        Stream * const stm, const rtTaskCfgInfo_t * const cfgInfo = nullptr,
        const rtD2DAddrCfgInfo_t * const addrCfg = nullptr, 
        bool checkKind = true, const rtMemcpyConfig_t * const memcpyConfig = nullptr) = 0;
    
    // ... 其他 ~100 个内存相关方法
};

}  // namespace runtime
}  // namespace cce

#endif  // CCE_RUNTIME_API_MEMORY_HPP
```

#### ApiErrorDecoratorMemory 示例

```cpp
// api_error_decorator_memory.hpp
#ifndef CCE_RUNTIME_API_ERROR_DECORATOR_MEMORY_HPP
#define CCE_RUNTIME_API_ERROR_DECORATOR_MEMORY_HPP

#include "api_memory.hpp"
#include "api_decorator_base.hpp"
#include "error_code.h"

namespace cce {
namespace runtime {

class ApiErrorDecoratorMemory : public ApiDecoratorBase<ApiMemory> {
public:
    using ApiDecoratorBase<ApiMemory>::ApiDecoratorBase;
    
    rtError_t DevMalloc(void ** const devPtr, const uint64_t size, 
        const rtMemType_t type, const uint16_t moduleId = MODULEID_RUNTIME) override {
        // 前置错误检查
        if (unlikely(devPtr == nullptr)) {
            RT_LOG_ERROR("Null devPtr pointer");
            return ACL_ERROR_RT_INTERNAL_ERROR;
        }
        
        // 调用真实实现
        rtError_t ret = impl_->DevMalloc(devPtr, size, type, moduleId);
        
        // 后置错误处理
        if (unlikely(ret != RT_ERROR_NONE)) {
            REPORT_FUNC_ERROR_REASON(ret);
            return GetRtExtErrCodeAndSetGlobalErr(ret);
        }
        
        return ret;
    }
    
    rtError_t MemCopySync(void * const dst, uint64_t destMax, 
        const void * const src, const uint64_t cnt, const rtMemcpyKind_t kind,
        const uint32_t checkKind = INVALID_CHECK_KIND) override {
        // 参数校验
        if (unlikely(dst == nullptr || src == nullptr)) {
            RT_LOG_ERROR("Null pointer");
            return ACL_ERROR_RT_INTERNAL_ERROR;
        }
        
        rtError_t ret = impl_->MemCopySync(dst, destMax, src, cnt, kind, checkKind);
        
        if (unlikely(ret != RT_ERROR_NONE)) {
            REPORT_FUNC_ERROR_REASON(ret);
            return GetRtExtErrCodeAndSetGlobalErr(ret);
        }
        
        return ret;
    }
    
    // ... 其他方法类似实现
};

}  // namespace runtime
}  // namespace cce

#endif  // CCE_RUNTIME_API_ERROR_DECORATOR_MEMORY_HPP
```

#### Runtime 类改造示例

```cpp
// runtime.hpp (改造后)
class Runtime : public RuntimeIntf {
private:
    // 子 API 接口（装饰后）
    ApiMemory *apiMem_;
    ApiStream *apiStream_;
    ApiKernel *apiKernel_;
    ...
    
    // 子 API 实现
    ApiMemory *apiImplMem_;
    ApiStream *apiImplStream_;
    ApiKernel *apiImplKernel_;
    ...
    
    // 装饰器实例
    ApiErrorDecoratorMemory *apiErrorMem_;
    ApiErrorDecoratorStream *apiErrorStream_;
    ApiErrorDecoratorKernel *apiErrorKernel_;
    ...
    
public:
    // 访问方法
    ApiMemory *ApiMemory_() const { return apiMem_; }
    ApiStream *ApiStream_() const { return apiStream_; }
    ApiKernel *ApiKernel_() const { return apiKernel_; }
    ...
    
    // 装饰器切换方法（改造）
    rtError_t RuntimeApiProfilerStart(const uint64_t profConfig, 
        int32_t numsDev, const uint32_t * const deviceList) override;
    
    rtError_t RuntimeApiProfilerStop(const uint64_t profConfig, 
        int32_t numsDev, const uint32_t * const deviceList) override;
};

// runtime.cc (改造后)
rtError_t Runtime::Init() {
    // 创建真实实现
    apiImplMem_ = new (std::nothrow) ApiImplMemory();
    apiImplStream_ = new (std::nothrow) ApiImplStream();
    apiImplKernel_ = new (std::nothrow) ApiImplKernel();
    ...
    
    // 创建错误装饰器
    apiErrorMem_ = new (std::nothrow) ApiErrorDecoratorMemory(apiImplMem_);
    apiErrorStream_ = new (std::nothrow) ApiErrorDecoratorStream(apiImplStream_);
    apiErrorKernel_ = new (std::nothrow) ApiErrorDecoratorKernel(apiImplKernel_);
    ...
    
    // 对外接口指向装饰器
    apiMem_ = apiErrorMem_;
    apiStream_ = apiErrorStream_;
    apiKernel_ = apiErrorKernel_;
    ...
    
    return RT_ERROR_NONE;
}

rtError_t Runtime::RuntimeApiProfilerStart(...) {
    // 获取性能装饰器
    const ApiProfileDecoratorMemory *profileMem = 
        profiler_->GetApiProfileDecoratorMemory();
    const ApiProfileDecoratorStream *profileStream = 
        profiler_->GetApiProfileDecoratorStream();
    const ApiProfileDecoratorKernel *profileKernel = 
        profiler_->GetApiProfileDecoratorKernel();
    ...
    
    // 切换所有子类装饰器
    apiErrorMem_->SetImpl(const_cast<ApiMemory *>(profileMem));
    apiErrorStream_->SetImpl(const_cast<ApiStream *>(profileStream));
    apiErrorKernel_->SetImpl(const_cast<ApiKernel *>(profileKernel));
    ...
    
    profiler_->SetApiProfEnable(true);
    return RT_ERROR_NONE;
}

rtError_t Runtime::RuntimeApiProfilerStop(...) {
    // 恢复所有子类装饰器
    apiErrorMem_->SetImpl(apiImplMem_);
    apiErrorStream_->SetImpl(apiImplStream_);
    apiErrorKernel_->SetImpl(apiImplKernel_);
    ...
    
    profiler_->SetApiProfEnable(false);
    return RT_ERROR_NONE;
}
```

### 5.2 调用代码迁移示例

#### 迁移前（原代码）

```cpp
// api_c_memory.cc
rtError_t rtMalloc(void **ptr, uint64_t size, rtMemType_t type) {
    Api * const apiInstance = Api::Instance();
    if (unlikely(apiInstance == nullptr)) {
        RT_LOG_ERROR("Api::Instance == nullptr");
        return ACL_ERROR_RT_INTERNAL_ERROR;
    }
    return apiInstance->DevMalloc(ptr, size, type);
}
```

#### 迁移后（第一阶段兼容层）

```cpp
// api_c_memory.cc (第一阶段：使用 deprecated Api 类）
rtError_t rtMalloc(void **ptr, uint64_t size, rtMemType_t type) {
    [[deprecated("Use ApiMemory::Instance() instead")]]
    Api * const apiInstance = Api::Instance();
    if (unlikely(apiInstance == nullptr)) {
        RT_LOG_ERROR("Api::Instance == nullptr");
        return ACL_ERROR_RT_INTERNAL_ERROR;
    }
    return apiInstance->DevMalloc(ptr, size, type);
}
```

#### 迁移后（第二阶段新接口）

```cpp
// api_c_memory.cc (第二阶段：使用子类）
rtError_t rtMalloc(void **ptr, uint64_t size, rtMemType_t type) {
    ApiMemory * const apiMemInstance = ApiMemory::Instance();
    if (unlikely(apiMemInstance == nullptr)) {
        RT_LOG_ERROR("ApiMemory::Instance == nullptr");
        return ACL_ERROR_RT_INTERNAL_ERROR;
    }
    return apiMemInstance->DevMalloc(ptr, size, type);
}
```

#### 第三阶段（Api 类删除）

```cpp
// api_c_memory.cc (第三阶段：Api 类已删除，无影响）
rtError_t rtMalloc(void **ptr, uint64_t size, rtMemType_t type) {
    ApiMemory * const apiMemInstance = ApiMemory::Instance();
    if (unlikely(apiMemInstance == nullptr)) {
        RT_LOG_ERROR("ApiMemory::Instance == nullptr");
        return ACL_ERROR_RT_INTERNAL_ERROR;
    }
    return apiMemInstance->DevMalloc(ptr, size, type);
}
```

---

## 6. 总结

### 6.1 关键决策（优化后）

1. **拆分粒度**：完全拆分为 15 个子类（遵循用户需求）
2. **兼容性策略**：渐进式迁移（方案3 → 方案2）
3. **装饰器机制**：✓ **去除性能装饰器**，仅保留错误装饰器（13 个）
4. **性能采集**：集成到 ApiImpl 内部，通过开关判断（无需装饰器切换）
5. **性能要求**：必须保持一致（性能采集关闭时开销更低）
6. **文件组织**：按功能域组织，每个文件 50-350 行

### 6.2 预期收益（优化后）

| 维度 | 改善程度 | 说明 |
|------|---------|------|
| **可维护性** | 大幅提升 | 每个类职责清晰，修改风险降低 |
| **编译性能** | 中等提升 | 修改单个域时编译时间减少 60-70%，修改性能采集逻辑时减少 50-60% |
| **运行性能** | ✓ **更优** | 性能采集关闭时开销降低（1-2ns vs 5-10ns） |
| **版本化演进** | 完全支持 | 各子类可独立演进 |
| **代码质量** | 提升 | 单一职责、耦合降低 |
| **代码复杂度** | ✓ **大幅降低** | 装饰器数量减少 67%（39 → 13），代码总行数减少 37-36% |

### 6.3 性能装饰器去除的优势

| 维度 | 保留性能装饰器 | 去除性能装饰器 | 优势 |
|------|--------------|--------------|------|
| **装饰器数量** | 39 个 | **13 个** | 减少 67% |
| **文件数量** | 146 个 | **92 个** | 减少 37% |
| **代码总行数** | 11000-15300 行 | **7200-9800 行** | 减少 37-36% |
| **装饰器切换复杂度** | 高（切换 13 个子类） | **低（仅设置开关）** | 大幅简化 |
| **Runtime 管理复杂度** | 高（管理 39 个装饰器） | **低（管理 13 个装饰器）** | 大幅简化 |
| **性能采集关闭开销** | ~5-10ns（装饰器层） | **~1-2ns（开关判断）** | 降低 80-90% |
| **性能采集开启开销** | ~10-20ns | **~10-20ns** | 一致 |
| **编译性能**（修改性能采集） | 重编译 26 个装饰器文件 | **重编译 15 个 impl 文件** | 提升 50-60% |

### 6.4 后续工作

1. 本设计文档审查通过后，使用 writing-plans skill 编写详细实施计划
2. 实施过程中遇到问题，使用 systematic-debugging skill 调试
3. 完成后使用 verification-before-completion skill 验证性能一致性
4. 最终使用 requesting-code-review skill 进行代码审查

---

**设计文档编写完成（已优化去除性能装饰器），等待用户审查反馈。**