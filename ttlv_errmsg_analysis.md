# TTLV ErrMsg 上报流程分析

## 1. 核心机制

该模块负责**解码设备端上报的错误消息**，而非本地错误上报。设备端通过 TTLV（Tag-Type-Length-Value）格式上报错误信息，Runtime 端解码后根据错误码类型进行不同处理。

**关键特点**：
- 设备端（TS/HWTS/AICPU）上报错误 → Runtime端解码 → 分类处理
- TTLV格式：Tag(2B) + Type(2B) + Length(2B) + Value
- 错误码通过 `TAG_TS_ERR_MSG_ERROR_CODE` 字段传输（字符串格式，如 `"EE1001"`）

---

## 2. 数据结构层次（分层架构）

```
TTLVParagraphDecoder（段落）     ← 整体错误消息容器
├── TTLVSentenceDecoder（句子）   ← 一个错误场景（如 EXCEPTION TASK）
    ├── TTLVErrMsgDecoder（错误消息） ← 具体错误信息
    │   ├── errCode_          ← 错误码（如 EE1001, EE9999）
    │   ├── errMsg_           ← 错误消息字符串
    │   ├── timeStampSec_     ← 时间戳（秒）
    │   ├── timeStampUsec_    ← 时间戳（微秒）
    │   ├── funcCode_         ← 函数代码
    │   ├── line_             ← 行号
    │   ├── retErrCode_       ← 返回错误码值
    │   └── currentTime_      ← 当前时间字符串
    └── TTLVWordDecoder（单词）    ← 基础数据单元（task_id, stream_id等）
```

**关键成员说明**：

| 字段 | 类型 | 用途 | 示例 |
|-----|------|------|------|
| `errCode_` | `std::string` | 错误码字符串，用于判断上报类型 | `"EE1001"`（用户错误）<br>`"EE9999"`（内部错误） |
| `errMsg_` | `std::string` | 错误描述信息 | `"Repeat bind model"` |
| `retErrCode_` | `uint16_t` | 设备端返回的原始错误码值 | `0x8F`（TS_ERROR_REPEAT_MODEL_STREAM） |
| `timeStampSec_` | `uint64_t` | 错误发生时间（秒） | `1627895679` |
| `timeStampUsec_` | `uint64_t` | 错误发生时间（微秒） | `135000` |

---

## 3. 解码流程

### 3.1 入口流程

**位置**：`ttlv.cc:160` `TTLV::Decode()`

```
┌─ TTLV::Decode()
│  ├─ CheckValid() 验证buffer有效性
│  ├─ 循环解析 offset_ < length_
│  │  ├─ GetTTLV() → 读取单个TTLV消息单元
│  │  │   ├─ 解析 tag(2B) + type(2B) + length(2B)
│  │  │   ├─ 读取 value 数据指针
│  │  │   └─ 区分 TTV（基础类型，length固定）vs TTLV（复合类型，length可变）
│  │  └─ ParseTTLV() → 根据tag分发处理
│  │     ├─ tag >= 0xF000 (Sentence tag) → 创建新Sentence
│  │     │   例如：TAG_TS_ERR_MSG_TASK_TRACK_MSG (0xF001)
│  │     ├─ tag == 0x03 (TAG_TS_ERR_MSG_CODE_STRUCT) → 在Sentence中添加ErrMsg
│  │     ├─ tag < 0x100 (ErrMsg属性字段) → 调用Parse函数解析属性
│  │     │   ├─ TAG_TS_ERR_MSG_FUNC_CODE (0x01) → ParseFuncCode()
│  │     │   ├─ TAG_TS_ERR_MSG_LINE_CODE (0x02) → ParseLineCode()
│  │     │   ├─ TAG_TS_ERR_MSG_TS_ERR_CODE (0x03) → ParseTsErrCode()
│  │     │   ├─ TAG_TS_ERR_MSG_TIMESTAMP_SEC (0x04) → ParseTimestampSec()
│  │     │   ├─ TAG_TS_ERR_MSG_STRING (0x07) → ParseErrMsgString()
│  │     │   └─ TAG_TS_ERR_MSG_ERROR_CODE (0x08) → ParseErrCode()  ★关键★
│  │     └─ 其他 → 作为Sentence的Word（task_id, stream_id等）
│  └─ paragraph_.PrintOut(outStr_) → 输出解码结果
```

### 3.2 Tag映射表

| Tag值 | 常量名 | 处理函数 | 数据类型 |
|-------|--------|---------|---------|
| `0x01` | TAG_TS_ERR_MSG_FUNC_CODE | ParseFuncCode | 字符串 |
| `0x02` | TAG_TS_ERR_MSG_LINE_CODE | ParseLineCode | uint16 |
| `0x03` | TAG_TS_ERR_MSG_CODE_STRUCT | 创建ErrMsg对象 | - |
| `0x04` | TAG_TS_ERR_MSG_TIMESTAMP_SEC | ParseTimestampSec | uint64 |
| `0x05` | TAG_TS_ERR_MSG_TIMESTAMP_USEC | ParseTimestampUsec | uint64 |
| `0x06` | TAG_TS_ERR_MSG_CURRENT_TIME | ParseCurrentTimeString | 字符串 |
| `0x07` | TAG_TS_ERR_MSG_STRING | ParseErrMsgString | 字符串 |
| `0x08` | TAG_TS_ERR_MSG_ERROR_CODE | ParseErrCode | 字符串 ★ |
| `0xF001` | TAG_TS_ERR_MSG_TASK_TRACK_MSG | 创建Sentence | - |
| `0xF002` | TAG_TS_ERR_MSG_STREAM_DESC_MSG | 创建Sentence | - |

---

## 4. 上报流程（核心逻辑）

### 4.1 消息接收流程

**位置**：`device_msg_handler.cc:109-171`

```
设备端上报错误 → 设备内存(devMemAddr_)
    ↓
DeviceMsgHandler::HandleMsg()
    ├─ 拷贝设备内存到Host：MemCopySync(devMemAddr_ → hostBuf)
    ├─ 解析控制信息：rtGetDevMsgCtrlInfo_t (magic, pid, bufferLen)
    └─ 提取消息buffer：msgBuff = hostBuf + sizeof(ctrlInfo)
    ↓
HandleMsgInHostBuf(msgBuff, msgBuffSize)
    ├─ 创建TTLV对象：TTLV ttlvData(msgBuff, msgBuffSize)
    ├─ 解码TTLV：ttlvData.Decode()
    ├─ 构造输出字符串：reportMsg = "DEVICE[0] PID[123]:" + ttlvData.GetDecodeStr()
    ├─ 打印日志（分批，900字节/批）
    └─ 通知上层：MsgNotify(reportMsg.c_str(), len)
```

### 4.2 错误分类与上报逻辑

**位置**：`ttlv_paragraph_decoder.cc:27-64` `TTLVParagraphDecoder::PrintOut()`

```cpp
void TTLVParagraphDecoder::PrintOut(std::string &outStr) {
    // 1. 收集所有非RT_INNER_ERROR的错误消息（用户错误）
    std::vector<TTLVErrMsgDecoder> userInputErrMsg;
    for (auto &sen : decoderSentence_) {
        for (auto &errMsg : sen.GetErrMsgDecoder()) {
            if (strncmp(errMsg.GetErrCode().c_str(), "EE9999", 6) != 0) {
                userInputErrMsg.emplace_back(errMsg);  // 收集用户错误
            }
        }
    }
    
    // 2. 按时间戳排序（先发生的错误优先上报）
    std::sort(userInputErrMsg.begin(), userInputErrMsg.end(), 
              [](const TTLVErrMsgDecoder &a, const TTLVErrMsgDecoder &b) {
                  return (a.GetTimestampSec() < b.GetTimestampSec()) ||
                         (a.GetTimestampSec() == b.GetTimestampSec() && 
                          a.GetTimestampUsec() < b.GetTimestampUsec());
              });
    
    // 3. 上报错误消息（区分内部错误和用户错误）
    for (auto &msg : userInputErrMsg) {
        if (msg.GetErrCode() != "EE9999") {  // ★关键判断★
            // 用户错误 → 使用 RT_LOG_INNER_DETAIL_MSG 上报
            RT_LOG_INNER_DETAIL_MSG(msg.GetErrCode(), {"extend_info"}, {msg.GetErrMsgSting()});
        } else {
            // 内部错误 → 使用 RT_LOG_CALL_MSG（仅日志，不上报）
            RT_LOG_CALL_MSG(GetTsErrModuleType(msg.GetRetErrCode()), 
                           "extend_info: %s", msg.GetErrMsgSting().c_str());
        }
    }
    
    // 4. 打印完整错误信息（用于日志和通知）
    for (auto &sen : decoderSentence_) {
        sen.PrintOut(outStr);  // 格式化输出
    }
}
```

**上报机制对比**：

| 错误类型 | errCode | 上报方式 | 最终调用 | 用户可见性 |
|---------|---------|---------|---------|-----------|
| **用户错误** | `"EE1001"` ~ `"EE1020"` | `RT_LOG_INNER_DETAIL_MSG` | `ErrorMessageUtils::RuntimeErrorMessage()` | ✅ 上报给用户 |
| **内部错误** | `"EE9999"` | `RT_LOG_CALL_MSG` | `RT_LOG(RT_LOG_ERROR)` | ❌ 仅打印日志 |

---

## 5. 错误码分类与定义

### 5.1 Runtime端错误码常量定义

**位置**：`base_info.hpp:306-324`

```cpp
static constexpr const char_t *RT_INNER_ERROR = "EE9999";              // Runtime内部错误
static constexpr const char_t *RT_INNER_WARNING = "WE9999";            // Runtime内部警告
static constexpr const char_t *RT_INVALID_ARGUMENT_ERROR = "EE1001";   // 参数非法
static constexpr const char_t *RT_AICPU_INNER_ERROR = "E39999";        // AICPU内部错误
static constexpr const char_t *RT_DRV_INNER_ERROR = "EL9999";          // 驱动内部错误
static constexpr const char_t *RT_HCCL_INNER_ERROR = "EI9999";         // HCCL内部错误
static constexpr const char_t *RT_GE_INNER_ERROR = "EE8888";           // GE内部错误
static constexpr const char_t *RT_PROFILE_INNER_ERROR = "EK9999";      // Profiling内部错误
static constexpr const char_t *RT_TBE_INNER_ERROR = "EE1021";          // TBE内部错误
static constexpr const char_t *RT_SYSTEM_INNER_ERROR = "EE9999";       // 系统内部错误
```

### 5.2 EE系列错误码速查表

**定义位置**：`src/dfx/error_manager/error_code.json`

| 错误码 | 适用场景 | 典型用法 |
|--------|---------|---------|
| **EE1001** | 参数非法（兜底） | `The argument is invalid. Reason: %s.` |
| **EE1003** | 参数非法+期望值 | `value %s for parameter %s is invalid. Expected: %s.` |
| **EE1004** | 空指针+函数失败 | `%s failed because %s cannot be a NULL pointer.` |
| **EE1005** | 系统/设备不支持 | `The current system or device does not support %s.` |
| **EE1006** | 执行失败不支持 | `%s execution failed because %s is not supported.` |
| **EE1011** | 参数非法+Reason | `Value %s for parameter %s is invalid. Reason: %s.` |
| **EE1013** | 内存分配失败 | `Failed to allocate %s bytes host memory for Runtime.` |
| **EE1017** | 参数非法+Reason（无value） | `Parameter %s is invalid. Reason: %s.` |
| **EE1018** | API调用序列错误 | `%s failed. Reason: %s.` |
| **EE1020** | 标准函数失败 | `%s failed. Reason: Standard function %s failed. [Errno %s] %s.` |
| **EE9999** | Runtime内部错误 | 内部调试信息，不上报用户 |

**优先级**：EE1003 > EE1011 > EE1020（用于参数校验场景）

---

## 6. 输出格式示例

**位置**：`ttlv_sentence_decoder.cc:62-99`

```
EE9001: Repeat bind model, please delete repeat bind operation, maintaince model_id=1.
        Stream synchronize failed, stream_id=1
Device[0] inner error:
  EXCEPTION TASK:
    Exception info:task_id=512,task_type=aicpu_kernel,stream_id=1, task_phase:TASK_PHASE_WAIT....
    Message info[0]: Repeat bind model, maintaince model_id=1.       ← errMsg_
    Other info[0]: exception_function_code=6,line=536,return code=0x8F,timestamp=20210802160059.135.
                   ↑ funcCode_              ↑line_  ↑retErrCode_      ↑currentTime_
```

**字段映射**：

| 输出字段 | 对应成员 | 来源 |
|---------|---------|------|
| `Message info[0]` | `errMsg_` | `TAG_TS_ERR_MSG_STRING` |
| `exception_function_code` | `funcCode_` | `TAG_TS_ERR_MSG_FUNC_CODE` |
| `line` | `line_` | `TAG_TS_ERR_MSG_LINE_CODE` |
| `return code` | `retErrCode_` | `TAG_TS_ERR_MSG_TS_ERR_CODE` |
| `timestamp` | `currentTime_` | `TAG_TS_ERR_MSG_CURRENT_TIME` |

---

## 7. 核心文件映射

| 文件路径 | 功能模块 |
|---------|---------|
| `src/runtime/core/src/ttlv/ttlv.cc` | TTLV 解码主流程 |
| `src/runtime/core/src/ttlv/ttlv_err_msg_decoder.hpp` | 错误消息数据结构定义 |
| `src/runtime/core/src/ttlv/ttlv_decoder_utils.cc` | 解码工具函数（ParseXXX系列） |
| `src/runtime/core/src/ttlv/ttlv_paragraph_decoder.cc` | **段落级容器 + 上报逻辑**（PrintOut） |
| `src/runtime/core/src/ttlv/ttlv_sentence_decoder.cc` | 句子级容器 + 格式化输出 |
| `src/runtime/core/src/ttlv/ttlv_word_decoder.cc` | 单词级解码 |
| `src/runtime/core/src/device/device_msg_handler.cc` | **设备消息接收入口**（HandleMsg） |
| `src/runtime/core/inc/spec/base_info.hpp` | **错误码字符串常量定义** |
| `src/runtime/core/src/common/error_code.cc` | TS错误码到Runtime错误码映射表 |
| `src/runtime/core/inc/tsch_defines.h` | TTLV消息Tag定义（TAG_TS_ERR_MSG_XXX） |
| `src/dfx/error_manager/error_manager.h` | REPORT_INNER_ERROR宏定义 |
| `src/dfx/error_manager/error_code.json` | EE错误码配置文件 |

---

## 8. EE错误码字符串填充来源分析

### 8.1 两个层面的错误码填充机制

本仓库包含 **Runtime端（Host端）** 的错误上报机制，但 **设备端（TS/HWTS）** 的错误码构造代码不在本仓库中。需要区分两个层面：

#### 层面1：Runtime端本地错误上报（Host端）

**流程**：

```
用户代码调用：
  REPORT_INNER_ERROR("EE1001", "errmsg...", ...)
    ↓
宏展开（error_manager.h:60-61）：
  error_message::ReportInnerError(__FILE__, __FUNCTION__, __LINE__, "EE1001", fmt, ...)
    ↓
构造错误消息（error_manager.cc:111-127）：
  ReportInnerErrorMessage(file_name, func, line, error_code, format, arg_list)
    ├─ vsprintf_s(buf, format, arg_list)  // 格式化错误信息
    ├─ sprintf_s(buf + ret, "[FUNC:%s][FILE:%s][LINE:%u]", func, file, line)
    └─ ErrorManager::GetInstance().ReportInterErrMessage("EE1001", error_msg)
    ↓
存储到线程级错误容器：
  std::map<uint64_t work_stream_id, std::vector<ErrorItem>> &msg_container
    ↓ 用户调用rtGetLastError()获取
  返回错误信息给用户
```

**关键点**：
- 错误码字符串（如 `"EE1001"`）由**代码调用者直接传入**
- 在`REPORT_INNER_ERROR`宏的第一个参数中硬编码
- 例如：`REPORT_INNER_ERROR("EE1003", "param %s invalid...", param_name)`
- **这是Host端本地错误上报，不涉及设备端TTLV**

#### 层面2：设备端错误上报（Device端）

**流程**：

```
设备端（TS/HWTS/AICPU）上报错误：
  构造TTLV消息结构：
    ├─ TAG_TS_ERR_MSG_CODE_STRUCT (0x03): 创建ErrMsg对象
    ├─ TAG_TS_ERR_MSG_ERROR_CODE (0x08): 填充错误码字符串 ★ 如 "EE1001" ★
    ├─ TAG_TS_ERR_MSG_STRING (0x07): 填充错误描述
    ├─ TAG_TS_ERR_MSG_FUNC_CODE (0x01): 填充函数名
    ├─ TAG_TS_ERR_MSG_LINE_CODE (0x02): 填充行号
    └─ 其他字段...
    ↓ 设备端如何填充"EE1001"？ ★核心问题★
通过设备内存传输到Host：
  设备端 → devMemAddr_（设备内存） → MemCopySync → hostBuf
    ↓
Runtime接收并解析：
  DeviceMsgHandler::HandleMsg()
    ├─ 拷贝设备内存到Host
    └─ 提取TTLV消息buffer
    ↓
创建TTLV对象解码：
  TTLV ttlvData(msgBuff, msgBuffSize);
  ttlvData.Decode()
    ↓
解析TAG_TS_ERR_MSG_ERROR_CODE（ttlv_decoder_utils.cc:252-256）：
  ParseErrCode(errMsg, ttlvTag)
    ├─ ttlvTag.DecoderString()  // 从buffer中解码字符串
    └─ errMsg.SetErrCode(ttlvTag.GetOutputStr())  ← 得到 "EE1001" 字符串
    ↓
错误分类与上报（ttlv_paragraph_decoder.cc:53-58）：
  if (errMsg.GetErrCode() != "EE9999") {
      RT_LOG_INNER_DETAIL_MSG(errCode, {"extend_info"}, {errMsg});  // 上报用户错误
  } else {
      RT_LOG_CALL_MSG(moduleType, "extend_info: %s", errMsg);  // 仅日志
  }
```

### 8.2 设备端错误码来源推测

**问题**：设备端的 `"EE1001"` 字符串从何而来？

**推测来源**（设备端代码不在本仓库中）：

#### 可能来源1：设备端本地错误上报

```cpp
// 设备端（TS/HWTS firmware）可能有类似机制：
#define TS_REPORT_INNER_ERROR(error_code, fmt, ...) \
    TsReportInnerError(__FILE__, __FUNCTION__, __LINE__, error_code, fmt, ...)

// 设备端构造TTLV消息时使用：
TsReportInnerError("EE1001", "Task execution failed...");
    ↓
构造TTLV消息：
  SetTag(TAG_TS_ERR_MSG_ERROR_CODE);
  SetValue("EE1001");  // 硬编码错误码字符串
```

#### 可能来源2：Runtime传递给设备端

```cpp
// Runtime端上报错误时，可能通过通信机制传递错误码：
REPORT_INNER_ERROR("EE1001", "errmsg...");
    ↓
通过task metadata、args或mailbox传递错误码给设备端
    ↓
设备端接收到错误码字符串，构造TTLV消息时使用：
  strcpy(ttlv_msg.error_code, received_error_code);  // "EE1001"
```

#### 可能来源3：设备端预定义错误码映射表

```cpp
// 设备端维护错误码映射表（类似task_scheduler_error.h）：
static const TsErrCodeMap g_tsErrCodeMap[] = {
    {TS_ERROR_REPEAT_MODEL_STREAM, "EE1001", "repeat model stream"},
    {TS_ERROR_AICORE_EXCEPTION, "EE1002", "aicore exception"},
    // ...
};

// 设备端根据TS_ERROR查询EE错误码：
const char *error_code_str = GetErrCodeByTsError(TS_ERROR_REPEAT_MODEL_STREAM);
    ↓
填充到TTLV消息：
  SetValue(TAG_TS_ERR_MSG_ERROR_CODE, error_code_str);  // "EE1001"
```

### 8.3 关键证据文件

| 文件位置 | 作用 |
|---------|------|
| `src/runtime/core/src/common/error_code.cc:17-368` | **TS错误码到Runtime错误码映射表**（g_tsErrCodeMap） |
| `src/runtime/core/src/ttlv/ttlv_decoder_utils.cc:252-256` | **从TTLV buffer中解码errCode字段** |
| `src/runtime/core/src/device/device_msg_handler.cc:139-171` | **接收设备端TTLV消息** |
| `src/runtime/core/inc/spec/base_info.hpp:306-324` | **错误码字符串常量定义** |
| `src/dfx/error_manager/error_manager.cc:111-127` | **Host端错误上报实现** |

**关键代码片段**（TTLV解码错误码）：

```cpp
// ttlv_decoder_utils.cc:252-256
rtError_t TTLVDecoderUtils::ParseErrCode(TTLVErrMsgDecoder &errMsg, TTLVWordDecoder &ttlvTag)
{
    ERROR_RETURN(ttlvTag.DecoderString(), "ParseErrCode failed, tag=%hu, type=%hu, len=%hu.",
                 ttlvTag.GetTag(), ttlvTag.GetType(), ttlvTag.GetMsgLen());
    errMsg.SetErrCode(ttlvTag.GetOutputStr());  // ★从buffer中解码字符串，如"EE1001"★
    return RT_ERROR_NONE;
}
```

**关键代码片段**（TS错误码映射）：

```cpp
// error_code.cc:238
{TS_ERROR_REPEAT_MODEL_STREAM, RT_ERROR_TSFW_REPEAT_MODEL_STREAM, ERR_MODULE_RTS, "repeat model stream"}
// ↑ TS错误码(0x8F) → Runtime错误码 → 模块类型 → 描述字符串
// 注意：这里只映射TS数值错误码，不涉及EE字符串错误码
```

---

## 9. 验证建议

### 9.1 确认设备端错误码来源的验证方法

如需确认设备端错误码字符串的真正来源，建议：

1. **搜索设备端代码仓库**（TS/HWTS firmware）：
   - 搜索关键词：`REPORT_INNER_ERROR`、`TsReportInnerError`、`TAG_TS_ERR_MSG_ERROR_CODE`
   - 查找设备端TTLV消息构造代码

2. **查看设备端TTLV消息构造逻辑**：
   - 查找`TAG_TS_ERR_MSG_ERROR_CODE`字段的赋值代码
   - 确认是硬编码字符串还是动态查询映射表

3. **检查Runtime与设备端的通信协议**：
   - 查看错误码传递机制（args、task metadata、mailbox）
   - 确认是否从Host端传递到Device端

4. **对比设备端上报日志**：
   - 打印设备端上报的原始TTLV buffer
   - 验证`TAG_TS_ERR_MSG_ERROR_CODE`字段的值

### 9.2 本仓库中的相关调试点

**位置1**：`device_msg_handler.cc:134-135` - 查看原始buffer
```cpp
const char_t * const msgBuff = hostBuf.get() + sizeof(rtGetDevMsgCtrlInfo_t);
const uint32_t msgBuffSize = ctrlInfo->bufferLen - sizeof(rtGetDevMsgCtrlInfo_t);
// 可在此处打印msgBuff的原始内容，查看TAG_TS_ERR_MSG_ERROR_CODE字段值
```

**位置2**：`ttlv_decoder_utils.cc:256` - 查看解码后的错误码
```cpp
errMsg.SetErrCode(ttlvTag.GetOutputStr());
// 可在此处打印ttlVTag.GetOutputStr()，确认解码出的错误码字符串
```

**位置3**：`ttlv_paragraph_decoder.cc:53` - 查看错误分类
```cpp
if (msg.GetErrCode() != "EE9999") {
    // 打印msg.GetErrCode()和msg.GetErrMsgSting()
}
```

---

## 10. 总结

### 10.1 关键机制总结

1. **错误码传输机制**：
   - 设备端通过TTLV格式的`TAG_TS_ERR_MSG_ERROR_CODE`字段传输错误码字符串
   - Runtime端通过TTLV解码获取错误码字符串

2. **错误分类机制**：
   - `errCode != "EE9999"` → 用户错误，使用`RT_LOG_INNER_DETAIL_MSG`上报
   - `errCode == "EE9999"` → 内部错误，使用`RT_LOG_CALL_MSG`仅打印日志

3. **错误码来源**：
   - **Runtime端**：代码硬编码传入（如`REPORT_INNER_ERROR("EE1001", ...)`）
   - **设备端**：推测为设备端本地上报或预定义映射表（需设备端代码验证）

### 10.2 整改建议

如需整改错误信息：

1. **Runtime端错误上报**：
   - 修改`REPORT_INNER_ERROR`宏的调用参数
   - 遵循EE系列错误码规范（参考`error_code.json`）

2. **设备端错误上报**：
   - 需在设备端代码仓库中修改TTLV消息构造逻辑
   - 修改`TAG_TS_ERR_MSG_ERROR_CODE`字段的填充内容

3. **错误信息格式**：
   - 遵循Runtime错误信息整改规范（参考`runtime-errmsg-rectification`技能）
   - 使用完整动词、句号结尾、避免感叹号

---

## 附录：相关错误码定义文件

### A.1 TS错误码枚举定义

**文件**：`src/aicpu_sched/extern_include/task_scheduler_error.h`

```cpp
typedef enum tag_ts_error {
    TS_SUCCESS = 0x0,                     // 成功
    TS_ERROR_UNKNOWN = 0x1,               // 未知错误
    TS_ERROR_REPEAT_MODEL_STREAM = 0x8F,  // 重复绑定模型流
    TS_ERROR_AICORE_EXCEPTION = 0x26,     // AI Core异常
    // ... 其他TS错误码
} ts_error_t;
```

### A.2 Runtime错误码定义

**文件**：`src/runtime/core/inc/common/internal_error_define.hpp`

```cpp
constexpr int32_t RT_ERROR_TSFW_REPEAT_MODEL_STREAM = 0x0715004E;
constexpr int32_t RT_ERROR_TSFW_AICORE_EXCEPTION = 0x07150026;
// Runtime内部错误码（数值）
```

### A.3 错误码映射关系

```
TS_ERROR (设备端) → Runtime Error (Host端) → EE Error Code (字符串)
TS_ERROR_REPEAT_MODEL_STREAM (0x8F) → RT_ERROR_TSFW_REPEAT_MODEL_STREAM → "EE1001"?
```

**注意**：目前只找到TS数值错误码到Runtime数值错误码的映射，未找到到EE字符串错误码的直接映射关系。