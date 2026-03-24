# [Security] atrace 追踪服务及 ACL TDT 通道存在三处堆越界读缺陷（CWE-125）

## 问题描述

在 atrace 追踪服务的 socket 消息处理、ktrace 数据处理，以及 ACL TDT 通道反序列化路径中，发现三处 **CWE-125 越界读（Out-of-bounds Read）** 缺陷。缺陷根因均为接收到的数据包或张量描述中携带的长度字段未与实际可用缓冲区长度正确比较，导致后续 `memcpy`/`memcpy_s` 读取超出合法边界的内存。已通过 AddressSanitizer 验证可复现崩溃。

---

## 缺陷详情

### 缺陷一：`TraceServerDataProcess` 中 socket 消息 `dataLength` 校验错误

**文件**：`src/dfx/trace/atrace/trace_server/utrace_server/trace_server_socket.c`，约第 160 行

接收到 Unix socket 数据包后，函数将 `traceMsg->dataLength`（payload 字节数）与 `len`（整个包的总长度，含 `UtraceMsg` header）直接比较：

```c
ADIAG_CHK_EXPR_ACTION((traceMsg->dataLength == 0) || (traceMsg->dataLength > len), return, ...);
memcpy_s(eventMsg->buf, traceMsg->dataLength, traceMsg + 1U, traceMsg->dataLength);
```

`len` 中包含 `sizeof(UtraceMsg)`（88 字节）的 header 开销，实际可读的 payload 为 `len - sizeof(UtraceMsg)` 字节。当发送方构造一个仅含 header、不含 payload 的包（`len = sizeof(UtraceMsg)`），并将 `dataLength` 设为 `len - 1 = 87` 时：

- 旧校验：`87 > 88` → `false` → 通过
- 后续 `memcpy_s` 从 header 末尾读取 87 字节，但 payload 实际为 0 字节，发生越界读

---

### 缺陷二：`KtraceDataProcess` 中 payload 长度校验逻辑错误

**文件**：`src/dfx/trace/atrace/trace_server/ktrace_ts/ktrace_ts.c`，约第 107 行

函数将 `head->logSize`（payload 字节数）与 `len`（整个数据块的总长度，含 `TraceInfoHead` header）直接比较：

```c
ADIAG_CHK_EXPR_ACTION(head->logSize >= len, return, ...);
memcpy(eventMsg->buf, traceInfo + sizeof(TraceInfoHead), head->logSize);
```

实际可读的 payload 为 `len - sizeof(TraceInfoHead)` 字节。当构造 `len = 37`（header 32 字节 + payload 5 字节）、`logSize = 35` 的数据块时：

- 旧校验：`35 >= 37` → `false` → 通过
- 后续 `memcpy` 从 header 末尾读取 35 字节，但 payload 仅有 5 字节，越界读取 30 字节

---

### 缺陷三：`tensor_data_transfer.cpp` 中空维度张量使用 `&dims[0]` 导致未定义行为

**文件**：`src/acl/acl_tdt_channel/tensor_data_transfer.cpp`，第 343、407 行（`V1Deserialize`、`V2Deserialize`）

当张量为标量（0 维）时，`dims` 是大小为 0 的 `std::vector<int64_t>`，对其执行 `&dims[0]` 是 C++ 标准未定义行为，AddressSanitizer 将其检测为 heap-buffer-overflow：

```cpp
acltdtDataItem *item = new(std::nothrow) acltdtDataItem(aclType, &dims[0], dims.size(), ...);
```

---

## 环境信息

| 项目 | 信息 |
|------|------|
| 操作系统 | Linux x86_64 |
| 编译器 | GCC 11 |
| 检测工具 | AddressSanitizer（`-fsanitize=address -g`） |
| 影响分支 | master |

---

## 重现步骤

缺陷一、二可通过关联 PR 中提供的独立 POC 程序复现（见 `tests/security_poc/`）。

缺陷三可通过调用 `V2Deserialize` 时传入 0 维张量描述触发，复现 UT 用例同样包含在关联 PR 中。

---

## 预期结果

各长度校验应在收到非法输入时正确拒绝，函数安全返回，不发生越界读取。

---

## 日志 / ASan Crash 报告

### 缺陷一 crash 输出

```
=================================================================
==118902==ERROR: AddressSanitizer: heap-buffer-overflow on address 0x508000000078 at pc 0x754dcacfb42e bp 0x7ffeba42b270 sp 0x7ffeba42aa18
READ of size 87 at 0x508000000078 thread T0
    #0 0x754dcacfb42d in memcpy sanitizer_common_interceptors_memintrinsics.inc:115
    #1 0x5a36f392f5c7 in process_vulnerable poc_top5_utrace_socket_oob.c:100
    #2 0x5a36f392fbb6 in main poc_top5_utrace_socket_oob.c:174

0x508000000078 is located 0 bytes after 88-byte region [0x508000000020,0x508000000078)
allocated by thread T0 here:
    #0 0x754dcacfd9c7 in malloc asan_malloc_linux.cpp:69
    #1 0x5a36f392f830 in main poc_top5_utrace_socket_oob.c:150

SUMMARY: AddressSanitizer: heap-buffer-overflow in memcpy
==118902==ABORTING
```

88 字节缓冲区末尾被越界读取 87 字节。

### 缺陷二 crash 输出

```
=================================================================
==118905==ERROR: AddressSanitizer: heap-buffer-overflow on address 0x504000000035 at pc 0x7703fd8fb42e bp 0x7fff1aa1bb10 sp 0x7fff1aa1b2b8
READ of size 35 at 0x504000000035 thread T0
    #0 0x7703fd8fb42d in memcpy sanitizer_common_interceptors_memintrinsics.inc:115
    #1 0x5b1e93200499 in process_vulnerable poc_top6_ktrace_oob.c:85
    #2 0x5b1e93200953 in main poc_top6_ktrace_oob.c:151

0x504000000035 is located 0 bytes after 37-byte region [0x504000000010,0x504000000035)
allocated by thread T0 here:
    #0 0x7703fd8fd9c7 in malloc asan_malloc_linux.cpp:69
    #1 0x5b1e932006a5 in main poc_top6_ktrace_oob.c:131

SUMMARY: AddressSanitizer: heap-buffer-overflow in memcpy
==118905==ABORTING
```

37 字节缓冲区末尾被越界读取 30 字节（`logSize=35`，实际 payload 仅 5 字节）。
