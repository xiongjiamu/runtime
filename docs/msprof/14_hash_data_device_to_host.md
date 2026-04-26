# Hash Data 从 device 回传 host 落盘特性

本文档描述 msprof 模块中 device 侧 `HashData` 字符串字典在任务结束时回传 host 并落盘的完整流程，并记录一次"落盘文件含乱码"bug 的根因分析与修复结论。

## 1. 特性概述

profiling 数据中存在大量重复字符串（kernel name、tag、module 名等）。为了减小数据量，msprof 在 device 与 host 两侧各维护一份 `HashData` 单例，把每个字符串折算成 64 bit `hashId`，profiling 主数据流里只携带 `hashId`，host 落盘时再把 `id → string` 映射写入字典文件 `unaging.additional.hash_dic` 供后处理工具反查。

device 侧的 `HashData` 是独立的（与 host 不共享同一份表），任务结束前需要把 device 累计的字符串字典回传到 host，由 host 注册到自己的 `HashData` 中并参与落盘 —— 否则 host 落盘的字典里就缺少 device 上产生的那部分键。

复用通道：device → host 的回传**复用了 aicpu 数据通道**，包装在 `MsprofAdditionalInfo` 结构体里，由 `halProfSampleDataReport` 走 HDC 通道发到 host。

## 2. 完整流程图

```
device 侧                                                   host 侧
──────                                                      ──────
[各模块在 device 调用]
  HashData::GenHashId(module, data, dataLen)
  → hashDataKeyMap_[module]<str, id> 累积

         │  (profiling stop 时, devprof_drv_aicpu.cpp:294-301)
         ▼
  HashData::GetHashKeys(str2Id)
  str2Id = "key1,key2,key3,...,keyN,"   (用 STR2ID_DELIMITER ',')

         │
         ▼  ReportStr2IdInfoToHost(str2Id)         devprof_drv_aicpu.cpp:213-252
  在最前面 insert "###drv_hashdata###"
  按 ',' 累积切片到 ≤ 232 字节后调用 AddStr2IdIntoBuffer

         │
         ▼  AddStr2IdIntoBuffer(sendStr)           devprof_drv_aicpu.cpp:195-211
  打包成 MsprofAdditionalInfo {                     (struct = 24 B 头 + 232 B data,
      uint16 magicNumber = 0x5A5A;                   合 256 B)
      uint16 level = 0;  uint32 type = 0;
      uint32 threadId = 0;
      uint32 dataLen   = sendStr.length();    ← 关键：实际有效字节数
      uint64 timeStamp = 0;
      uint8  data[232];                       ← memset_s 全 0
                                              + memcpy_s(.., dataLen+1) 含 '\0'
                                              + 末尾 (232 - dataLen - 1) 字节零填充
  }
  → BatchPush 到 aicpuAdditionalBuffer_
         │
         ▼  Run() / SendAddtionalInfo() :
                halProfSampleDataReport(devId, channelId, 0, &para)
                                          ─────HDC/AICPU 通道─────►
                                                                  │
                                                  host 接收侧      ▼
                                                  ReceiveData::AdprofRun       receive_data.cpp:209-229
                                                    BatchPop(outSize=524032, true)
                                                    DumpAdprofData(outPtr, outSize, fileChunk)
                                                                                receive_data.cpp:418-432
                                                      fileChunk->fileName = "aicpu.data"
                                                      fileChunk->chunk    = std::string((char*)outPtr, outSize)
                                                      fileChunk->chunkSize = outSize
                                                                                │
                                                  UploaderMgr → FILETransport::SendBuffer
                                                                                │  file_transport.cpp:64-114
                                                          stopped_ && fileName 含 "aicpu.data"
                                                                                ▼
                                                  FILETransport::ParseStr2IdChunk
                                                                                │  file_transport.cpp:248-276
                                                  ┌── 首段（parseStr2IdStart_=false）
                                                  │   removeStr2IdHeaderMark(chunk, after)
                                                  │     按 struct 边界 + dataLen 重组 after = 干净 ASCII payload
                                                  │     str 截到 mark 所在 struct 之前
                                                  │   parseStr2IdStart_ = true
                                                  │   AddHashData(after)
                                                  └── 续段（parseStr2IdStart_=true）
                                                      DecodeStr2IdPayload(chunk, 0, after) → 干净 payload
                                                      AddHashData(after)
                                                                                │  file_transport.cpp:206-221
                                                  std::stringstream + std::getline(',')
                                                  hashDataGenIdFuncPtr_(item) = HashData::GenHashId(string)
                                                                                │  hash_data.cpp:117-142
                                                    DoubleHash(hashInfo) → uint64 hashId
                                                    hashInfoMap_[hashInfo] = hashId
                                                    hashVector_.emplace_back({hashId, hashInfo})
                                                                                │
                                                  HashData::SaveNewHashData(true)         hash_data.cpp:218-259
                                                    saveHashData = "<id>:<str>\n" 拼接所有新增项
                                                    FillPbData("unaging.additional", …, fileChunk)
                                                      fileName = "unaging.additional.hash_dic"
                                                                                │
                                                                                ▼
                                                  FileSlice::WriteDataToFile：file_slice.cpp:131-174
                                                    ofstream::app | binary
                                                    out.write(chunk.c_str(), chunkSize)
                                                                                │
                                                                                ▼
                                                  落盘文件：
                                                    <storageDir>/data/
                                                       unaging.additional.hash_dic[.slice_N]
                                                    格式：每行 "<uint64_id>:<str>\n"
```

## 3. 关键函数与文件

| 步骤 | 函数 | 文件:行 |
|---|---|---|
| device 端打包单个 struct | `DevprofDrvAicpu::AddStr2IdIntoBuffer` | `src/dfx/msprof/collector/dvvp/msprof/devprof/src/devprof_drv_aicpu.cpp:195` |
| device 端切片回传 | `DevprofDrvAicpu::ReportStr2IdInfoToHost` | 同上 `:213` |
| device 端触发回传 | `DevprofDrvAicpu::Run` | 同上 `:254-301` |
| host 接收 batch | `ReceiveData::AdprofRun` / `DumpAdprofData` | `src/dfx/msprof/collector/dvvp/msprof/common/src/receive_data.cpp:209-229` / `:418-432` |
| host 路由分发 | `FILETransport::SendBuffer` | `src/dfx/msprof/collector/dvvp/transport/file_transport.cpp:64-114` |
| host 解析 hash chunk | `FILETransport::ParseStr2IdChunk` | 同上 `:248-276` |
| host 抽干净 payload | `removeStr2IdHeaderMark` / `DecodeStr2IdPayload` | 同上 `:228-241` |
| host 注册到 HashData | `FILETransport::AddHashData` | 同上 `:206-221` |
| host 字符串 hash | `HashData::GenHashId(const std::string&)` | `src/dfx/msprof/collector/dvvp/transport/hash_data.cpp:117-142` |
| host 字典落盘 | `HashData::SaveNewHashData` | 同上 `:218-259` |
| 实际写文件 | `FileSlice::WriteDataToFile` | `src/dfx/msprof/collector/dvvp/transport/file_slice.cpp:131-174` |

落盘文件路径：`<storageDir>/data/unaging.additional.hash_dic`，文本格式 `<uint64_id>:<str>\n`，写入模式 `ofstream::app | binary`，按字节 `out.write(ptr, size)` 写入。文件大于 2 MB 会被切片为 `...hash_dic.slice_0`、`.slice_1` 等。

## 4. Bug：落盘字典文件含乱码（仅 device 回传段）

### 4.1 现象

`unaging.additional.hash_dic` 文件中、device 回传的部分，部分行的 `<str>` 字段中部出现 NUL 字节、`0x5A 0x5A` 字节序列以及其它二进制位段，用 `cat`/编辑器打开为乱码。同一文件里 host 本地产生的条目（来自 `MsprofReporter::HashData` 等路径）正常。

干扰排查：
- `FILETransport::AddHashData` 入口 `MSPROF_LOGD("…%s…", item.c_str(), …)` 打印看上去正常 → **被 `%s` 遇 NUL 即停的特性掩盖**了中部污染。
- `HashData::GenHashId` 行为也正常 → `DoubleHash` 是按 `string::size()` 全字节遍历，能稳定算出 hashId 并写入 `hashVector_`，但被存入的 string **本身就含污染字节**。

### 4.2 根因

device 与 host 在 wire format 上有约定：每个 `MsprofAdditionalInfo` 自带 24 B 二进制头（含 `magicNumber=0x5A5A`、`dataLen` 等）+ 232 B `data[]` 缓冲区，**`dataLen` 字段标记 `data[]` 中前多少字节是有效负载**。

device 端 `AddStr2IdIntoBuffer` 先 `memset_s(data, 232, 0)` 清零、再 `memcpy_s(data, 232, str.c_str(), dataLen+1)` 写入实际字节 + 1 个 NUL，**剩余 `(232 - dataLen - 1)` 字节保持为 0**。多个 struct 连续传给 host。

host 接收侧 `DumpAdprofData` 把 batch pop 出来的整段 raw buffer **不解析地** 包成 `std::string((char*)outPtr, outSize)` 塞入 `fileChunk->chunk`，下游 `ParseStr2IdChunk`/`AddHashData` 也**未按 struct 边界 + `dataLen` 提取有效字节**，而是按 `,` 分隔符直接把整段二进制流当 ASCII 处理。结果：

- 每个 struct 末尾的 NUL 填充，在多 struct 拼接时变成**嵌入** `after` 中部的 NUL 字节。
- 每个 struct 起始的 24 B 二进制头（`0x5A 0x5A` magic + 字段值）也夹在 `after` 的中部。
- 跨 struct 边界的 hash item 形如：`"hashK\0\0…\0[24B 二进制 hdr]hashK+1"`。
- 现有 `find_last_not_of('\0')` 只能 trim **尾部** NUL，对中部 NUL/二进制头无能为力。
- 这种污染串被 `GenHashId` 整段哈希后写入 `hashVector_`，最终随 `SaveNewHashData` 的 `append + ofstream::write` 按字节落盘到字典文件。

### 4.3 为什么"部分用例通过、部分失败"

device 端 `ReportStr2IdInfoToHost` 按 `,` 累积到 ≤ 232 B 才装一个 struct，且 sendStr 末尾**永远不会以 `,` 结尾**（`devprof_drv_aicpu.cpp:233-238`）。

- **场景 A**：hash 数据 + 18 B mark ≤ 232 B → 只产出 **1 个** struct → host 收到的 `after` 是 `"hash1,…,hashN" + 一串纯尾部 NUL` → 最后一项命中尾部 NUL trim → 落盘正常 → **用例通过**。
- **场景 B**：hash 数据 + mark > 232 B → 产出 **≥ 2 个** struct → 跨 struct 边界的 item 无法被尾部 trim 清掉中部污染 → 落盘乱码 → **用例失败**。

快速判定：device 侧 `add str2id into addtional buffer, size:%u`（`devprof_drv_aicpu.cpp:210`）日志只要打印 ≥ 2 次，必然命中场景 B。

### 4.4 关于 host 一次处理多少个 struct

host 一次 `ParseStr2IdChunk` 拿到的 chunk 永远是 `sizeof(MsprofAdditionalInfo) = 256 B` 的整数倍，含 1 ~ 2047 个 struct（`MAX_DRV_REPORT_SIZE = 524032 = 2047 × 256`）。证据链：

- device 入队 `ReportAdditionalInfo`：每次 push 1 个 struct，长度强制为 256 的整数倍（`devprof_drv_aicpu.cpp:52`）。
- device 出队 `Run` / `SendAddtionalInfo`：`outSize = min(bufLen, MAX_DRV_REPORT_SIZE) / 256 * 256` 整段一次 send（`:166-168` 与 `:275-277`）。
- host 出队 `AdprofRun`：`outSize = 524032`，一次 BatchPop 整段（`receive_data.cpp:212-213`）。
- host 拼包 `DumpAdprofData`：`fileChunk->chunk = std::string((char*)outPtr, outSize)`（`receive_data.cpp:427`）。

因此修复必须**无条件按 struct 解析**，不能依赖"通常多个"或"通常单个"的假设。

### 4.5 device 侧无需改动

`MsprofAdditionalInfo` 结构本身已经携带 `magicNumber` 与 `dataLen`，`memcpy_s` 多写一个 NUL 落在 `dataLen` 之外，对端按 `dataLen` 截断完全感知不到。bug 100% 在 host 侧未按 wire format 解析。

## 5. 修复

### 5.1 修复定位

**只动 1 个文件 `src/dfx/msprof/collector/dvvp/transport/file_transport.cpp`**，3 处改动，全部其它代码（`AddHashData`、`SendBuffer`、`parseStr2IdStart_` 状态机、`receive_data.cpp`、device 侧）保持原样。

1. 新增文件级 static helper `DecodeStr2IdPayload(raw, startByte, after)`：把 raw `MsprofAdditionalInfo[]` 二进制按 `dataLen` 抽出连续 ASCII payload，参数指定起始字节偏移以跳过 mark。
2. 重写 `removeStr2IdHeaderMark` 函数体（**签名与"返回是否找到 mark"语义完全保留**）：找到 mark 后用 helper 还原 `after` 为干净 payload，并按 struct 边界截 `str`。
3. `ParseStr2IdChunk` 续段路径（`parseStr2IdStart_=true` 分支）增加 1 行：先调 `DecodeStr2IdPayload` 抽干净 payload，再喂 `AddHashData`。

### 5.2 修复点对应

- 二进制 24 B 头被 `DecodeStr2IdPayload` 按 `p[i].data` 起始读取自动跳过。
- 每个 struct 的尾部 NUL 填充被 `min(dataLen, 232)` 截断丢弃。
- mark 仍由 `str.find()` 字符串搜索找到（mark 字符全部为 ASCII，不会被 NUL/二进制干扰）。
- aicpu.data 文件格式不变（不进入 hash 分支时 `ParseStr2IdChunk` 直接 return FAILED 让上层走原路径）。

### 5.3 回归

新增 UT `tests/ut/msprof/transport/test/parse_str2id_chunk_utest.cpp`，构造 `MsprofAdditionalInfo[N]` 二进制流灌给 `ParseStr2IdChunk`，验证：
- 单 struct 场景（场景 A）：`AddHashData` 收到的 payload 不含 NUL/`0x5A5A`，与原始 hash 字符串逐字节匹配。
- 多 struct 场景（场景 B，本 bug 触发场景）：同上断言成立。
- 非 hash chunk（不含 mark）：`ParseStr2IdChunk` return FAILED 让原路径处理。

## 6. 关于诊断日志的辅助建议（与本 bug 无关，但顺手）

`AddHashData` 与 `GenHashId` 中通过 `%s` 打印 `item.c_str()` 的诊断日志在中部 NUL 污染场景下会被截断、显得"正常"。今后若需要排查类似问题，建议把 `%s` 改成 `size:%zu` 同时输出长度，或额外打印 hex dump。
