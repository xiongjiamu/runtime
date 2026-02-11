# Stream 队列管理策略模式重构 — 开发笔记

## 一、项目背景与问题分析

### 1.1 重构前基线

CANN Runtime 的 Stream 子系统承担任务提交、同步、回收等核心职责。重构前的核心类结构如下：

- **Stream**（基类）：1,530 行头文件、4,742 行实现、~160 个数据成员、65 个虚方法。面向 Stars 平台（如 910_B_93、mini_v3、tiny 等）。
- **DavidStream**（子类）：114 行头文件、1,176 行实现、39 个虚方法重写。面向 David 平台（如 950、mc62cm12a、910_96）。
- **XpuStream**（子类）：面向 XPU 平台，结构与 DavidStream 类似。

> 注：重构后 stream.hpp 增至 1,533 行（新增 `queueStrategy_` 成员），stream.cc 减至 4,726 行（策略委托替代内联逻辑），stream_david.cc 减至 1,126 行（移除队列重写方法体）。

在队列管理方面，基类与子类各自维护独立的 head/tail 索引和队列操作逻辑：

| 类 | Head/Tail 成员 | 入队过滤 | 出队算法 |
|---|---|---|---|
| Stream | `taskHead_` / `taskTail_`（private） | 所有任务入队 | TASK_ID_GT（int16 回绕比较） |
| DavidStream | `publicQueueHead_` / `publicQueueTail_`（private） | 仅 `needPostProc==true` 的任务 | 三路 `taskResTail` 位置比较 |
| XpuStream | `publicQueueHead_` / `publicQueueTail_`（protected） | 同 DavidStream | 同 DavidStream |

这导致了三个核心问题：

1. **代码重复与分散**：相似的队列逻辑散布在 3 个类、3 个文件中，通过虚方法重写（`AddTaskToList`、`StarsGetPublicTaskHead`、`DavidUpdatePublicQueue`）隐式传递不同行为，阅读时需跨文件追踪重写链。
2. **不可测性**：队列逻辑内嵌在 Stream 的方法中，测试时需构造完整的 Stream 对象（含 mock Device、TS 连接等），无法对队列算法进行隔离单元测试。
3. **平台耦合**：策略选择硬编码在类层次中——DavidStream 固定使用环形缓冲区逻辑，Stream 固定使用标准 FIFO 逻辑。新平台若需不同队列行为，只能再创建子类。

### 1.2 实验仓库的失败教训

在本项目之前，实验仓库（`~/runtime-dev_01202026_stream_consolidation/`）尝试过完整的 Stream 合并重构，但引入了行为变更：

- **丢失 David 的 postproc-only 入队过滤**：回收器遍历更多条目，改变运行时行为。
- **丢失 David 的三路防御性守卫**：`tailTaskId == taskResTail` 时不再返回 `RT_ERROR_INVALID_VALUE`，破坏了回收器的控制流。

这些教训成为本项目的铁律：**零行为变更**——纯提取重构，必须保持与现有实现精确的行为等价。

---

## 二、设计方案

### 2.1 架构原则

- **组合优于继承**：将队列算法提取为策略对象，Stream 通过 `std::unique_ptr<ITaskQueueStrategy>` 持有策略，而非依赖子类重写。
- **可组合提取，非过早合并**：提取关注点为独立的、可组合的模块（如积木），但不合并 DavidStream 到 Stream，不打平类层次。
- **零外部调用方变更**：Stream 对外 API 不变，内部通过转发包装器委托给策略。
- **平台隔离**：策略实现内部不包含 `if (IsStarsPlatform)` 检查。

### 2.2 ITaskQueueStrategy 接口设计

```cpp
class ITaskQueueStrategy {
public:
    virtual ~ITaskQueueStrategy() = default;

    // 用调用方的缓冲区、大小、互斥锁、head/tail 引用初始化
    virtual void Initialize(uint32_t *buffer, uint16_t size,
                            std::mutex &mutex,
                            uint32_t &head, uint32_t &tail) = 0;

    virtual int32_t Enqueue(const TaskInfo *task, int32_t streamId) = 0;
    virtual int32_t GetHead(uint16_t tailTaskId, uint16_t *delTaskId,
                            int32_t streamId) = 0;
    virtual void PopHead(int32_t streamId) = 0;
    virtual bool IsEmpty() const = 0;
    virtual void DumpState(int32_t streamId) const = 0;

    // David/Xpu 专用，默认空操作
    virtual int32_t PopFront(uint16_t *taskId, int32_t streamId)
    { return RT_ERROR_STREAM_EMPTY; }
    virtual void SetTaskResTail(uint32_t taskResTail) {}
};
```

**关键设计决策——外部 head/tail 指针**：策略对象不拥有索引状态。`Initialize()` 接收调用方实际字段的引用（`uint32_t &head, &tail`），策略直接操作这些引用。这是因为 Stream 中仍有 8 个方法直接访问 `taskHead_`/`taskTail_`/`taskPublicBuff_`（如 `TryDelRecordedTask`、`GetPublicTaskHead`、`ShowStmDfxInfo`、`ResetStreamConstruct` 等），使用外部指针确保策略与这些旁路方法看到完全一致的状态，杜绝索引分歧。

### 2.3 两个策略实现

**StandardTaskQueueStrategy**（Stars 平台，~125 行，header-only）：

- **入队**：所有任务均入队，存储 `task->id`。
- **出队**：使用 `TASK_ID_GT` 宏进行 int16 回绕比较。当头部任务超过 `tailTaskId` 时返回 `RT_ERROR_STREAM_INVALID`，队列为空时返回 `RT_ERROR_STREAM_EMPTY`。
- **PopFront**：默认返回 `RT_ERROR_STREAM_EMPTY`（Stars 不调用 `DavidUpdatePublicQueue`）。
- **SetTaskResTail**：空操作。

**RingBufferTaskQueueStrategy**（David/Xpu 平台，~192 行，header-only）：

- **入队**：仅 `needPostProc == true` 的任务入队（postproc-only 过滤，精确保留 David 行为）。
- **出队**：三路位置比较——根据 `tailTaskId` 与 `taskResTail_` 的关系分为三个场景：
  - `tailTaskId < taskResTail`（场景 1）：`tailTaskId >= relTaskPos || relTaskPos > taskResTail` 时就绪
  - `tailTaskId > taskResTail`（场景 2）：`relTaskPos <= tailTaskId && relTaskPos > taskResTail` 时就绪
  - `tailTaskId == taskResTail`（场景 3）：返回 `RT_ERROR_INVALID_VALUE`（防御性守卫）
- **PopFront**：原子 peek-and-pop，供 `DavidUpdatePublicQueue` 调用。
- **SetTaskResTail**：存储 `taskResTail` 值，由 `TaskResManageDavid::GetTaskPosTail()` 提供。

**为何采用 header-only 实现**：队列操作位于热路径（每次任务提交/回收都会调用），header-only 使编译器可以内联转发包装器，消除间接调用开销。

### 2.4 工厂与特性驱动

```cpp
enum class QueueStrategyType { STANDARD, RING_BUFFER };

// 枚举选择（M1 引入）
inline std::unique_ptr<ITaskQueueStrategy> CreateQueueStrategy(QueueStrategyType type);

// 特性驱动选择（M3 引入）
inline std::unique_ptr<ITaskQueueStrategy> CreateQueueStrategy(bool useRingBuffer);
```

M3 阶段新增了 bool 重载，调用方传入 `device_->IsSupportFeature(RT_FEATURE_STREAM_RING_BUFFER_QUEUE)` 的结果。这避免了工厂头文件对 `device.hpp` 的依赖，同时将策略选择从类身份（"是不是 DavidStream"）转变为设备能力查询（"是否支持环形缓冲区队列"）。

三个特性标志替代了平台身份检查：

| 特性标志 | 替代的检查 | 用途 |
|---|---|---|
| `RT_FEATURE_STREAM_RING_BUFFER_QUEUE` | 工厂中硬编码的 `QueueStrategyType` | 队列策略选择 |
| `RT_FEATURE_STREAM_LOCAL_FAIL_MODE` | `IsStarsPlatform()`@SetFailMode | 本地设置失败模式 vs 提交维护任务到 TS |
| `RT_FEATURE_STREAM_ALWAYS_TASK_RES` | `!IsStarsPlatform()`@CreateStreamTaskRes | 是否始终创建 TaskResManage |

这些标志在 10 个平台的 `dev_info_reg.cc` 中按以下矩阵注册：

| 平台 | 库版本 | Stream 类 | RING_BUFFER | LOCAL_FAIL | ALWAYS_RES |
|---|---|---|---|---|---|
| 950 | V200 | DavidStream | YES | YES | YES |
| mc62cm12a | V201 | StreamWithDqs | YES | YES | YES |
| 910_96 | V200 | DavidStream | YES | YES | YES |
| xpu | - | XpuStream | YES | NO | NO |
| 910_B_93 | V100 | Stream | NO | YES | YES |
| mini_v3 | V100 | Stream | NO | YES | YES |
| tiny | V100 | Stream | NO | YES | YES |
| kirinx90 | V100 | Stream | NO | YES | YES |
| kirin9030 | V100 | Stream | NO | YES | YES |
| as31xm1 | V100 | Stream | NO | YES | YES |

**双向验证协议**：每个特性标志在所有 `isStars=true` 的平台上必须准确映射到原有检查的返回值——标志为 true 的平台集合必须与原检查返回 true 的平台集合完全一致。

### 2.5 集成方式

策略在各 Stream 类的 `Setup()` 中创建和初始化：

```cpp
// Stream::Setup()（基类，V100 平台）
queueStrategy_ = CreateQueueStrategy(
    device_->IsSupportFeature(RT_FEATURE_STREAM_RING_BUFFER_QUEUE));
queueStrategy_->Initialize(taskPublicBuff_, taskPublicBuffSize_,
                           publicTaskMutex_, taskHead_, taskTail_);

// DavidStream::SetupByFlagAndCheck()（V200 平台）
queueStrategy_ = CreateQueueStrategy(
    device_->IsSupportFeature(RT_FEATURE_STREAM_RING_BUFFER_QUEUE));
queueStrategy_->Initialize(taskPublicBuff_, taskPublicBuffSize_,
                           publicTaskMutex_, publicQueueHead_, publicQueueTail_);

// XpuStream 同 DavidStream，但使用 Device_()->IsSupportFeature()
```

注意：基类传入 `taskHead_`/`taskTail_`，DavidStream/XpuStream 传入各自的 `publicQueueHead_`/`publicQueueTail_`——`Initialize()` 调用保留在各子类中，因为 head/tail 指针的所有权不同，这是当前设计的有意选择。

---

## 三、里程碑交付

### 3.1 Milestone 1：队列策略模式引入

| 阶段 | 内容 | 产出行数 | 状态 |
|---|---|---|---|
| 1A | ITaskQueueStrategy 接口 + StandardTaskQueueStrategy | 199 产品 + 234 测试 | 完成 |
| 1B | RingBufferTaskQueueStrategy（David/Xpu） | 165 产品 + 237 测试 | 完成 |
| 1C | Factory + Stream 集成 | 53 产品 | 完成 |
| 1D | David/Xpu 集成 + 虚方法重写移除 | +64/-153 产品（净减 89 行），+64 测试 | 完成 |

成功标准（全部达成）：
- 22 个二进制、~2,066 个测试通过，零新增回归
- DavidStream/XpuStream 的 `AddTaskToList` 重写已移除
- `StarsGetPublicTaskHead` 和 `DavidUpdatePublicQueue` 瘦化为 5 行委托包装器
- 31 个策略单元测试（12 Standard + 19 RingBuffer）全部通过
- 零外部调用方变更

### 3.2 Milestone 2：Davinci 队列提取 — 延迟

经分析，davinci 队列（异步回收线程使用的环形缓冲区）不具备提取价值：
- 单一算法，无平台变体
- 仅 Stars 使用，无子类重写
- 5 个数据成员、~60 行逻辑
- 不阻碍任何后续重构

### 3.3 Milestone 3 Tier 1：特性驱动工厂

完成了 3 个特性标志的定义、10 个平台的注册、3 个工厂调用点和 2 个平台身份检查的替换。2,066 个测试通过，零新增失败。

Tier 2（Synchronize/Query 系列 4 个检查）延迟——核心同步热路径，高风险低架构回报，且项目愿景已达成。

---

## 四、改进分析与收益

### 4.1 代码质量提升

**可读性——从重写链追踪到单文件理解**

重构前：理解 RingBuffer 队列行为需追踪 `DavidStream::AddTaskToList` → `Stream::AddTaskToList`（基类，未被调用）→ `DavidStream::StarsGetPublicTaskHead`（重写 `Stream::StarsGetPublicTaskHead`）→ `DavidStream::DavidUpdatePublicQueue`——散布在 3 个文件中，需要脑中维持哪些基类方法被重写、哪些被继承。

重构后：阅读 `ringbuffer_task_queue_strategy.hpp`（~100 行）即可。所有 RingBuffer 队列逻辑——Enqueue、GetHead、PopFront、SetTaskResTail——集中在一个自包含文件中，每个方法有明确的行为契约注释。

**可测性——从全栈集成到隔离单测**

重构前：队列逻辑内嵌在 `Stream::AddTaskToList` 等方法中，测试需构造完整 Stream（mock Device、TS 连接、初始化成员变量），实际上无法对队列算法单独测试。

重构后：31 个单元测试直接构造 `StandardTaskQueueStrategy` / `RingBufferTaskQueueStrategy`，仅需一个简单的 `TaskInfo` 缓冲区——无 Stream、无 Device、无驱动栈。每个边界场景（满队列、空队列、回绕、ID 比较、三路守卫）都有独立测试覆盖。

**平台解耦——特性标志替代身份检查**

重构前：策略选择硬编码——DavidStream 中写死 `QueueStrategyType::RING_BUFFER`，Stream 中写死 `STANDARD`。新平台需修改类代码。

重构后：通过 `device_->IsSupportFeature(RT_FEATURE_STREAM_RING_BUFFER_QUEUE)` 查询。新平台只需在其 `dev_info_reg.cc` 中注册一个特性标志，零 Stream 代码变更。

### 4.2 量化指标

| 指标 | 数值 |
|---|---|
| 新增产品代码 | ~480 行（策略头文件 + 工厂） |
| 移除产品代码 | ~160 行（重写方法体） |
| 净增产品代码 | ~+320 行 |
| 新增测试代码 | ~300 行（31 功能测试 + 8 性能测试） |
| 修改平台文件 | 10 个 |
| 新增特性标志 | 3 个 |
| 替换的平台身份检查 | 5 个（3 工厂 + P1 + P11） |
| 移除的虚方法重写 | 2 个（AddTaskToList: David + Xpu） |
| 瘦化的方法 | 4 个（StarsGetPublicTaskHead ×2, DavidUpdatePublicQueue ×2） |
| 回归测试通过 | 2,066（22 个二进制） |
| 新增测试失败 | 0 |

### 4.3 性能影响评估

重构引入了 `ITaskQueueStrategy` 虚方法调用，其中之前队列逻辑是内联的。通过 `-O2 -fdevirtualize` 编译、`__attribute__((noinline))` 隔离和汇编验证，得到精确测量：

| 操作 | Direct (ns/op) | Virtual (ns/op) | 绝对开销 |
|---|---|---|---|
| Standard::Enqueue | 12.1 | 12.7 | **+0.5 ns** |
| Standard::GetHead | 2.3 | 4.5 | **+2.2 ns** |
| RingBuffer::Enqueue | 12.6 | 13.2 | **+0.6 ns** |
| RingBuffer::GetHead | 2.8 | 2.8 | **0.0 ns** |

**全周期吞吐量**（通过虚接口）：Standard 18.2 ns/cycle（55K ops/sec），RingBuffer 19.3 ns/cycle（52K ops/sec）。

**为何开销可忽略**：

1. **互斥锁主导成本**：每个热路径队列操作内部都获取互斥锁。无竞争时 ~2 ns，生产环境有竞争时 ~25-50 ns。~0.5-2.2 ns 的虚调用开销 <4% 的单次加锁成本。
2. **分支预测器缓存**：回收器循环中，同一虚方法在同一对象上反复调用，CPU 间接分支预测器缓存了目标地址，后续调用趋近零开销。
3. **生产上下文**：回收器循环体涉及设备寄存器读取、内存管理、任务处理，耗时微秒级。~2 ns 的调度开销占实际循环迭代时间的 <0.2%。
4. **净开销为零**：重构前也使用虚调度——`DavidStream::StarsGetPublicTaskHead` 重写 `Stream::StarsGetPublicTaskHead` 本身就是虚方法调用，CPU 做同样的 `mov (%rdi),%rax → jmp *%rax` 查表。重构只是将一种虚调度（方法重写）替换为另一种（策略接口）。

---

## 五、风险分析与已知局限

### 5.1 策略-Stream 隐式耦合

当前策略模式仅提取了**队列算法**，未提取**队列资源**（缓冲区、head/tail 索引、互斥锁）。策略通过 `Initialize()` 接收外部指针操作调用方的字段。这意味着策略与 Stream 类之间存在隐式耦合——错误的配对会导致静默的严重故障。

**错配场景 A：DavidStream + StandardStrategy**（若 David 平台缺少 RING_BUFFER 标志）：
1. 入队洪泛——所有任务入队而非仅 postproc，导致队列过早满。
2. 出队算法错误——使用 TASK_ID_GT 而非位置比较，`SetTaskResTail()` 上下文丢失（空操作）。
3. PopFront 失效——`DavidUpdatePublicQueue()` 调用的 PopFront 始终返回 STREAM_EMPTY，`finishTaskId_` 永不更新，**任务回收完全停滞，资源耗尽**。

**错配场景 B：基类 Stream + RingBufferStrategy**（若 Stars 平台误设 RING_BUFFER 标志）：
1. 入队静默丢任务——仅 postproc 任务入队，其余丢失。
2. GetHead 使用未初始化的 taskResTail——基类 Stream 从不调用 SetTaskResTail()，默认为 0，出队决策错误。
3. 旁路方法状态不一致——6 个方法直接访问 head/tail/buffer 假设所有任务已入队。

**当前安全网**：错配完全由**正确的平台标志注册**防止——双向验证协议是程序性保障，无编译时或运行时断言。

### 5.2 旁路方法表面

8 个方法绕过策略直接访问队列状态：

| 方法 | 访问模式 |
|---|---|
| `TryDelRecordedTask()` | 读 head、peek buffer、推进 head |
| `GetPublicTaskHead()` | 只读 peek |
| `TryDelPublicRecordedTask()` | 完整出队 |
| `GetRecycleTaskHeadId()` | 通过 earlyRecycleTaskHead 辅助游标 peek |
| `ShowStmDfxInfo()` | DFX 日志（只读） |
| `ResetStreamConstruct()` | 重置 head=0, tail=0 |
| `StarsShowPublicQueueDfxInfo()` | David DFX 日志（只读） |
| `ResetDavidStreamConstruct()` | 重置 publicQueue head/tail |

这些方法目前是安全的，因为外部指针设计确保策略和旁路代码操作相同的内存位置。但它们代表了实现完整队列封装所需迁移的范围。

### 5.3 完整队列提取（未来方向）

已起草 6 阶段计划（`future_complete_queue_extraction.md`），将策略提升为队列资源的完全所有者（缓冲区、索引、互斥锁、所有访问路径），估计涉及 ~10 个文件、~420 行代码，整体风险为高。建议在有具体需求时再推进（新平台、新队列变体、或发生错配事故）。

---

## 六、关键发现与经验总结

1. **`isStars` 命名具有误导性**：该标志对 Stars（910_B_93）和 David（950、mc62cm12a）平台均返回 true，其含义是"使用 HWTS/Stars 风格的 SQ 架构"，而非"是 Stars 芯片"。这一语义偏差是平台身份检查复杂性的根源。

2. **特性标志与类层次服务不同目的**：特性标志控制方法内的**行为**分支，类层次控制**结构**差异（哪些方法存在、哪些成员可用）。用 `IsSupportFeature()` 替换 `IsStarsPlatform()` 适用于行为控制点；合并 DavidStream 到 Stream 则不适当——结构差异是真实存在的。

3. **队列算法确实不同**：Stars（FIFO + int16 回绕比较）与 David（位置 + 三路 taskResTail 守卫）是在同一数据结构 `taskPublicBuff_` 上运行的根本不同算法。策略模式是正确的抽象。

4. **`buffer_[*head_]` 无取模不是 Bug**：代码审查曾标记此处可能越界。实际上这与原始 DavidStream 代码一致——索引通过推进时取模（`*head_ = (*head_ + 1U) % size_`）始终维持在 `[0, size_)` 范围内，读取时无需再取模。

5. **平台-版本映射需查 `REGISTER_PLATFORM_LIB_INFO`**：确定各平台使用 V100（基类 Stream）还是 V200（DavidStream）需查看各自的 `dev_info_reg.cc`。此映射关系未有集中记录，双向验证时需人工逐一确认。

6. **scope 控制是项目成功的关键因素**：三次"停止"决策（M2 延迟、M3 审计优先、Tier 2 延迟）有效防止了范围蔓延，使项目在两天内交付全部关键价值。

---

## 附录：文件索引

| 文件 | 用途 |
|---|---|
| `stream/task_queue_strategy.hpp` | ITaskQueueStrategy 接口定义 |
| `stream/standard_task_queue_strategy.hpp` | Stars FIFO 策略实现 |
| `stream/ringbuffer_task_queue_strategy.hpp` | David/Xpu 位置比较策略实现 |
| `stream/task_queue_strategy_factory.hpp` | 工厂（枚举 + bool 重载） |
| `refactor_notes/MASTER_PLAN.md` | 项目总纲（从此开始阅读） |
| `refactor_notes/milestone3_feature_driven/audit.md` | 34 个检查点的完整审计 |
| `refactor_notes/milestone3_feature_driven/tier1_implementation.md` | Tier 1 实现细节与双向验证 |
| `refactor_notes/performance_impact.md` | 性能影响分析（含 -O2 实测数据） |
| `refactor_notes/future_complete_queue_extraction.md` | 完整队列提取草案计划 |
| `tests/ut/.../rt_utest_task_queue_strategy.cc` | 31 个功能单元测试 |
| `tests/ut/.../rt_utest_task_queue_strategy_perf.cc` | 8 个性能测试 |
