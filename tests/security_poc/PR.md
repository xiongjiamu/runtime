# fix: 修复 atrace 追踪服务及 ACL TDT 通道三处堆越界读缺陷（CWE-125）

## 描述

针对关联 Issue 中报告的三处 CWE-125 越界读安全缺陷进行修复，修复策略均为在执行 `memcpy`/`memcpy_s` 之前，将消息中携带的长度字段与实际可用 payload 长度（总包长减去 header 大小）进行比较，而非与总包长直接比较。所有修复已通过 AddressSanitizer 验证。

---

### 修复一：`TraceServerDataProcess` — socket 消息 `dataLength` 校验

**文件**：`src/dfx/trace/atrace/trace_server/utrace_server/trace_server_socket.c`

`traceMsg->dataLength` 描述的是 `UtraceMsg` header 之后的 payload 长度，不应与含 header 的总包长 `len` 直接比较。

```diff
+    uint32_t payloadLen = len - (uint32_t)sizeof(UtraceMsg);
-    ADIAG_CHK_EXPR_ACTION((traceMsg->dataLength == 0) || (traceMsg->dataLength > len), return,
-        "data length[%u] is out of range[0-%u].", traceMsg->dataLength, len);
+    ADIAG_CHK_EXPR_ACTION((traceMsg->dataLength == 0) || (traceMsg->dataLength > payloadLen), return,
+        "data length[%u] is out of range[0-%u].", traceMsg->dataLength, payloadLen);
```

---

### 修复二：`KtraceDataProcess` — payload 长度校验

**文件**：`src/dfx/trace/atrace/trace_server/ktrace_ts/ktrace_ts.c`

`head->logSize` 描述的是 `TraceInfoHead` header 之后的 payload 长度，不应与总包长 `len` 直接比较。同时将 `>=` 修正为 `>`，与语义一致（payload 长度等于 `logSize` 时为合法包）。

```diff
+    uint32_t payloadLen = len - (uint32_t)sizeof(TraceInfoHead);
-    ADIAG_CHK_EXPR_ACTION(head->logSize >= len, return,
-        "data len[%u] is over max len[%u] from ts.", head->logSize, len);
+    ADIAG_CHK_EXPR_ACTION(head->logSize > payloadLen, return,
+        "payload len[%u] exceeds actual payload[%u] from ts.", head->logSize, payloadLen);
```

---

### 修复三：`tensor_data_transfer.cpp` — 空维度张量安全访问

**文件**：`src/acl/acl_tdt_channel/tensor_data_transfer.cpp`（`V1Deserialize` 第 343 行，`V2Deserialize` 第 407 行，共 2 处）

当张量为标量（0 维）时 `dims` 为空 vector，`&dims[0]` 触发未定义行为。改用 `dims.data()`，空 vector 时返回 `nullptr`。`acltdtDataItem` 构造函数仅在 `dimNum > 0` 时访问该指针，传入 `nullptr` 且 `dims.size() = 0` 时不存在解引用，安全。

```diff
  acltdtDataItem *item = new(std::nothrow) acltdtDataItem(aclType,
-     &dims[0], dims.size(), itemVec[i].tensorShape_,
+     dims.empty() ? nullptr : dims.data(), dims.size(), itemVec[i].tensorShape_,
```

（`V2Deserialize` 路径同上，不再赘述）

---

## 关联 Issue

关联 #<Issue 编号>

---

## 测试

本 PR 在 `tests/security_poc/` 新增了两个独立 POC 程序及对应 `CMakeLists.txt`，用于复现修复前的 crash 并验证修复后的正确行为。

**复现修复前崩溃：**

```bash
cd tests/security_poc
mkdir build_poc_before && cd build_poc_before
cmake .. -DCMAKE_C_FLAGS="-fsanitize=address -g" -DPOC_BEFORE_FIX=ON
make -j4
./poc_top5_before   # => AddressSanitizer: heap-buffer-overflow  READ of size 87
./poc_top6_before   # => AddressSanitizer: heap-buffer-overflow  READ of size 35
```

**验证修复后行为：**

```bash
cd tests/security_poc
mkdir build_poc_after && cd build_poc_after
cmake .. -DCMAKE_C_FLAGS="-fsanitize=address -g"
make -j4
./poc_top5_after    # => [POC-TOP5] Test PASSED: crafted packet rejected correctly.
./poc_top6_after    # => [POC-TOP6] Test PASSED: crafted packet rejected correctly.
```

修复后实际输出：

```
[POC-TOP5] UtraceMsg size: 88 bytes
[POC-TOP5] Crafted packet: len=88, dataLength=87, actual_payload=0
[POC-TOP5] Old check: dataLength(87) > len(88) = false (passes → BUG!)
[POC-TOP5] New check: dataLength(87) > payloadLen(0) = true (correctly rejected)
[POC-TOP5] Test PASSED: crafted packet rejected correctly.

[POC-TOP6] Crafted packet: len=37, logSize=35, actual_payload=5
[POC-TOP6] Old check condition: logSize(35) >= len(37) = false (passes → BUG!)
[POC-TOP6] New check condition: logSize(35) > payloadLen(5) = true (correctly rejected)
[POC-TOP6] Test PASSED: crafted packet rejected correctly.
```

**修复三 UT 验证：**

```bash
bash tests/build_ut.sh --ut=acl --target=ascendcl_utest --asan --cann_3rd_lib_path=<path>
./ascendcl_utest --gtest_filter="*SecurityFix*"
```

新增用例：
- `SecurityFix_EmptyDims_V2Deserialize`：0 维标量张量，期望返回 `ACL_SUCCESS` 且不触发 ASan 报错
- `SecurityFix_NonEmptyDims_V2Deserialize`：正常多维张量回归，期望维度信息正确

---

## 文档更新

无（内部安全加固，不涉及公开 API 变更）

---

## 类型

- [x] Bug 修复
