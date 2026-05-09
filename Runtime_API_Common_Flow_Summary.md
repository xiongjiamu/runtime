# Runtime 接口共通流程总结

## 核心发现：所有 Runtime 接口遵循统一的执行框架

所有 Runtime 接口（`aclrtLaunchKernel`、`rtsValueWrite`、`rtsValueWait`、`rtMemcpyAsync`、`rtEventRecord`等）都遵循相同的模式：**在 Stream 上下发任务，构造 SQE，传递到 Device 侧执行**。

---

## 核心共通流程图

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                              Host 端（用户侧）                                │
└─────────────────────────────────────────────────────────────────────────────┘

用户代码调用 API
    │
    │  aclrtLaunchKernel(kernel, args, stream)
    │  rtsValueWrite(devAddr, value, stream)
    │  rtMemcpyAsync(dst, src, size, stream)
    │  rtEventRecord(event, stream)
    │  ...
    ↓
┌──────────────────────────────────────────────────────────────────────────────┐
│  【步骤1】参数校验和Context获取                                              │
│  ├─ CurrentContext() - 获取当前Context                                      │
│  ├─ 检查Context有效性                                                       │
│  ├─ 检查Stream有效性                                                        │
│  ├─ 检查Stream Context一致性                                               │
│  ├─ 检查芯片特性支持（可选）                                                │
└──────────────────────────────────────────────────────────────────────────────┘
    ↓
┌──────────────────────────────────────────────────────────────────────────────┐
│  【步骤2】分配 TaskInfo（任务信息结构体）                                    │
│  ├─ stm->AllocTask(taskType)                                               │
│  ├─ 在 Stream 上分配一个 task slot                                         │
│  ├─ 返回 TaskInfo* 指针                                                    │
│  │                                                                          │
│  关键检查：                                                                 │
│  ├─ GetCaptureStatus() - 如果是capture stream，调用AllocCaptureTask        │
│  ├─ IsTaskGroupUpdate() - 如果是task group update，返回已有的task          │
│  ├─ taskResMang_ != nullptr - 如果有资源管理器，使用预分配的task           │
└──────────────────────────────────────────────────────────────────────────────┘
    ↓
┌──────────────────────────────────────────────────────────────────────────────┐
│  【步骤3】初始化 TaskInfo                                                   │
│  ├─ TaskCommonInfoInit(taskInfo) - 初始化通用信息                          │
│  ├─ 设置 task 特定参数：                                                   │
│  │   ├─ Kernel: kernel地址、参数地址、blockDim                            │
│  │   ├─ ValueWrite: devAddr、value                                        │
│  │   ├─ ValueWait: devAddr、value、flag                                   │
│  │   ├─ Memcpy: dstAddr、srcAddr、size                                    │
│  │   ├─ Event: eventId、eventFlag                                         │
│  ├─ 设置 typeName、type（task类型）                                        │
│  ├─ 设置 stream、id（task ID）                                             │
└──────────────────────────────────────────────────────────────────────────────┘
    ↓
┌──────────────────────────────────────────────────────────────────────────────┐
│  【步骤4】提交 Task 到 Device                                               │
│  ├─ device_->SubmitTask(taskInfo, callback)                                │
│  │                                                                          │
│  内部流程：                                                                 │
│  ├─ ToCommand(taskInfo, &command) - 转换为 rtCommand_t                     │
│  ├─ ToSqe(command, &sqe) - 转换为 SQE                                      │
│  ├─ Driver->SendTask(sqe) - 下发 SQE 到硬件                                │
└──────────────────────────────────────────────────────────────────────────────┘
    ↓
┌──────────────────────────────────────────────────────────────────────────────┐
│  【步骤5】构造 SQE（Stream Queue Entry）                                    │
│  ├─ ConstructSqeForXXXTask(taskInfo, &sqe)                                 │
│  │                                                                          │
│  关键步骤：                                                                 │
│  ├─ memset_s(sqe, 0, sizeof(sqe)) - 清空 SQE                              │
│  ├─ 设置 SQE Header：                                                      │
│  │   ├─ type: SQE类型（KERNEL/WRITE_VALUE/WAIT_VALUE/MEMCPY等）           │
│  │   ├─ rt_stream_id: Stream ID                                           │
│  │   ├─ task_id: Task ID                                                  │
│  │   ├─ ie/pre_p/post_p: 中断标志                                         │
│  │   ├─ wr_cqe: 是否生成 CQE                                              │
│  ├─ 设置 SQE Body（task特定数据）：                                        │
│  │   ├─ Kernel: funcAddr、argsAddr、blockDim、kernelFlag                  │
│  │   ├─ ValueWrite: write_addr、write_value                               │
│  │   ├─ ValueWait: wait_addr、wait_value、wait_flag                       │
│  │   ├─ Memcpy: dst_addr、src_addr、size                                  │
│  │   ├─ Event: event_id、event_flag                                       │
└──────────────────────────────────────────────────────────────────────────────┘
    ↓
┌──────────────────────────────────────────────────────────────────────────────┐
│  【步骤6】下发 SQE 到 SQ（Stream Queue）                                    │
│  ├─ Driver->SendTask(sqe)                                                  │
│  │                                                                          │
│  内部操作：                                                                 │
│  ├─ 将 SQE 写入 SQ（环形缓冲区）                                           │
│  ├─ 更新 SQ tail 指针：SetSqTail(sqId, newTail)                            │
│  ├─ 通知 Hardware 有新 task                                               │
└──────────────────────────────────────────────────────────────────────────────┘
    ↓
┌─────────────────────────────────────────────────────────────────────────────┐
│                              Device 端（硬件侧）                             │
└─────────────────────────────────────────────────────────────────────────────┘

┌──────────────────────────────────────────────────────────────────────────────┐
│  【步骤7】Hardware Scheduler 执行                                           │
│  ├─ Scheduler 读取 SQ head 指针                                            │
│  ├─ 从 SQ 读取 SQE                                                         │
│  ├─ 解析 SQE Header：获取 type、stream_id、task_id                        │
│  ├─ 根据 type 执行不同操作：                                               │
│  │   ├─ KERNEL: 加载 kernel，执行计算                                     │
│  │   ├─ WRITE_VALUE: *devAddr = value                                     │
│  │   ├─ WAIT_VALUE: wait until *devAddr == value                          │
│  │   ├─ MEMCPY: memcpy(dst, src, size)                                    │
│  │   ├─ EVENT_RECORD: record event                                        │
│  │   ├─ EVENT_WAIT: wait event                                            │
│  ├─ 更新 SQ head 指针                                                      │
│  ├─ 如果 wr_cqe=1，生成 CQE (Completion Queue Entry)                      │
│  ├─ 写入 CQE 到 CQ (Completion Queue)                                      │
└──────────────────────────────────────────────────────────────────────────────┘
    ↓
  Task 执行完成
```

---

## 核心概念详解

### 1. Stream（流）

```
┌─────────────────────────────────────────────────────────┐
│  Stream（流）                                            │
│  ├─ Stream ID                                            │
│  ├─ SQ（Stream Queue）- 硬件任务队列                     │
│  │   ├─ SQ Base Address                                  │
│  │   ├─ SQ Head Pointer（硬件读取位置）                 │
│  │   ├─ SQ Tail Pointer（软件写入位置）                 │
│  │   ├─ SQ Depth（队列深度）                             │
│  ├─ CQ（Completion Queue）- 完成队列                    │
│  │   ├─ CQ Base Address                                  │
│  │   ├─ CQ Head Pointer                                  │
│  │   ├─ CQ Tail Pointer                                  │
│  ├─ Model（绑定的 Model，可选）                         │
│  ├─ Context（所属 Context）                             │
│  ├─ Device（所属 Device）                               │
└─────────────────────────────────────────────────────────┘
```

**作用**：
- 管理任务的执行顺序
- 提供任务队列（SQ）
- 提供完成队列（CQ）
- 确保任务按顺序执行

---

### 2. TaskInfo（任务信息）

```
┌─────────────────────────────────────────────────────────┐
│  TaskInfo（Host侧任务描述）                              │
│  ├─ stream: Stream*                                      │
│  ├─ id: uint16_t（Task ID）                             │
│  ├─ type: tsTaskType_t（KERNEL/WRITE_VALUE/WAIT等）     │
│  ├─ typeName: const char*                                │
│  ├─ updateFlag: 更新标志                                 │
│  ├─ taskOwner: 任务归属                                  │
│  ├─ u: union（task特定数据）                            │
│  │   ├─ aicTaskInfo: Kernel task                       │
│  │   ├─ memWriteValueTask: ValueWrite task              │
│  │   ├─ memWaitValueTask: ValueWait task                │
│  │   ├─ memcpyTask: Memcpy task                         │
│  │   ├─ eventTask: Event task                           │
│  │   ├─ labelTask: Label task                           │
│  │   └─────────────────────────────────────────────...─┘
└─────────────────────────────────────────────────────────┘
```

**作用**：
- Host 侧的任务描述结构体
- 包含任务的所有信息
- 用于传递到 Device 层

---

### 3. SQE（Stream Queue Entry）

```
┌─────────────────────────────────────────────────────────┐
│  SQE（Device侧任务描述）                                 │
│  ├─ Header（通用部分）                                   │
│  │   ├─ type: SQE类型                                   │
│  │   ├─ rt_stream_id: Stream ID                         │
│  │   ├─ task_id: Task ID                                │
│  │   ├─ ie: 中断方向                                     │
│  │   ├─ pre_p: 前中断                                    │
│  │   ├─ post_p: 后中断                                   │
│  │   ├─ wr_cqe: 是否写CQE                                │
│  ├─ Body（task特定部分）                                 │
│  │   ├─ Kernel SQE:                                     │
│  │   │   ├─ funcAddr、argsAddr                          │
│  │   │   ├─ blockDim、kernelFlag                        │
│  │   ├─ ValueWrite SQE:                                 │
│  │   │   ├─ write_addr_low/high                         │
│  │   │   ├─ write_value_part0/part1                     │
│  │   ├─ ValueWait SQE:                                  │
│  │   │   ├─ wait_addr_low/high                          │
│  │   │   ├─ wait_value_part0/part1                      │
│  │   │   ├─ wait_flag                                   │
│  │   ├─ Memcpy SQE:                                     │
│  │   │   ├─ dst_addr、src_addr                          │
│  │   │   ├─ size                                        │
│  │   ├─ Event SQE:                                      │
│  │   │   ├─ event_id、event_flag                        │
│  │   ├─ Label SQE:                                      │
│  │   │   ├─ label_id、label_addr                        │
│  │   └─────────────────────────────────────────────...─┘
└─────────────────────────────────────────────────────────┘
```

**作用**：
- Device 侧的任务描述
- Hardware 可识别的格式
- 写入 SQ 后由 Hardware 执行

---

### 4. SQ 和 CQ（队列）

```
┌─────────────────────────────────────────────────────────────────────────┐
│  SQ（Stream Queue）- 任务提交队列                                        │
│  ┌─────────────────────────────────────────────────────────────────┐   │
│  │  SQ[0]: SQE0 (Kernel task)                                      │   │
│  │  SQ[1]: SQE1 (ValueWrite task)                                  │   │
│  │  SQ[2]: SQE2 (Memcpy task)                                      │   │
│  │  SQ[3]: SQE3 (EventRecord task)                                 │   │
│  │  SQ[4]: SQE4 (ValueWait task)                                   │   │
│  │  SQ[5]: SQE5 (Kernel task)                                      │   │
│  │  SQ[6]: SQE6 (空闲)                                             │   │
│  │  SQ[7]: SQE7 (空闲)                                             │   │
│  │  ...                                                            │   │
│  │  SQ[N-1]: SQE(N-1) (空闲)                                       │   │
│  └─────────────────────────────────────────────────────────────────┘   │
│  ├─ Head Pointer（硬件读取位置）：指向下一个要执行的 SQE               │
│  ├─ Tail Pointer（软件写入位置）：指向下一个空闲 slot                 │
│  ├─ 环形缓冲区：Head/Tail 到达末尾后回到开头                           │
└─────────────────────────────────────────────────────────────────────────┘

┌─────────────────────────────────────────────────────────────────────────┐
│  CQ（Completion Queue）- 任务完成队列                                    │
│  ┌─────────────────────────────────────────────────────────────────┐   │
│  │  CQ[0]: CQE0 (SQE0 完成)                                        │   │
│  │  CQ[1]: CQE1 (SQE1 完成)                                        │   │
│  │  CQ[2]: CQE2 (SQE2 完成)                                        │   │
│  │  CQ[3]: CQE3 (空闲)                                             │   │
│  │  CQ[4]: CQE4 (空闲)                                             │   │
│  │  ...                                                            │   │
│  └─────────────────────────────────────────────────────────────────┘   │
│  ├─ Head Pointer（软件读取位置）：检查已完成的 task                    │
│  ├─ Tail Pointer（硬件写入位置）：写入完成的 CQE                       │
│  ├─ 用于同步：Host 可通过 CQ 知道 task 是否完成                        │
└─────────────────────────────────────────────────────────────────────────┘
```

---

## SubmitTask 流程详解

```cpp
rtError_t Device::SubmitTask(TaskInfo *taskInfo, TaskGenCallback callback)
{
    rtCommand_t command = {};
    
    // 【步骤1】TaskInfo → Command
    ToCommandFunc toCommandFunc = toCommandFuncMap_[taskInfo->type];
    if (toCommandFunc != nullptr) {
        toCommandFunc(taskInfo, &command);  // 将 TaskInfo 转换为 Command
    }
    
    // 【步骤2】Command → SQE
    rtStarsSqe_t sqe = {};
    ToSqeFunc toSqeFunc = toSqeFuncMap_[taskInfo->type];
    if (toSqeFunc != nullptr) {
        toSqeFunc(taskInfo, &sqe);  // 将 TaskInfo 转换为 SQE
    }
    
    // 【步骤3】下发 SQE
    rtError_t error = Driver_->SendTask(&sqe);
    
    // 【步骤4】回调（可选）
    if (callback != nullptr) {
        callback(taskInfo);
    }
    
    return error;
}
```

---

## 不同接口对比

| 接口 | TaskType | TaskInit | ToSqeFunc | SQE Body | 执行操作 |
|------|---------|----------|-----------|----------|---------|
| **aclrtLaunchKernel** | TS_TASK_TYPE_KERNEL_AICORE | AicTaskInit | ConstructSqeForKernelTask | funcAddr, argsAddr, blockDim | 执行 kernel 计算 |
| **rtsValueWrite** | TS_TASK_TYPE_MEM_WRITE_VALUE | MemWriteValueTaskInit | ConstructSqeForMemWriteValueTask | write_addr, write_value | `*devAddr = value` |
| **rtsValueWait** | TS_TASK_TYPE_MEM_WAIT_VALUE | MemWaitValueTaskInit | ConstructSqeForMemWaitValueTask | wait_addr, wait_value, flag | `wait *devAddr == value` |
| **rtMemcpyAsync** | TS_TASK_TYPE_MEMCPY | MemcpyTaskInit | ConstructSqeForMemcpyTask | dst_addr, src_addr, size | `memcpy(dst, src, size)` |
| **rtEventRecord** | TS_TASK_TYPE_EVENT_RECORD | EventRecordTaskInit | ConstructSqeForEventRecordTask | event_id, event_flag | `record event` |
| **rtEventWait** | TS_TASK_TYPE_STREAM_WAIT_EVENT | EventWaitTaskInit | ConstructSqeForEventWaitTask | event_id, event_flag | `wait event` |
| **rtLabelSet** | TS_TASK_TYPE_LABEL_SET | LabelSetTaskInit | ConstructSqeForLabelSetTask | label_id, label_addr | `set label` |
| **rtLabelGoto** | TS_TASK_TYPE_LABEL_GOTO | LabelGotoTaskInit | ConstructSqeForLabelGotoTask | label_id | `goto label` |

**共通模式**：
1. ✓ **相同的流程框架**：AllocTask → TaskInit → SubmitTask → ToSqe → SendTask
2. ✓ **不同的参数设置**：根据 taskType 设置不同的 TaskInfo 和 SQE Body
3. ✓ **相同的执行机制**：SQE 写入 SQ，Hardware 执行

---

## Capture Model 特殊处理

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                          Capture 模式特殊流程                               │
└─────────────────────────────────────────────────────────────────────────────┘

用户调用 API (capture stream)
    │
    ↓
AllocTask(taskType)
    │
    ├─ 检查：GetCaptureStatus() != RT_STREAM_CAPTURE_STATUS_NONE
    │   │
    │   ↓ YES（stream在capture状态）
    │   │
    │   AllocCaptureTask(taskType, sqeNum, &captureTask)
    │       │
    │       ├─ 从 CaptureModel 分配 task slot
    │       ├─ Task 录制到 CaptureModel 的 taskList
    │       ├─ 不立即下发到 SQ
    │       ├─ 返回 captureTask
    │       │
    │       ↓
    │   TaskInit(captureTask, ...)  ← 初始化 task 信息
    │       │
    │       ↓
    │   返回 captureTask（不提交到 SQ）
    │       │
    │       ↓
    │   【录制阶段完成】task 保存在 CaptureModel.taskList
    │
    ↓ NO（stream不在capture状态）
    │
    ├─ 正常分配 task（使用 taskFactory->Alloc）
    │
    ↓
正常流程：提交 task → 构造 SQE → 下发到 SQ → Hardware 执行
```

**关键区别**：

| 模式 | Task 分配位置 | Task 执行时机 | SQE 下发时机 |
|------|-------------|-------------|------------|
| **普通模式** | 立即分配 | 立即执行 | 立即下发到 SQ |
| **Capture 模式** | CaptureModel.taskList | 后续 rtModelExecute 时 | 执行时批量下发到 exeStream.SQ |

---

## Capture Model Execute 流程

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                          Capture Model Execute 流程                         │
└─────────────────────────────────────────────────────────────────────────────┘

用户调用：rtModelExecute(captureModel, exeStream, timeout)
    │
    ↓
CaptureModel::Execute(exeStream, timeout)
    │
    ├─ 遍历 taskList（录制的所有 task）
    │   │
    │   ├─ 对每个 task：
    │   │   ├─ ToSqe(taskInfo, &sqe)  ← 构造 SQE
    │   │   ├─ Driver->SendTask(sqe)  ← 下发到 exeStream 的 SQ
    │   │   ├─ 批量提交所有 task
    │   │
    │   ↓
    ├─ exeStream 的 SQ 包含所有录制的 task
    │
    ↓
Hardware Scheduler 执行 exeStream 的所有 task
```

---

## 核心设计模式：生产者-消费者模式

```
┌─────────────────────────────────────────────────────────────────────────┐
│  Host（生产者）                                                          │
│  ├─ 生产 SQE（任务描述）                                                 │
│  ├─ 写入 SQ（生产队列）                                                  │
│  ├─ 更新 SQ Tail Pointer                                                │
│  ├─ 通知 Device 有新任务                                                 │
└─────────────────────────────────────────────────────────────────────────┘
                              │
                              │ SQ（环形缓冲区）
                              │
┌─────────────────────────────────────────────────────────────────────────┐
│  Device（消费者）                                                        │
│  ├─ 读取 SQ（消费队列）                                                  │
│  ├─ 更新 SQ Head Pointer                                                │
│  ├─ 执行 SQE 描述的任务                                                  │
│  ├─ 写入 CQ（完成通知）                                                  │
│  ├─ 更新 CQ Tail Pointer                                                │
└─────────────────────────────────────────────────────────────────────────┘
                              │
                              │ CQ（完成队列）
                              │
┌─────────────────────────────────────────────────────────────────────────┐
│  Host（消费者）                                                          │
│  ├─ 读取 CQ（检查完成状态）                                              │
│  ├─ 更新 CQ Head Pointer                                                │
│  ├─ 知道任务是否完成                                                     │
└─────────────────────────────────────────────────────────────────────────┘
```

---

## 关键设计要点

### 1. 异步执行 ✓

| 特点 | 说明 |
|------|------|
| Host 提交后立即返回 | 不等待执行完成 |
| Device 独立执行 | Hardware Scheduler 独立运行 |
| Stream 管理顺序 | SQ 中的 task 按顺序执行 |
| CQ 提供同步机制 | Host 可检查 task 完成状态 |

---

### 2. 环形缓冲区 ✓

```
┌─────────────────────────────────────────────────────────────────────────┐
│  SQ 环形缓冲区工作原理                                                  │
│                                                                         │
│  初始状态：Head=0, Tail=0                                              │
│  ┌───┬───┬───┬───┬───┬───┬───┬───┬───┬───┐                          │
│  │ 0 │ 1 │ 2 │ 3 │ 4 │ 5 │ 6 │ 7 │ 8 │ 9 │                          │
│  └───┴───┴───┴───┴───┴───┴───┴───┴───┴───┘                          │
│    ↑                                                                 │
│  Head/Tail                                                           │
│                                                                         │
│  提交3个task后：Tail=3                                                 │
│  ┌───┬───┬───┬───┬───┬───┬───┬───┬───┬───┐                          │
│  │T0│T1│T2│ 3 │ 4 │ 5 │ 6 │ 7 │ 8 │ 9 │                          │
│  └───┴───┴───┴───┴───┴───┴───┴───┴───┴───┘                          │
│    ↑       ↑                                                         │
│  Head    Tail                                                        │
│                                                                         │
│  执行2个task后：Head=2                                                 │
│  ┌───┬───┬───┬───┬───┬───┬───┬───┬───┬───┐                          │
│  │  │  │T2│ 3 │ 4 │ 5 │ 6 │ 7 │ 8 │ 9 │                          │
│  └───┴───┴───┴───┴───┴───┴───┴───┴───┴───┘                          │
│            ↑   ↑                                                     │
│          Head  Tail                                                  │
│                                                                         │
│  提交更多task后：Tail循环使用                                           │
│  ┌───┬───┬───┬───┬───┬───┬───┬───┬───┬───┐                          │
│  │T8│T9│T2│T3│T4│T5│T6│T7│T8│T9 │                          │
│  └───┴───┴───┴───┴───┴───┴───┴───┴───┴───┘                          │
│        ↑             ↑                                               │
│      Head           Tail（回到开头）                                  │
└─────────────────────────────────────────────────────────────────────────┘
```

**优势**：
- ✓ 高效利用内存（不需要动态分配）
- ✓ 提前分配固定大小队列
- ✓ Head/Tail 指针循环使用

---

### 3. 分层抽象 ✓

```
┌─────────────────────────────────────────────────────────────────────────┐
│  分层架构                                                                │
│                                                                         │
│  API层（aclrtXXX / rtXXX）                                              │
│    ├─ 用户接口                                                          │
│    ├─ 参数类型转换                                                      │
│    ├─ 错误码转换                                                        │
│    ↓                                                                    │
│  ApiImpl层                                                              │
│    ├─ 参数校验                                                          │
│    ├─ Context管理                                                       │
│    ├─ Stream管理                                                        │
│    ↓                                                                    │
│  Context层                                                              │
│    ├─ Task分配                                                          │
│    ├─ Task初始化                                                        │
│    ├─ SubmitTask                                                        │
│    ↓                                                                    │
│  Device层                                                               │
│    ├─ ToCommand                                                         │
│    ├─ ToSqe                                                             │
│    ├─ SendTask                                                          │
│    ↓                                                                    │
│  Driver层                                                               │
│    ├─ 硬件接口封装                                                      │
│    ├─ 写入SQ                                                            │
│    ├─ 通知Hardware                                                      │
│    ↓                                                                    │
│  Hardware层                                                             │
│    ├─ Scheduler                                                         │
│    ├─ 执行SQE                                                           │
│    ├─ 写入CQ                                                            │
└─────────────────────────────────────────────────────────────────────────┘
```

---

### 4. TaskInfo → SQE 转换表 ✓

```cpp
// task_manager.cc:1042
std::unordered_map<tsTaskType_t, ToSqeFunc> toSqeFuncMap_;

// 注册转换函数：
toSqeFunc[TS_TASK_TYPE_KERNEL_AICORE] = &ConstructSqeForKernelTask;
toSqeFunc[TS_TASK_TYPE_KERNEL_AIVEC] = &ConstructSqeForKernelTask;
toSqeFunc[TS_TASK_TYPE_MEM_WRITE_VALUE] = &ConstructSqeForMemWriteValueTask;
toSqeFunc[TS_TASK_TYPE_MEM_WAIT_VALUE] = &ConstructSqeForMemWaitValueTask;
toSqeFunc[TS_TASK_TYPE_MEMCPY] = &ConstructSqeForMemcpyTask;
toSqeFunc[TS_TASK_TYPE_EVENT_RECORD] = &ConstructSqeForEventRecordTask;
toSqeFunc[TS_TASK_TYPE_STREAM_WAIT_EVENT] = &ConstructSqeForEventWaitTask;
toSqeFunc[TS_TASK_TYPE_EVENT_RESET] = &ConstructSqeForEventResetTask;
toSqeFunc[TS_TASK_TYPE_LABEL_SET] = &ConstructSqeForLabelSetTask;
toSqeFunc[TS_TASK_TYPE_LABEL_GOTO] = &ConstructSqeForLabelGotoTask;
```

**优势**：
- ✓ 使用表驱动方式
- ✓ 根据 taskType 自动选择转换函数
- ✓ 易于扩展新的 task 类型

---

## 数据流向总结

```
┌─────────────────────────────────────────────────────────────────────────┐
│  数据流向                                                                │
│                                                                         │
│  Host内存                Device内存                                     │
│  ├─ TaskInfo            ├─ SQE                                         │
│  │  ├─ stream           │  ├─ header                                    │
│  │  ├─ id               │  ├─ body                                      │
│  │  ├─ type             │                                               │
│  │  ├─ u.xxx            │                                               │
│  │                      │                                               │
│  ↓ TaskInfo             ↓ SQE                                           │
│  ────────────────────────────────────────────────                      │
│                    SubmitTask                                           │
│                    ├─ ToCommand                                         │
│                    ├─ ToSqe                                             │
│                    ├─ SendTask                                          │
│  ────────────────────────────────────────────────                      │
│                    SQ (环形缓冲区)                                       │
│                    ├─ SQE[0]                                            │
│                    ├─ SQE[1]                                            │
│                    ├─ SQE[2]                                            │
│                    ├─ ...                                               │
│  ────────────────────────────────────────────────                      │
│                    Hardware Scheduler                                   │
│                    ├─ 读取SQE                                           │
│                    ├─ 执行task                                          │
│                    ├─ 写入CQ                                            │
│  ────────────────────────────────────────────────                      │
│                    CQ (环形缓冲区)                                       │
│                    ├─ CQE[0]                                            │
│                    ├─ CQE[1]                                            │
│                    ├─ ...                                               │
│  ────────────────────────────────────────────────                      │
│  Host内存                Device内存                                     │
│  ├─ 检查CQ              ├─ 执行完成                                     │
│  ├─ 同步等待            ├─ 生成CQE                                      │
└─────────────────────────────────────────────────────────────────────────┘
```

---

## 总结

### Runtime 接口的共通流程

**7步执行框架**：

1. ✓ **参数校验**：Context、Stream、参数有效性
2. ✓ **分配 TaskInfo**：在 Stream 上分配 task slot
3. ✓ **初始化 TaskInfo**：设置 task 特定参数
4. ✓ **提交 Task**：调用 SubmitTask
5. ✓ **构造 SQE**：将 TaskInfo 转换为 SQE
6. ✓ **下发 SQE**：写入 SQ，通知 Hardware
7. ✓ **Hardware 执行**：Scheduler 读取执行

---

### 核心概念

| 概念 | 定义 | 作用 |
|------|------|------|
| **Stream** | 任务队列管理器 | 管理 task 执行顺序，提供 SQ/CQ |
| **TaskInfo** | Host 侧任务描述 | 包含 task 所有信息 |
| **SQE** | Device 侧任务描述 | Hardware 可识别的格式 |
| **SQ** | 硬件任务队列 | 存储待执行的 SQE（环形缓冲区） |
| **CQ** | 硬件完成队列 | 存储已完成的 CQE（环形缓冲区） |

---

### 设计模式

| 模式 | 应用 |
|------|------|
| **生产者-消费者** | Host 生产 SQE，Device 消费 SQE |
| **环形缓冲区** | SQ/CQ 使用固定大小循环队列 |
| **异步执行** | Host 提交后立即返回，Device 独立执行 |
| **分层抽象** | API → ApiImpl → Context → Device → Driver → Hardware |

---

### 关键文件

| 文件 | 功能 |
|------|------|
| `src/runtime/api/api_c*.cc` | API 入口 |
| `src/runtime/core/src/api_impl/api_impl.cc` | ApiImpl 实现 |
| `src/runtime/core/src/context/context.cc` | Context 实现 |
| `src/runtime/core/src/stream/stream.cc` | AllocTask 实现 |
| `src/runtime/core/src/task/task_info/*.cc` | TaskInit 实现 |
| `src/runtime/core/src/task/v200_base/*.cc` | ToSqe 实现 |
| `src/runtime/core/src/task/task_info/task_manager.cc` | 转换函数表 |
| `src/runtime/core/inc/task/task_info_struct.hpp` | TaskInfo 结构体定义 |

---

**结论**：所有 Runtime 接口都遵循**在 Stream 上下发任务，构造 SQE，传递到 Device 侧执行**的统一框架。不同的接口只是在 TaskInit 和 SQE Body 设置不同的参数。这个设计模式保证了接口的一致性、可扩展性和高效性。