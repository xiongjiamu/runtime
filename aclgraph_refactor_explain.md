# ACLGraph 这几次重构提交在做什么

相关基线：

- 对比基线是 `upstream/master`
- 这几次改动的总体目标不是“增加新功能”，而是把 ACLGraph/capture 相关实现从原来混在 `Context`、`core/src/api_impl` 里的形态，整理成更清晰的 `core / feature / api/impl` 分层

## 一、整体重构目标

这几次改动主要解决 4 类问题：

1. `Context` 中混入了较多 ACLGraph/capture 语义，导致职责不够清晰。
2. `api_impl` 原来在 `core` 目录下，但它本身既依赖 core，又会调用 feature，放在 `core` 下在分层上不自然。
3. `api_impl.cc`、`api_impl_david.cc` 中有大块 ACLGraph/capture 逻辑，导致文件过于臃肿，也削弱了 `api_impl` 作为“API 编排层”的单一职责。
4. 有些 capture 相关能力既被 feature 使用，又需要被 core 某些路径触发，直接互相调用会违反“core 不调用 feature”的原则，需要额外的解耦机制。

因此本轮重构后的核心结构是：

- `core` 保持基础运行时能力
- `feature/aclgraph` 承载 ACLGraph/capture 的特化能力
- `api/impl` 作为 API 编排层，放在 `src/runtime/api/impl`，可以同时调用 core 和 feature
- 通过 `runtime_extension_registry` 这样的轻量注册机制，把必须跨层访问的能力解耦掉

## 二、`AclgraphManager`

当前代码里，原先说明中的 `ContextAclgraph` 已经改名并收敛为 [AclgraphManager](/mnt/workspace/gitCode/cann/runtime/src/runtime/feature/aclgraph/aclgraph_manager.hpp:20)。

`AclgraphManager` 的定位是：**挂载在 `Context` 上的 ACLGraph feature 管理器**。它不是新的 runtime context，也不是和 `Context` 并列的上下文对象。

原因有几个：

1. `AclgraphManager` 不具备 `Context` 那种完整的资源管理语义。  
   `Context` 表达的是 runtime 上下文，天然对应设备、流、事件、内存等一整套运行时资源和生命周期。  
   `AclgraphManager` 只承载 ACLGraph/capture 相关的附加状态和行为。

2. `AclgraphManager` 的能力依赖 `Context` 才能成立。  
   它内部保存 `Context *context_`，很多操作最终还是依赖 `Context` 里的设备、流、模型、状态检查等能力。

3. 从实现上，它就是挂在 `Context` 上的一层扩展。  
   在 [aclgraph_manager.cc](/mnt/workspace/gitCode/cann/runtime/src/runtime/feature/aclgraph/aclgraph_manager.cc:76) 中，通过 `ContextMap` 建立 `Context * -> AclgraphManager` 的映射；在 [AclgraphManager::Get](/mnt/workspace/gitCode/cann/runtime/src/runtime/feature/aclgraph/aclgraph_manager.cc:87) 中按需懒创建对应的 manager。

4. 因此它的定位更准确地说是：
   “为已有 `Context` 增加 ACLGraph/capture 相关状态与行为”
   而不是
   “再定义一个和 `Context` 并列的新运行时上下文对象”

   这个定位落到代码使用上也很自然。以前不少 ACLGraph 逻辑是直接放在 `Context` 上的，因此调用形态类似：

   - `ctx->GetCaptureLock()`
   - `ctx->StreamBeginCapture(...)`
   - `ctx->ThreadExchangeCaptureMode(...)`
   - `ctx->UpdateEndGraphTask(...)`

   重构后，这些能力不再被认为是 `Context` 的通用基础能力，而是依赖 `Context` 上的 ACLGraph feature 能力，所以调用方式变成：

   - `AclgraphManager::Get(ctx).GetCaptureLock()`
   - `AclgraphManager::Get(ctx).StreamBeginCapture(...)`
   - `AclgraphManager::Get(ctx).ThreadExchangeCaptureMode(...)`
   - `AclgraphManager::Get(ctx).UpdateEndGraphTask(...)`

   也就是说，`AclgraphManager::Get(ctx)` 不是在创建一个新的 runtime context，而是在拿到“这个 `Context` 对应的 ACLGraph 管理器”。这个调用形式正好表达了主对象和 feature 管理器的关系。

   现在还会看到少量没有完全收进 `AclgraphManager` 的函数，比如 `FreeCascadeCaptureStream`、`TryRecycleCaptureModelResource`。这些函数还牵涉到 `Context` 或 core 侧的资源回收路径，所以这次重构没有硬拆到底，而是优先把主 capture 逻辑和状态先收口。

   当前代码里的典型位置：

   - [v100/api_impl_aclgraph.cc](/mnt/workspace/gitCode/cann/runtime/src/runtime/feature/aclgraph/v100/api_impl_aclgraph.cc:33)：API 入口转发到 `AclgraphManager`
   - [capture_model.cc](/mnt/workspace/gitCode/cann/runtime/src/runtime/feature/aclgraph/capture_model.cc:247)：capture model 里通过 `AclgraphManager::Get(Context_())` 添加 capture stream
   - [stream_capture.cc](/mnt/workspace/gitCode/cann/runtime/src/runtime/feature/aclgraph/stream_capture.cc:35)：stream 侧通过 `AclgraphManager` 分配级联 capture stream

换句话说，`Context` 还是 runtime 主上下文，`AclgraphManager` 只是挂在它上面的 ACLGraph feature 管理器，两者不是并列关系。

如果前面这些概念只看文字有点绕，可以先看一张关系图。后面再回来看每个提交在推动什么，会顺很多。

### 总图

```mermaid
flowchart LR
    User["用户调用 rt/acl API"]
    Api["src/runtime/api 对外 API"]
    ApiImpl["src/runtime/api/impl API 编排层 原 core/src/api_impl"]
    Feature["src/runtime/feature/aclgraph ACLGraph 特化逻辑"]
    ManagerGet["AclgraphManager::Get(ctx)"]
    Manager["AclgraphManager 挂在 Context 上的 ACLGraph 管理器"]
    Context["src/runtime/core Context 主上下文和基础运行时能力"]
    Registry["runtime_extension_registry core 和 feature 的注册桥"]
    CorePath["core 路径 Context::~Context / RdmaDbSend / FftsPlusTaskLaunch"]

    User --> Api
    Api --> ApiImpl
    ApiImpl --> Feature
    Feature --> ManagerGet
    ManagerGet --> Manager

    Feature -->|实现和维护 ACLGraph 扩展能力| Manager
    Manager -->|通过 context_ 使用基础运行时能力| Context
    Feature -->|静态注册 destroy handler capture lock provider| Registry
    CorePath -->|NotifyContextDestroy / GetContextCaptureLock| Registry
    Registry -->|回调到 Erase / GetCaptureLock| Manager
```

## 三、把 `api_impl` 从 `core` 挪到 `src/runtime/api/impl` 的原因

另一个重构重点是把原来的 `src/runtime/core/src/api_impl` 移动到现在的 [src/runtime/api/impl](/mnt/workspace/gitCode/cann/runtime/src/runtime/api/impl)。

这个改动主要是为了解决目录分层和实际依赖关系不一致的问题。

### 1. 原来的问题

原来 `api_impl` 放在 `core` 下，但它本身并不是纯 core 代码。
很多 API 入口除了调用 core 基础能力，也会调用 ACLGraph 等 feature 能力。

- `api_impl` 既要调用 core
- 也要调用 feature

如果它继续放在 `core` 下，就会给人一种“core 依赖 feature”的感觉，和分层原则冲突。

### 2. 调整后的层次

移动后层次变成：

- `src/runtime/core`
- `src/runtime/feature`
- `src/runtime/api/impl`

这样 `api/impl` 与 `core`、`feature` 平级。

新的依赖关系就很自然：

- `feature` 可以调用 `core`
- `api/impl` 可以调用 `core`
- `api/impl` 也可以调用 `feature`
- `core` 不需要直接调用 `feature`

因此，这次移动不是简单的目录整理，而是让“代码物理位置”和“逻辑依赖关系”重新对齐。

## 四、为什么要把 `api_impl.cc` / `api_impl_david.cc` 里的 capture 大块逻辑提到 `feature/aclgraph`

这次重构的另一个明显动作，是把 `api_impl.cc`、`api_impl_david.cc` 里和 capture/ACLGraph 强相关的大块逻辑抽到 `feature/aclgraph`。

当前实现里，`api/impl` 对这些 ACLGraph 特化路径不再自己展开实现，而是改成调用：

- [api_error_aclgraph.cc](/mnt/workspace/gitCode/cann/runtime/src/runtime/feature/aclgraph/api_error_aclgraph.cc:24)
- `HandleCaptureStreamWaitEvent`
- `HandleCaptureEventRecord`
- `HandleCaptureEventReset`

以及 capture event 处理封装：

- [aclgraph_capture_event.h](/mnt/workspace/gitCode/cann/runtime/src/runtime/feature/aclgraph/aclgraph_capture_event.h:20)
- `AclgraphCaptureEvent::Wait`
- `AclgraphCaptureEvent::Record`
- `AclgraphCaptureEvent::Reset`

### 这样拆分的原因

1. `api/impl` 应该是 API 编排层，不应该承载太多 feature 细节。  
   它更适合做：
   - 取当前上下文
   - 取当前流
   - 做公共参数处理
   - 调用 feature/core 能力

2. capture/ACLGraph 是 feature 语义。  
   这些逻辑放在 `feature/aclgraph` 下，职责更清晰。

3. `api_impl.cc` / `api_impl_david.cc` 体量都很大。  
   把 capture 大块代码抽出去，能减少主文件复杂度，也更方便后续单独维护 ACLGraph 行为。

最后落成的分工就是：

- `api/impl` 保留“入口协调”
- `feature/aclgraph` 承担“capture 特化逻辑”

这一步做完以后，`api_impl` 看起来更像一层路由和编排，而不是 ACLGraph 具体实现本身。

## 五、capture 相关属性/函数从 `Context`/通用路径迁移到 ACLGraph feature

这次重构不只是“改调用入口”，更重要的是把 capture 相关状态和行为重新收口到了 ACLGraph feature 侧。

包括但不限于：

1. capture mode / capture 锁相关状态  
   现在由 `AclgraphManager` 统一管理，比如：
   - `captureLock_`
   - `captureMode_`
   - `captureModeRefNum_`

2. capture stream / capture model 相关流程  
   集中在：
   - [aclgraph_manager.cc](/mnt/workspace/gitCode/cann/runtime/src/runtime/feature/aclgraph/aclgraph_manager.cc:156)
   - [stream_capture.cc](/mnt/workspace/gitCode/cann/runtime/src/runtime/feature/aclgraph/stream_capture.cc:19)
   - [capture_model.cc](/mnt/workspace/gitCode/cann/runtime/src/runtime/feature/aclgraph/capture_model.cc:239)
   - [capture_model_utils.cc](/mnt/workspace/gitCode/cann/runtime/src/runtime/feature/aclgraph/capture_model_utils.cc:83)

3. capture event 的 record/wait/reset 处理  
   集中在：
   - [api_error_aclgraph.cc](/mnt/workspace/gitCode/cann/runtime/src/runtime/feature/aclgraph/api_error_aclgraph.cc:24)
   - [v100/api_impl_capture_event.cc](/mnt/workspace/gitCode/cann/runtime/src/runtime/feature/aclgraph/v100/api_impl_capture_event.cc:26)
   - [v200/api_impl_david_capture_event.cc](/mnt/workspace/gitCode/cann/runtime/src/runtime/feature/aclgraph/v200/api_impl_david_capture_event.cc:26)

4. runtime operation 的 capture mode 检查  
   原来公共头文件中的 capture mode 宏被移除，当前通过 [AclgraphManager::CheckRuntimeOperation](/mnt/workspace/gitCode/cann/runtime/src/runtime/feature/aclgraph/aclgraph_manager.cc:102) 统一检查。  
   `api_impl.cc` 中的 `MemCopySync`、`MemCopySyncEx`、`MemSetSync`、`MemCopy2DSync`、`MemcpyHostTask` 等同步路径都改为调用这个接口。

这部分重构最直接的结果就是：原先分散在 `Context`、`api_impl`、部分 core 路径中的 capture 语义，被重新收口到 `feature/aclgraph`。后面再看 ACLGraph 行为，入口会集中很多。

## 六、为什么增加 `runtime_extension_registry`

当前代码里，原先的 `runtime_operation_guard` 已经改成了 [runtime_extension_registry](/mnt/workspace/gitCode/cann/runtime/src/runtime/core/inc/common/runtime_extension_registry.hpp:1)。

这是这几次重构里一个很关键、但容易被忽略的设计点。

### 背景问题

有些和 capture/ACLGraph 有关的逻辑：

- 既不是典型 API 入口逻辑
- 也不是纯 feature 内部逻辑
- 但又会在 core 某些路径里被触发

例如：

- `Context` 析构时，需要清理挂在这个 `Context` 上的 `AclgraphManager`
- `Context::RdmaDbSend`、`Context::FftsPlusTaskLaunch` 在 capture 场景里需要拿到 capture lock

这些路径如果直接让 `core` 去 include 并调用 `feature/aclgraph`，就会破坏“core 不直接调用 feature”的原则。

### 解决思路

因此引入了：

- [runtime_extension_registry.hpp](/mnt/workspace/gitCode/cann/runtime/src/runtime/core/inc/common/runtime_extension_registry.hpp:1)
- [runtime_extension_registry.cc](/mnt/workspace/gitCode/cann/runtime/src/runtime/core/src/common/runtime_extension_registry.cc:1)

它本质上提供的是一个轻量注册机制。

当前提供的类型和函数是：

- `RuntimeContextDestroyHandler`
- `RuntimeContextLockProvider`
- `RuntimeExtensionRegistry::RegisterContextDestroyHandler(...)`
- `RuntimeExtensionRegistry::RegisterContextLockProvider(...)`
- `RuntimeExtensionRegistry::NotifyContextDestroy(...)`
- `RuntimeExtensionRegistry::GetContextCaptureLock(...)`

当前已经注册的能力包括：

1. context destroy handler  
   由 ACLGraph feature 注册 `AclgraphManager::Erase`

2. context capture lock provider  
   由 ACLGraph feature 注册一个 `Context -> capture lock` 的获取函数，内部返回 `&AclgraphManager::Get(ctx).GetCaptureLock()`

注册位置在：

- [aclgraph_manager.cc](/mnt/workspace/gitCode/cann/runtime/src/runtime/feature/aclgraph/aclgraph_manager.cc:64)

这里通过静态注册：

- `RuntimeExtensionRegistry::RegisterContextDestroyHandler(...)`
- `RuntimeExtensionRegistry::RegisterContextLockProvider(...)`

core 侧使用位置：

- [context.cc](/mnt/workspace/gitCode/cann/runtime/src/runtime/core/src/context/context.cc:214)：`Context::~Context()` 调用 `NotifyContextDestroy(this)`
- [context_standard_soc.cc](/mnt/workspace/gitCode/cann/runtime/src/runtime/core/src/context/context_standard_soc.cc:136)：`RdmaDbSend` 通过 `GetContextCaptureLock(this)` 获取 capture lock
- [context_ffts_standard_soc.cc](/mnt/workspace/gitCode/cann/runtime/src/runtime/feature/ffts/context_ffts_standard_soc.cc:65)：`FftsPlusTaskLaunch` 通过 `GetContextCaptureLock(this)` 获取 capture lock

### 这样做的价值

1. core 不需要直接依赖 feature 头文件
2. 需要时只依赖一个稳定的 registry 接口
3. 真正实现由 feature 在初始化时注册进去

这是一种“反向注册、正向调用”的解耦方式。

- 为了守住“core 不直接调用 feature”的边界，但又让 core 能在必要时触达 ACLGraph 扩展能力，就增加了一个运行时注册桥接层 `runtime_extension_registry`

## 七、按提交看，这几次提交分别在推进什么

如果按讲解顺序往下说，这几次提交可以理解成一条连续推进的线，而不是互相独立的几个小 patch。

### 1. `13df66c4` `mv StreamBeginCapture to contextaclgraph`

这一提交主要在做：

- 初步把 `StreamBeginCapture` 等 ACLGraph 上下文能力从 `Context` 中剥离
- 抽离 capture event / capture model / capture context 逻辑
- 为后续 `AclgraphManager` 收口做准备

这是最核心的一次结构性重构。
主要完成了“ACLGraph 从原有 context/core 混合实现中剥离出来”的第一步。

### 2. `91d160f1` `mv core/api_impl to src/runtime/api_impl`

这一提交主要在做：

- `api_impl` 整体从 `core/src/api_impl` 移动到 `src/runtime/api_impl`
- `api_impl` 与 `core/feature` 变成平级目录

这是目录层次重构的第一步。

### 3. `ab3acd68` `recover api_error.cc`

这一提交主要在做：

- `recover api_error.cc`
- 把前面为搬运校验/逻辑造成的 `api_error.cc` 大改动做收敛
- 让 `api_error.cc` 更接近基线职责

这次重点不是新增能力，而是把前面重构过程中扩散到 `api_error.cc` 的内容重新收回来，避免公共错误处理层承担过多 ACLGraph 特化逻辑。

### 4. `0f307007` `mv api_impl to api/impl`

这一提交主要在做：

- 把临时目录 `src/runtime/api_impl` 进一步调整为最终目录 `src/runtime/api/impl`
- CMake、UT 源列表、include path 同步改到 `src/runtime/api/impl`

这次把 API 编排层的物理位置调整到当前最终形态。

### 5. `e6d45e21` `change class and file name`

这一提交主要在做：

- `ContextAclgraph` 最终改名为 `AclgraphManager`
- `context_aclgraph.cc` 最终改名为 `aclgraph_manager.cc`
- `runtime_operation_guard` 最终改名为 `runtime_extension_registry`
- 对应注册函数和调用函数改成 `RuntimeExtensionRegistry::*`

这次主要完成命名和文件结构收口，让类名、文件名、职责表达和当前代码状态一致。

## 八、这次重构的概括

1. 这次不是单点修 bug，而是把 ACLGraph/capture 从原来散落在 `Context`、`core/src/api_impl` 里的实现，收敛成一个相对清晰的 feature 管理层。

2. `AclgraphManager` 不是新的 runtime context，而是 `Context` 的 ACLGraph feature 管理器，通过 `ContextMap` 和 `AclgraphManager::Get(ctx)` 建立关联。

3. `api_impl` 从 `core` 挪到 `src/runtime/api/impl`，本质是为了让它作为 API 编排层，可以同时调用 core 和 feature，而不破坏“core 不直接调用 feature”的层次原则。

4. `api_impl.cc` / `api_impl_david.cc` 里大量 capture 逻辑被提到 `feature/aclgraph`，让 `api/impl` 只做通用流程协调。

5. 对于必须让 core 间接访问 feature 能力、但又不能直接依赖 feature 的场景，引入了 `runtime_extension_registry` 做注册桥接。

6. 同步内存等 runtime operation 的 capture mode 检查，通过 `AclgraphManager::CheckRuntimeOperation` 收口到 ACLGraph feature 侧。

## 九、这次重构的收益

- 分层更清楚：core、feature、api/impl 的职责边界更明确
- 依赖更合理：避免 core 直接依赖 feature
- 代码更集中：ACLGraph/capture 逻辑更多收口到 `feature/aclgraph`
- 命名更准确：`AclgraphManager` 比 `ContextAclgraph` 更强调“管理 ACLGraph feature 状态和行为”，而不是暗示它是另一个 context
- 维护成本更低：后续改 capture 行为时，定位代码更直接
- 可扩展性更好：以后如果还有别的 feature 需要向 core 暴露少量能力，也可以沿用 `runtime_extension_registry` 这种注册桥接方式
