# memory.cpp 错误信息整改清单

生成时间：2026-05-01  
文件：`src/acl/aclrt_impl/memory.cpp`  
整改依据：`.claude/skills/errmsg-rectification/SKILL.md`

---

## 一、旧格式标签 `[Check][xxx]` / `[xxx][xxx]` 需去除（7处）

| 行号 | 当前内容 | 建议修改 |
|------|---------|---------|
| **125** | `"[Check][Width]input param width[%zu] must be smaller than spitch[%zu] and dpitch[%zu]"` | `"value %zu for parameter width is invalid. Expected: less than spitch(%zu) and dpitch(%zu)."` |
| **154** | `"[Check][Kind]invalid kind of memcpy, kind = %d"` | `"value %d for parameter kind is invalid."` |
| **896** | `"[Synchronized][Memcpy]synchronized memcpy failed, kind = %d, runtime result = %d"` | `"Failed to call synchronized memcpy, kind = %d, runtime result = %d."` |
| **1424** | `"[Check][param]param type [%d] is invalid."` | `"value %d for parameter type is invalid."` |
| **1600** | `"[Free][buf]fail to call rtMbufFree, result is [%d]"` | `"Failed to call rtMbufFree, runtime result = %d."` |
| **1616** | `"[Alloc][buf]fail to call rtMbufAlloc, result is [%d]"` | `"Failed to call rtMbufAlloc, runtime result = %d."` |
| **2238** | `"[Check][PARAM]count must be greater than or equal to numPrefetchLocs"` | `"value %zu for parameter count is invalid. Expected: greater than or equal to numPrefetchLocs."` |

---

## 二、未使用 "Failed to" 句式 / 不完整动词（约30处）

### 2.1 `alloc` → `allocate`

| 行号 | 当前内容 | 建议修改 |
|------|---------|---------|
| **239** | `"alloc device memory failed, runtime result = %d"` | `"Failed to allocate device memory, runtime result = %d."` |
| **268** | `"alloc memory failed, runtime result = %d"` | `"Failed to allocate memory, runtime result = %d."` |
| **315** | `"alloc device memory with cache failed, runtime result = %d"` | `"Failed to allocate device memory with cache, runtime result = %d."` |
| **347** | `"alloc host memory with cfg failed, runtime result = %d"` | `"Failed to allocate host memory with cfg, runtime result = %d."` |
| **530** | `"alloc host memory failed, runtime result = %d"` | `"Failed to allocate host memory, runtime result = %d."` |
| **545** | `"alloc uvm memory failed, runtime result = %d"` | `"Failed to allocate UVM memory, runtime result = %d."` |
| **1034** | `"malloc physical memory failed, runtime result = %d"` | `"Failed to allocate physical memory, runtime result = %d."` |

### 2.2 未使用 "Failed to" 开头

| 行号 | 当前内容 | 建议修改 |
|------|---------|---------|
| **481** | `"flush cache data to ddr failed, runtime result = %d, size = %zu"` | `"Failed to flush cache data to DDR, runtime result = %d, size = %zu."` |
| **497** | `"invalidate cache data failed, runtime result = %d, size = %zu"` | `"Failed to invalidate cache data, runtime result = %d, size = %zu."` |
| **513** | `"free device memory failed, runtime result = %d"` | `"Failed to free device memory, runtime result = %d."` |
| **575** | `"free host memory failed, runtime result = %d"` | `"Failed to free host memory, runtime result = %d."` |
| **591** | `"free device memory with device synchronize failed, runtime result = %d"` | `"Failed to free device memory with device synchronize, runtime result = %d."` |
| **606** | `"free host memory with device synchronize failed, runtime result = %d"` | `"Failed to free host memory with device synchronize, runtime result = %d."` |
| **632** | `"synchronized memcpy failed, kind = %d, runtime result = %d"` | `"Failed to call synchronized memcpy, kind = %d, runtime result = %d."` |
| **648** | `"set memory failed, runtime result = %d"` | `"Failed to set memory, runtime result = %d."` |
| **952** | `"reserve memory address failed, runtime result = %d"` | `"Failed to reserve memory address, runtime result = %d."` |
| **969** | `"release memory address failed, runtime result = %d"` | `"Failed to release memory address, runtime result = %d."` |
| **1050** | `"free physical memory failed, runtime result = %d"` | `"Failed to free physical memory, runtime result = %d."` |
| **1073** | `"map memory failed, runtime result = %d"` | `"Failed to map memory, runtime result = %d."` |
| **1089** | `"unmap memory failed, runtime result = %d"` | `"Failed to unmap memory, runtime result = %d."` |
| **1106** | `"get access failed, runtime result = %d"` | `"Failed to get memory access, runtime result = %d."` |
| **1124** | `"export shareable handle failed, runtime result = %d"` | `"Failed to export shareable handle, runtime result = %d."` |
| **1141** | `"export shareable handle failed, runtime result = %d"` | `"Failed to export shareable handle, runtime result = %d."` |
| **1157** | `"import from shareable handle failed, shareableHandle[%lu], deviceId[%d], runtime result = %d"` | `"Failed to import from shareable handle, shareableHandle[%lu], deviceId[%d], runtime result = %d."` |
| **1182** | `"import from shareable handle failed, shareableHandle[%lu], deviceId[%d], runtime result = %d"` | `"Failed to import from shareable handle, shareableHandle[%lu], deviceId[%d], runtime result = %d."` |
| **1197** | `"set pid to shareable handle failed, shareableHandle[%lu], pidNum[%zu], runtime result = %d"` | `"Failed to set pid to shareable handle, shareableHandle[%lu], pidNum[%zu], runtime result = %d."` |
| **1216** | `"set pid to shareable handle failed, shareableHandle[%lu], pidNum[%zu], runtime result = %d"` | `"Failed to set pid to shareable handle, shareableHandle[%lu], pidNum[%zu], runtime result = %d."` |

### 2.3 大小写不一致

| 行号 | 当前内容 | 建议修改 |
|------|---------|---------|
| **1268** | `"Get Allocation Granularity failed, runtime result = %d"` | `"Failed to get allocation granularity, runtime result = %d."` |
| **1282** | `"Get Bare Tgid Falied, runtime result = %d"` | `"Failed to get bare tgid, runtime result = %d."` （拼写错误 Falied） |
| **1311** | `"Get memcpy desc size Failed, runtime result = %d"` | `"Failed to get memcpy desc size, runtime result = %d."` |
| **1336** | `"Set memcpy desc Failed, runtime result = %d"` | `"Failed to set memcpy desc, runtime result = %d."` |
| **1357** | `"Async memcpy with desc Failed, runtime result = %d"` | `"Failed to call async memcpy with desc, runtime result = %d."` |
| **2158** | `"Call rtMemPoolMallocAsync failed, runtime result = %d, ptr = %p, size = %zu"` | `"Failed to call rtMemPoolMallocAsync, runtime result = %d, ptr = %p, size = %zu."` |
| **2173** | `"Free memory pool failed, runtime result = %d."` | `"Failed to free memory pool, runtime result = %d."` |
| **2187** | `"Call rtMemPoolTrimTo failed, runtime result = %d."` | `"Failed to call rtMemPoolTrimTo, runtime result = %d."` |

---

## 三、用户错误日志需改进（5处）

| 行号 | 当前内容 | 问题 | 建议 |
|------|---------|------|------|
| **626** | `"invalid kind of memcpy, kind = %d"` | 重复上报（MemcpyKindTranslate 内已上报 EH0007） | 删除此日志或改为简短日志 |
| **667** | 同上 | 同上 | 同上 |
| **691** | 同上 | 同上 | 同上 |
| **1009** | `"memAttr [%d] only support ACL_MEM_LOCATION_TYPE_HOST or ACL_MEM_LOCATION_TYPE_HOST_NUMA."` | 应使用标准句式 | `"value %d for parameter memAttr is invalid. Expected: ACL_MEM_LOCATION_TYPE_HOST or ACL_MEM_LOCATION_TYPE_HOST_NUMA."` |
| **1242** | 同 1009 | 同上 | 同上 |

---

## 四、`memcpy_s` 失败日志（2处）

| 行号 | 当前内容 | 建议修改 |
|------|---------|---------|
| **1514** | `"call memcpy_s failed, result = %d, size = %zu, bufSize = %lu, offset = %zu"` | `"Failed to call memcpy_s, result = %d, size = %zu, bufSize = %lu, offset = %zu."` |
| **1555** | 同上 | 同上 |

---

## 五、拼写 / 语法错误（4处）

| 行号 | 当前内容 | 问题 | 建议修改 |
|------|---------|------|---------|
| **1282** | `"Get Bare Tgid Falied"` | `Falied` → `Failed` | `"Failed to get bare tgid, runtime result = %d."` |
| **2022** | `"reserve memory address without UCMemeory unsupport"` | `UCMemeory` → `UCMemory` | `"The current system or device does not support reserve memory address without UCMemory, runtime result = %d."` |
| **2024** | 同上 | 同上 | 同上 |
| **2038** | `"call  aclrtMemGetAddressRange"` | 双空格 | `"Failed to call aclrtMemGetAddressRange, runtime result = %d."` |
| **2061** | `"call  aclrtMemP2PMap"` | 双空格 | `"Failed to call aclrtMemP2PMap, runtime result = %d."` |

---

## 六、`ACL_LOG_WARN` 不规范（4处）

| 行号 | 当前内容 | 建议修改 |
|------|---------|---------|
| **463** | `"rtHostMemMapCapabilities not support this feature, runtime result = %d"` | `"The current system or device does not support rtHostMemMapCapabilities, runtime result = %d."` |
| **950** | `"reserve memory address unsupport, runtime result = %d"` | `"The current system or device does not support reserve memory address, runtime result = %d."` |
| **1372** | `"rtMemcpyAsyncWithOffset unsupport, runtime result = %d"` | `"The current system or device does not support rtMemcpyAsyncWithOffset, runtime result = %d."` |
| **2022** | `"reserve memory address without UCMemeory unsupport, runtime result = %d"` | `"The current system or device does not support reserve memory address without UCMemory, runtime result = %d."` |

---

## 七、防御性编程日志句式（1处）

| 行号 | 当前内容 | 建议修改 |
|------|---------|---------|
| **2002** | `"memAttr not found for pg_type=%u, mem_type=%u, isHostAlloc=%u"` | `"Failed to find memAttr for pg_type=%u, mem_type=%u, isHostAlloc=%u."` |

---

## 汇总统计

| 类别 | 数量 |
|------|------|
| 旧格式标签需去除 | 7 |
| 未使用 "Failed to" / 不完整动词 | 30 |
| 用户错误缺少期望值 | 5 |
| memcpy_s 日志句式 | 2 |
| 拼写/语法错误 | 4 |
| WARN 不规范 | 4 |
| 防御性编程日志句式 | 1 |
| **合计** | **53处** |

---

## 整改原则

1. **ACL 模块使用 EH 系列错误码**，Runtime 模块使用 EE 系列
2. **内部错误日志以 "Failed to ..." 开头**，使用完整动词（allocate 而非 alloc）
3. **用户错误日志包含期望值**，指导用户自闭环
4. **去除旧格式标签** `[Check][xxx]`、`[Xxx][Xxx]`
5. **技术缩写统一大写**：DDR、UVM、NPU
6. **末尾使用句号 `.`**，不使用感叹号 `!`
7. **不重复上报结构化错误**，分析调用链仅第一现场上报
