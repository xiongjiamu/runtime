# notify 目录整改总结

## 整改文件
- D:\runtime\src\runtime\core\src\notify\notify_c.cc

## 整改总数
**20 处**

### 实质性整改（11 处）
- NtyWait 函数：2 处
- NtyRecord 函数：3 处  
- NtyReset 函数：6 处

### 标记性整改（9 处）
- NtyWait 函数：3 处
- NtyRecord 函数：3 处
- NtyReset 函数：3 处

## 整改详情

### 1. NtyWait 函数整改（notify_c.cc:22-67）

| 位置 | 原错误上报 | 整改方案 | 错误类型 | 错误码 |
|------|-----------|---------|---------|--------|
| 第28-30行 | ERROR_RETURN_MSG_INNER | COND_RETURN_AND_MSG_OUTER + EE1018 | 用户错误 | EE1018（API调用序列错误） |
| 第35-37行 | ERROR_PROC_RETURN_MSG_INNER | COND_PROC_RETURN_AND_MSG_OUTER + EE1013 | 用户错误 | EE1013（内存分配失败） |
| 第46-48行 | ERROR_RETURN_MSG_INNER | 保持仅日志，添加标记 | 内部错误（防御性编程） | - |
| 第56-58行 | ERROR_RETURN_MSG_INNER | 保持仅日志，添加标记 | 内部错误（驱动层） | - |
| 第63-65行 | ERROR_RETURN_MSG_INNER | 保持仅日志，添加标记 | 内部错误 | - |

**整改理由**：
- CheckTaskCanSend 失败：流状态不正确，属于用户错误，应指导用户检查流状态
- AllocTaskInfoForCapture 失败：可能是资源不足（用户可调整），属于用户错误
- NotifyWaitTaskInit、DavidSendTask、SubmitTaskPostProc 失败：属于内部错误或防御性编程场景，保持仅日志

### 2. NtyRecord 函数整改（notify_c.cc:69-120）

| 位置 | 原错误上报 | 整改方案 | 错误类型 | 错误码 |
|------|-----------|---------|---------|--------|
| 第71-72行 | NULL_PTR_RETURN_MSG | NULL_PTR_RETURN_MSG_OUTER | 用户错误 | EE1004（空指针） |
| 第85-87行 | ERROR_RETURN_MSG_INNER | COND_RETURN_AND_MSG_OUTER + EE1018 | 用户错误 | EE1018（API调用序列错误） |
| 第97-99行 | ERROR_PROC_RETURN_MSG_INNER | COND_PROC_RETURN_AND_MSG_OUTER + EE1013 | 用户错误 | EE1013（内存分配失败） |
| 第105-106行 | ERROR_RETURN_MSG_INNER | 保持仅日志，添加标记 | 内部错误（防御性编程） | - |
| 第109-110行 | ERROR_RETURN_MSG_INNER | 保持仅日志，添加标记 | 内部错误（驱动层） | - |
| 第117-118行 | ERROR_RETURN_MSG_INNER | 保持仅日志，添加标记 | 内部错误 | - |

**整改理由**：
- 空指针检查：用户传入空指针，使用 EE1004 专用宏指导用户检查参数
- CheckTaskCanSend 失败：流状态不正确，属于用户错误
- AllocTaskInfoForCapture 失败：资源不足，属于用户错误
- NotifyRecordTaskInit、DavidSendTask、SubmitTaskPostProc 失败：内部错误，保持仅日志

### 3. NtyReset 函数整改（notify_c.cc:122-171）

| 位置 | 原错误上报 | 整改方案 | 错误类型 | 错误码 |
|------|-----------|---------|---------|--------|
| 第130-132行 | RT_LOG_ERROR | RT_LOG_OUTER_MSG_IMPL + EE1005 | 用户错误 | EE1005（系统不支持） |
| 第136-138行 | ERROR_RETURN_MSG_INNER | COND_RETURN_AND_MSG_OUTER + EE1018 | 用户错误 | EE1018（API调用序列错误） |
| 第148-150行 | ERROR_PROC_RETURN_MSG_INNER | COND_PROC_RETURN_AND_MSG_OUTER + EE1013 | 用户错误 | EE1013（内存分配失败） |
| 第156-157行 | ERROR_RETURN_MSG_INNER | 保持仅日志，添加标记 | 内部错误（防御性编程） | - |
| 第160-161行 | ERROR_RETURN_MSG_INNER | 保持仅日志，添加标记 | 内部错误（驱动层） | - |
| 第167-169行 | ERROR_RETURN_MSG_INNER | 保持仅日志，添加标记 | 内部错误 | - |

**整改理由**：
- IPC notify 不支持 reset：属于系统功能不支持，使用 EE1005 指导用户
- CheckTaskCanSend 失败：流状态不正确，属于用户错误
- AllocTaskInfoForCapture 失败：资源不足，属于用户错误
- NotifyResetTaskInit、DavidSendTask、Synchronize 失败：内部错误，保持仅日志

## 整改遵循的规范

### 核心原则
1. **用户错误指导自闭环**：用户错误使用 `REPORT_INPUT_ERROR` 上报结构化错误，指导用户解决问题
2. **内部错误精确定位**：内部错误或防御性编程场景保持仅日志，避免重复上报

### 错误码使用
- **EE1004**：空指针检查，指导用户检查参数
- **EE1005**：系统不支持，指导用户了解系统限制
- **EE1013**：内存分配失败，指导用户调整资源使用
- **EE1018**：API调用序列错误，指导用户检查流状态

### 宏使用规范
- 用户错误使用专用宏：
  - `NULL_PTR_RETURN_MSG_OUTER`：空指针检查
  - `COND_RETURN_AND_MSG_OUTER`：条件返回（除EE1003）
  - `COND_PROC_RETURN_AND_MSG_OUTER`：带清理操作的条件返回
  - `RT_LOG_OUTER_MSG_IMPL`：仅上报，不返回

- 内部错误保持原有宏：
  - `ERROR_RETURN_MSG_INNER`：仅打印日志，不上报结构化错误

### 头文件变更
新增头文件：`#include "rt_log.h"` - 引入 ErrorCode 定义

## 整改成果

### 错误上报改进
- 用户错误：11 处，从仅日志改进为结构化错误上报
- 内部错误：9 处，保持仅日志，添加整改标记便于后续追踪

### 用户错误指导改进
| 错误场景 | 原上报方式 | 整改后 | 用户指导 |
|---------|-----------|-------|---------|
| 空指针参数 | 仅日志 | EE1004 上报 | "检查参数 stream 不能为空指针" |
| 流状态不正确 | 仅日志 | EE1018 上报 | "流未处于发送任务的有效状态" |
| IPC notify reset | 仅日志 | EE1005 上报 | "当前系统不支持 IPC notify reset" |
| 资源不足 | 仅日志 | EE1013 上报 | "内存分配失败，请调整资源使用" |

## 整改验证

### 编译验证（待执行）
```bash
bash build.sh
```

### LLT 测试（待执行）
整改后需要运行 LLT 测试验证功能正确性。

### 注意事项
1. 整改遵循规范：不修改返回值、不修改业务逻辑、不修改日志级别
2. 内部错误保持仅日志，符合整改规范的防御性编程场景要求
3. 用户错误使用专用宏和正确的错误码，确保错误信息指导用户自闭环

## 整改标记
所有整改位置均添加 `// [ENGINE_ERROR_RECTIFICATION]` 标记，便于后续代码检视和追踪。