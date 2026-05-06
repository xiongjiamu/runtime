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

### 3.2 装饰器机制设计

#### 装饰器需求分析

**哪些子类需要装饰器？**

| 子类 | 是否需要装饰器 | 理由 |
|------|---------------|------|
| ApiKernel | ✓ 需要 | 算子执行性能采集、错误处理重要 |
| ApiModel | ✓ 需要 | 模型执行性能采集、错误处理重要 |
| ApiMemory | ✓ 需要 | 内存操作性能采集、错误处理重要 |
| ApiStream | ✓ 需要 | 流同步性能采集、错误处理重要 |
| ApiEvent | ✓ 需要 | 事件同步性能采集、错误处理重要 |
| ApiDevice | ✓ 需要 | 设备操作错误处理重要 |
| ApiContext | ✓ 需要 | 上下文切换错误处理重要 |
| ApiIpc | ✓ 需要 | IPC 错误处理重要 |
| ApiNotify | ✓ 需要 | 通知等待性能采集重要 |
| ApiControlFlow | ✓ 需要 | 控制流错误处理重要 |
| ApiCallback | ✓ 需要 | 回调处理错误处理重要 |
| ApiMemoryQueue | ✓ 需要 | 队列操作错误处理重要 |
| ApiMemoryAdvanced | ✓ 需要 | 批量操作错误处理重要 |
| ApiTask | ✓ 需要 | 任务调度错误处理重要 |
| ApiDfx | ✗ 不需要 | 维测功能，直接调用实现 |
| ApiMbuf | ✗ 不需要 | 已存在且无装饰器，保持不变 |
| ApiSoma | ✗ 不需要 | 已存在且无装饰器，保持不变 |

**结论**：13 个子类需要装饰器，3 个不需要。

#### 装饰器类数量估算

- **错误装饰器**：13 个（ApiErrorDecoratorXxx）
- **性能装饰器**：13 个（ApiProfileDecoratorXxx）
- **日志装饰器**：13 个（ApiProfileLogDecoratorXxx）
- **总计**：39 个装饰器类

#### 装饰器实现模式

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

**装饰器管理策略优化**：

为了减少装饰器类数量，可采用以下优化：

1. **模板特化**：使用模板生成装饰器，减少手写代码
2. **通用装饰器**：部分子类使用通用装饰器（ApiErrorDecoratorTemplate<ApiType>）
3. **按需特化**：只在需要特殊逻辑时特化装饰器

**优化后的装饰器数量**：
- **模板基类**：3 个（Error/Profile/ProfileLog）
- **特化装饰器**：约 10-15 个（仅对关键子类特化）
- **总计**：约 15-18 个文件

### 3.3 Runtime 类改造

#### 成员变量变化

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
    
    // ===== 真实实现 =====
    ApiMemory *apiImplMem_;
    ApiStream *apiImplStream_;
    ...
    
    // ===== 装饰器实例 =====
    ApiErrorDecoratorMemory *apiErrorMem_;
    ApiErrorDecoratorStream *apiErrorStream_;
    ...
    
    // ===== 性能装饰器实例 =====
    ApiProfileDecoratorMemory *apiProfileMem_;
    ApiProfileDecoratorStream *apiProfileStream_;
    ...
    
    // ===== 日志装饰器实例 =====
    ApiProfileLogDecoratorMemory *apiProfileLogMem_;
    ApiProfileLogDecoratorStream *apiProfileLogStream_;
    ...
};
```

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
    return apiMem_;  // 返回装饰后的接口
}
```

#### 装饰器切换机制改造

```cpp
// runtime.cc
rtError_t Runtime::RuntimeApiProfilerStart(...) {
    // ===== 统一切换所有子类装饰器 =====
    
    // 获取性能装饰器实例（从 Profiler 获取）
    const ApiProfileDecoratorMemory *profileMem = 
        profiler_->GetApiProfileDecoratorMemory();
    const ApiProfileDecoratorStream *profileStream = 
        profiler_->GetApiProfileDecoratorStream();
    ...
    
    // 切换所有子类的装饰器链
    apiErrorMem_->SetImpl(const_cast<ApiMemory *>(profileMem));
    apiErrorStream_->SetImpl(const_cast<ApiStream *>(profileStream));
    apiErrorKernel_->SetImpl(const_cast<ApiKernel *>(profileKernel));
    apiErrorModel_->SetImpl(const_cast<ApiModel *>(profileModel));
    apiErrorEvent_->SetImpl(const_cast<ApiEvent *>(profileEvent));
    apiErrorDevice_->SetImpl(const_cast<ApiDevice *>(profileDevice));
    apiErrorCtx_->SetImpl(const_cast<ApiContext *>(profileCtx));
    apiErrorIpc_->SetImpl(const_cast<ApiIpc *>(profileIpc));
    apiErrorNotify_->SetImpl(const_cast<ApiNotify *>(profileNotify));
    apiErrorControlFlow_->SetImpl(const_cast<ApiControlFlow *>(profileControlFlow));
    apiErrorCallback_->SetImpl(const_cast<ApiCallback *>(profileCallback));
    apiErrorMemQueue_->SetImpl(const_cast<ApiMemoryQueue *>(profileMemQueue));
    apiErrorMemAdvanced_->SetImpl(const_cast<ApiMemoryAdvanced *>(profileMemAdvanced));
    apiErrorTask_->SetImpl(const_cast<ApiTask *>(profileTask));
    // apiDfx、apiMbuf、apiSoma 无装饰器，不切换
    
    // 设置性能采集标志
    profiler_->SetApiProfEnable(true);
    ...
}

rtError_t Runtime::RuntimeApiProfilerStop(...) {
    // ===== 统一恢复所有子类装饰器 =====
    
    // 恢复到原始实现
    apiErrorMem_->SetImpl(apiImplMem_);
    apiErrorStream_->SetImpl(apiImplStream_);
    apiErrorKernel_->SetImpl(apiImplKernel_);
    ...
    // 所有 13 个需要装饰器的子类都恢复
    
    profiler_->SetApiProfEnable(false);
}
```

#### Profiler 类改造

```cpp
// profiler.hpp
class Profiler {
private:
    // 性能装饰器实例
    ApiProfileDecoratorMemory *apiProfileMem_;
    ApiProfileDecoratorStream *apiProfileStream_;
    ...
    
    // 日志装饰器实例
    ApiProfileLogDecoratorMemory *apiProfileLogMem_;
    ApiProfileLogDecoratorStream *apiProfileLogStream_;
    ...
    
public:
    // 提供访问方法
    const ApiProfileDecoratorMemory *GetApiProfileDecoratorMemory() const {
        return apiProfileMem_;
    }
    ...
};
```

### 3.4 文件组织结构

#### 新增文件列表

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
├── api_profile_decorator_template.hpp (新增模板，约 80 行)
├── api_profile_log_decorator_template.hpp (新增模板，约 80 行)

src/runtime/core/src/api_impl/
├── api_impl.hpp                (重构，拆分为子类实现)
├── api_impl.cc                 (重构)
│
├── api_impl_kernel.hpp         (新增，约 150-200 行)
├── api_impl_kernel.cc          (新增)
├── api_impl_model.hpp          (新增，约 100-150 行)
├── api_impl_model.cc           (新增)
├── api_impl_task.hpp           (新增，约 80-120 行)
├── api_impl_task.cc            (新增)
│
├── api_impl_stream.hpp         (新增，约 80-120 行)
├── api_impl_stream.cc          (新增)
├── api_impl_event.hpp          (新增，约 60-100 行)
├── api_impl_event.cc           (新增)
├── api_impl_device.hpp         (新增，约 180-250 行)
├── api_impl_device.cc          (新增)
├── api_impl_context.hpp        (新增，约 50-80 行)
├── api_impl_context.cc         (新增)
│
├── api_impl_memory.hpp         (新增，约 250-350 行)
├── api_impl_memory.cc          (新增)
├── api_impl_memory_advanced.hpp (新增，约 60-100 行)
├── api_impl_memory_advanced.cc (新增)
├── api_impl_memory_queue.hpp   (新增，约 100-150 行)
├── api_impl_memory_queue.cc    (新增)
│
├── api_impl_ipc.hpp            (新增，约 60-100 行)
├── api_impl_ipc.cc             (新增)
├── api_impl_notify.hpp         (新增，约 80-120 行)
├── api_impl_notify.cc          (新增)
│
├── api_impl_control_flow.hpp   (新增，约 80-120 行)
├── api_impl_control_flow.cc    (新增)
├── api_impl_callback.hpp       (新增，约 60-100 行)
├── api_impl_callback.cc        (新增)
│
├── api_impl_dfx.hpp            (新增，约 80-120 行)
├── api_impl_dfx.cc             (新增)
│
├── api_impl_mbuf.hpp           (已存在，保持不变)
├── api_impl_soma.hpp           (已存在，保持不变)
│
├── api_decorator.hpp           (废弃)
├── api_error.hpp               (重构为模板)
├── api_profile_decorator.hpp   (重构为模板)
├── api_profile_log_decorator.hpp (重构为模板)
│
├── api_error_decorator_memory.hpp  (新增特化装饰器，约 120-200 行)
├── api_error_decorator_kernel.hpp  (新增特化装饰器，约 150-250 行)
├── api_error_decorator_stream.hpp  (新增特化装饰器，约 80-150 行)
├── api_error_decorator_model.hpp   (新增特化装饰器，约 100-180 行)
├── ... (其他特化装饰器)

src/runtime/core/src/profiler/
├── profiler.hpp                (改造，添加子类性能装饰器管理)
├── profiler.cc                 (改造)
│
├── api_profile_decorator_memory.hpp (新增特化，约 100-180 行)
├── api_profile_decorator_memory.cc (新增)
├── api_profile_decorator_kernel.hpp (新增特化，约 120-200 行)
├── api_profile_decorator_kernel.cc (新增)
├── ... (其他特化性能装饰器)
│
├── api_profile_log_decorator_memory.hpp (新增特化，约 80-150 行)
├── api_profile_log_decorator_memory.cc (新增)
├── ... (其他特化日志装饰器)
```

#### 文件总数量估算

| 类型 | 文件数 | 平均行数 | 总行数估算 |
|------|-------|---------|----------|
| 子 API 接口类 | 15 × 2 = 30 | 60-200 | ~1800-3000 |
| 子 API 实现类 | 15 × 2 = 30 | 80-350 | ~3000-4500 |
| 装饰器模板基类 | 4 | 40-80 | ~160-320 |
| 特化错误装饰器 | 13 × 2 = 26 | 80-250 | ~2000-3200 |
| 特化性能装饰器 | 13 × 2 = 26 | 80-200 | ~2000-2600 |
| 特化日志装饰器 | 13 × 2 = 26 | 60-150 | ~1500-1950 |
| Runtime/Profiler改造 | 4 | - | ~500-800 |
| **总计** | **~146 文件** | - | **~11000-15300 行** |

**对比原 Api 类**：
- 原 api.hpp：846 行
- 原 api_impl.hpp：818 行
- 原 api_error.hpp：~700 行
- 原 api_decorator.hpp：~700 行
- 原 profile 装饰器：~500 行
- **原总计**：~3564 行

**拆分后总行数增加**：约 3-4 倍（11000-15300 vs 3564）

**原因分析**：
1. 每个子类都需要完整的头文件声明（虚函数声明）
2. 装饰器模板特化需要重复实现关键方法
3. 多文件组织增加代码量（include、命名空间等）

**但优势**：
1. 每个文件大小降低（50-350 行），易于维护
2. 修改一个域只需编译对应文件，编译性能提升
3. 职责清晰，耦合降低

### 3.5 性能保持策略

#### 虚函数调用开销分析

**调用路径对比**：

| 方案 | 调用路径 | 层数 | 预估开销 |
|------|---------|------|---------|
| 原方案 | Api::Instance()->DevMalloc() | 单例访问 + 1 层虚函数 | ~15-20ns |
| 方案1 | Api::Instance()->DevMalloc() | 单例访问 + 2 层虚函数（转发） | ~16-22ns (+5%) |
| 方案2 | ApiMemory::Instance()->DevMalloc() | 单例访问 + 1 层虚函数 | ~15-20ns (一致) |
| 方案3新 | ApiMemory::Instance()->DevMalloc() | 单例访问 + 1 层虚函数 | ~15-20ns (一致) |
| 方案3旧 | Api::Instance()->DevMalloc() | 单例访问 + 2 层虚函数（转发） | ~16-22ns (+5%) |

**结论**：方案2 和方案3（新方式）性能完全一致，方案1 和方案3（旧方式）性能略降。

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

#### 内存布局优化

**装饰器内存布局**：

```
ApiErrorDecoratorMemory 对象布局：
┌─────────────────────────────────┐
│ vptr (虚函数表指针)               │ 8 bytes
│ impl_ (指向真实实现)              │ 8 bytes
│ (可能的其他成员)                  │ -
└─────────────────────────────────┘
总大小：约 16-32 bytes

调用 DevMalloc() 时的内存访问：
1. 访问 apiMem_ 指针 (从 Runtime 对象) → 1 次内存访问
2. 访问 vptr (从 ApiErrorDecoratorMemory 对象) → 1 次内存访问
3. 调用虚函数 DevMalloc() → 虚函数调用开销
4. 在 DevMalloc() 内访问 impl_ → 1 次内存访问
5. 访问 impl_->vptr → 1 次内存访问
6. 调用 impl_->DevMalloc() → 虚函数调用开销

总内存访问：4 次 + 2 层虚函数调用
```

**对比原方案**：完全一致，内存布局不变。

#### 编译性能改善估算

**编译依赖关系变化**：

| 场景 | 原方案 | 拆分后 | 改善 |
|------|--------|--------|------|
| 修改 Memory API | 重编译 api.hpp + api_impl.hpp + api_error.hpp + 装饰器 → 4 个大文件 | 重编译 api_memory.hpp + api_impl_memory.hpp + 装饰器 → 3 个小文件 | 编译时间减少约 60-70% |
| 修改 Stream API | 同上 | 同上 | 编译时间减少约 60-70% |
| 修改所有 API | 重编译所有大文件 | 重编译所有小文件 | 编译时间相近 |

**结论**：修改单个功能域时，编译性能大幅提升（60-70%）。

---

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

### 6.1 关键决策

1. **拆分粒度**：完全拆分为 15 个子类（遵循用户需求）
2. **兼容性策略**：渐进式迁移（方案3 → 方案2）
3. **装饰器机制**：为 13 个子类建立独立装饰器链
4. **性能要求**：必须保持一致（使用模板特化）
5. **文件组织**：按功能域组织，每个文件 50-350 行

### 6.2 预期收益

| 维度 | 改善程度 | 说明 |
|------|---------|------|
| **可维护性** | 大幅提升 | 每个类职责清晰，修改风险降低 |
| **编译性能** | 中等提升 | 修改单个域时编译时间减少 60-70% |
| **运行性能** | 完全一致 | 新方案性能与原方案一致 |
| **版本化演进** | 完全支持 | 各子类可独立演进 |
| **代码质量** | 提升 | 单一职责、耦合降低 |

### 6.3 后续工作

1. 本设计文档审查通过后，使用 writing-plans skill 编写详细实施计划
2. 实施过程中遇到问题，使用 systematic-debugging skill 调试
3. 完成后使用 verification-before-completion skill 验证性能一致性
4. 最终使用 requesting-code-review skill 进行代码审查

---

**设计文档编写完成，等待用户审查反馈。**