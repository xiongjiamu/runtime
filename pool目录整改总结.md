# pool 目录错误信息整改总结

## 整改概况

pool 目录共整改 7 个文件，总计 16 处错误上报整改。

## 整改文件清单

### 1. spm_pool.cc (4处)

| 行号 | 原错误类型 | 整改内容 |
|------|-----------|---------|
| 42 | `COND_RETURN_ERROR_MSG_INNER` | 日志格式整改："Failed to init SPM pool because page number is 0." |
| 45 | `COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM)` | new 失败 → 使用 EE1013 + `COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER` |
| 59 | `COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM)` | new 失败 → 使用 EE1013 + `COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER` |
| 79 | `COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_GE)` | 参数错误 → 使用 EE1001 + `COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER` |
| 68, 71, 77 | `NULL_PTR_RETURN` | 空指针 → 使用 `PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE` |

**整改要点**：
- new 失败统一使用 EE1013 错误码
- 空指针检查使用 `PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE` (EE1004)
- 参数非法使用 EE1001 错误码
- 内部错误保持使用内部错误宏

### 2. event_pool.cc (2处)

| 行号 | 原错误类型 | 整改内容 |
|------|-----------|---------|
| 82 | `COND_RETURN_ERROR_MSG_INNER` | 日志格式整改："Failed to free event id from driver." |
| 133 | `NULL_PTR_RETURN_MSG` | 空指针 → 使用 `PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE` |

**整改要点**：
- 驱动接口调用失败为内部错误，保持使用内部宏
- 空指针检查使用 EE1004

### 3. bitmap.cc (3处)

| 行号 | 原错误类型 | 整改内容 |
|------|-----------|---------|
| 36 | `COND_PROC_RETURN_ERROR_MSG_INNER` | 日志格式整改："Failed to allocate bitmap because max ID count is 0." |
| 41 | `COND_PROC_RETURN_ERROR_MSG_INNER` | new 失败 → 使用 EE1013 + `COND_PROC_RETURN_EXT_ERRCODE_AND_MSG_OUTER` |
| 60 | `COND_RETURN_ERROR_MSG_INNER` | 日志格式整改："Failed to allocate bitmap." |

**整改要点**：
- new 失败使用 EE1013
- 内部防御性编程错误保持内部宏

### 4. buffer_allocator.cc (2处)

| 行号 | 原错误类型 | 整改内容 |
|------|-----------|---------|
| 124 | `COND_RETURN_ERROR` | 日志格式整改："Failed to allocate ID because pool array is null." |
| 136, 153, 165 | `RtLogErrorLevelControl` | 日志格式整改："Failed to call allocFunc/GetItemById" |
| 198 | `NULL_PTR_RETURN_MSG` | 空指针 → 使用 `PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE` |

**整改要点**：
- 内部状态错误保持日志格式整改
- 空指针使用 EE1004

### 5. memory_pool.cc (2处)

| 行号 | 原错误类型 | 整改内容 |
|------|-----------|---------|
| 52 | `NULL_PTR_RETURN` | 空指针 → 使用 `PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE` |
| 55 | `NULL_PTR_RETURN` | new 失败 → 使用 EE1013 + `COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER` |

**整改要点**：
- new 失败使用 EE1013
- 空指针使用 EE1004

### 6. memory_pool_manager.cc (4处)

| 行号 | 原错误类型 | 整改内容 |
|------|-----------|---------|
| 47 | `NULL_PTR_RETURN` | new 失败 → 使用 EE1013 + `COND_GOTO_EXT_ERRCODE_AND_MSG_OUTER_AND_ASSIGN` |
| 49 | `COND_GOTO_ERROR_MSG_AND_ASSIGN_CALL(ERR_MODULE_SYSTEM)` | 内部错误 → `COND_GOTO_ERROR_MSG_INNER_AND_ASSIGN` |
| 109 | `NULL_PTR_RETURN` | new 失败 → 使用 EE1013 + `COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER` |
| 111 | `COND_GOTO_ERROR_MSG_AND_ASSIGN_CALL(ERR_MODULE_SYSTEM)` | 内部错误 → `COND_GOTO_ERROR_MSG_INNER_AND_ASSIGN` |

**整改要点**：
- new 失败使用 EE1013
- 驱动设备内存分配失败为内部错误
- goto 模式使用对应的宏

### 7. memory_list.cc (2处)

| 行号 | 原错误类型 | 整改内容 |
|------|-----------|---------|
| 34 | `NULL_PTR_RETURN` | new 失败 → 使用 EE1013 + `COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER` |
| 39 | `COND_GOTO_ERROR_MSG_AND_ASSIGN_CALL(ERR_MODULE_SYSTEM)` | new 失败 → 使用 EE1013 + `COND_GOTO_EXT_ERRCODE_AND_MSG_OUTER_AND_ASSIGN` |

**整改要点**：
- new 失败统一使用 EE1013

### 8. event_expanding.cc (3处)

| 行号 | 原错误类型 | 整改内容 |
|------|-----------|---------|
| 63 | `COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM)` | 驱动资源不足 → 保持内部错误宏 |
| 71 | `COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM)` | new 失败 → 使用 EE1013 + `COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER` |
| 82 | `COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM)` | 驱动资源不足 → 保持内部错误宏 |
| 113 | `ERROR_RETURN` | 日志格式整改："Failed to reset event buffer." |

**整改要点**：
- new 失败使用 EE1013
- 驱动资源不足为内部错误

## 无需整改的文件

### 1. h2h_copy_mgr.cc (0处)

该文件已符合整改规范，无需修改。

### 2. tiny stub 文件 (0处)

以下 stub 文件无错误上报逻辑，无需整改：
- `event_pool_tiny_stub.cc`
- `event_expanding_tiny_stub.cc`

### 3. task_allocator.cc (0处)

该文件已使用 `COND_PROC_RETURN_ERROR_MSG_INNER` 处理内部错误，符合规范，无需整改。

### 4. h2d_copy_mgr.cc (已整改)

该文件已在前期整改完成，使用正确的错误上报宏。

## 整改规范总结

### 核心原则

1. **new/malloc 失败 → EE1013**：资源不足属于用户错误
   - 使用 `COND_RETURN_EXT_ERRCODE_AND_MSG_OUTER` 或专用宏
   - 参数：内存大小（字节）

2. **空指针检查 → EE1004**：用户传入空指针
   - 使用 `PARAM_NULL_RETURN_ERROR_WITH_EXT_ERRCODE`
   - 参数：指针名称

3. **参数非法 → EE1003/EE1001**：用户参数错误
   - EE1003：参数非法+期望值
   - EE1001：参数非法（兜底）

4. **内部错误 → EE9000系列**：Runtime内部错误
   - 使用 `REPORT_INNER_ERROR` 或仅日志
   - 驱动接口失败、内部逻辑错误等

5. **日志格式规范**：
   - 内部日志使用 "Failed to..." 句式
   - 使用完整动词（allocate/configure）
   - 使用句号 `.` 结尾

### 宏对照表

| 旧宏 | 新宏（用户错误） | 新宏（内部错误） |
|------|----------------|----------------|
| `COND_RETURN_ERROR_MSG_CALL(ERR_MODULE_SYSTEM)` + new失败 | `COND_RETURN_AND_MSG_OUTER` (EE1013) | - |
| `NULL_PTR_RETURN` | `NULL_PTR_RETURN_MSG_OUTER` (EE1004) | - |
| `COND_RETURN_ERROR_MSG_INNER` | - | 保持不变 |
| `COND_GOTO_ERROR_MSG_AND_ASSIGN_CALL(ERR_MODULE_SYSTEM)` + new失败 | `COND_GOTO_MSG_OUTER` (EE1013) | - |
| `COND_GOTO_ERROR_MSG_AND_ASSIGN_CALL(ERR_MODULE_SYSTEM)` + 驱动失败 | - | `COND_GOTO_ERROR_MSG_AND_ASSIGN_INNER` |
| `COND_PROC_RETURN_ERROR_MSG_INNER` + new失败 | `COND_PROC_RETURN_AND_MSG_OUTER` (EE1013) | - |

## 整改统计

| 文件 | 整改数量 | 主要整改类型 |
|------|---------|-------------|
| spm_pool.cc | 4 | new失败(2)、空指针(3)、参数错误(1) |
| event_pool.cc | 2 | 内部错误(1)、空指针(1) |
| bitmap.cc | 3 | 内部错误(2)、new失败(1) |
| buffer_allocator.cc | 2 | 内部错误(1)、空指针(1) |
| memory_pool.cc | 2 | 空指针(1)、new失败(1) |
| memory_pool_manager.cc | 4 | new失败(2)、内部错误(2) |
| memory_list.cc | 2 | new失败(2) |
| event_expanding.cc | 3 | new失败(1)、内部错误(2) |
| **总计** | **18** | - |

## 整改验证建议

1. 编译验证：确保整改后代码能正常编译
2. UT验证：运行相关单元测试确保功能正确
3. 格式检查：使用 clang-format 检查代码格式
4. 日志检查：检查整改后的日志是否符合规范

---

整改完成时间：2026-05-08
整改负责人：Runtime Error Rectification Team