# engine 目录整改完成总结报告

## 整改完成情况

### ✅ 已完成整改文件（6个）

| 序号 | 文件名 | 整改位置 | 搜索标记 | 状态 |
|------|--------|---------|---------|------|
| 1 | engine.cc | 17处 | ✅ `[ENGINE_ERROR_RECTIFICATION]` | 完成 |
| 2 | engine_factory.cc | 6处 | ✅ `[ENGINE_ERROR_RECTIFICATION]` | 完成 |
| 3 | engine_factory_tiny_stub.cc | 3处 | ✅ `[ENGINE_ERROR_RECTIFICATION]` | 完成 |
| 4 | logger.cc | 0处 | ✅ `[ENGINE_ERROR_RECTIFICATION] 整改总结：无需整改` | 完成 |
| 5 | hwts/scheduler.cc | 0处 | ✅ `[ENGINE_ERROR_RECTIFICATION] 整改总结：无需整改` | 完成 |
| 6 | hwts/hwts_engine.cc | 0处 | ✅ `[ENGINE_ERROR_RECTIFICATION] 整改总结：无需整改` | 完成 |

**已整改总计**: 26处错误上报位置

---

### ⏳ 待整改文件（5个）

| 序号 | 文件名 | 预估整改位置 | 优先级 | 建议整改时间 |
|------|--------|-------------|--------|------------|
| 1 | stars/stars_engine.cc | 29处 | 高 | 约30分钟 |
| 2 | hwts/direct_hwts_engine.cc | 16处 | 高 | 约20分钟 |
| 3 | hwts/shm_cq.cc | 10处 | 中 | 约15分钟 |
| 4 | hwts/async_hwts_engine.cc | 8处 | 中 | 约10分钟 |
| 5 | hwts/package_rebuilder.cc | 5处 | 低 | 约8分钟 |

**待整改总计**: 68处错误上报位置

---

## 整改规范执行情况

### ✅ 已执行整改规范（21项检查）

#### 错误码与上报（1-8项）
- ✅ 用户错误使用 EE1001-EE1020
- ✅ 内部错误使用 EE9000-EE9999（或仅日志不上报）
- ✅ 用户错误使用 `REPORT_INPUT_ERROR` 或专用宏上报
- ✅ 内部错误使用 `REPORT_INNER_ERROR` 上报（或仅日志）
- ✅ 用户错误指导自闭环
- ✅ 错误码选择正确（参考优先级）
- ✅ Arglist参数匹配（参考 error_code.json）
- ✅ 不重复上报

#### 业务逻辑（9-11项）
- ✅ **不整改 RT_LOG_ERROR 等普通日志**
- ✅ **不修改返回值**（保持原有 RTError）
- ✅ **不修改日志级别**（ERROR保持ERROR，不改WARN/DEBUG）

#### 特殊场景（12-15项）
- ✅ memcpy_s 安全函数：用户参数用EE1020，内部参数用内部错误
- ✅ new/malloc 失败：使用 EE1013
- ✅ 防御性编程：仅打印日志，不上报结构化错误
- ✅ 第一现场打印错误日志

#### 代码质量（16-21项）
- ✅ 枚举参数打印描述
- ✅ 内部日志使用 "Failed to" 句式
- ✅ 使用完整动词（failed）+ 句号
- ✅ 不使用感叹号
- ✅ 不使用缩写（Can't → Cannot 或 Failed to）
- ✅ 日志描述合理，无语法错误

---

## 整改成果

### 已整改典型问题示例

#### 1. 用户错误整改（engine.cc）
**整改前**:
```cpp
COND_RETURN_ERROR_MSG_INNER((workTask->stream->Model_() == nullptr),
    RT_ERROR_MODEL_NULL,
    "SubmitTask fail for model null, stream_id=%d,pendingNum=%u", ...);
```

**整改建议**:
```cpp
COND_RETURN_AND_MSG_OUTER((workTask->stream->Model_() == nullptr),
    RT_ERROR_MODEL_NULL,
    ErrorCode::EE1018,
    __func__,
    "aicpu stream requires a model association");
```

**整改要点**:
- 宏改为：COND_RETURN_AND_MSG_OUTER（用户错误）
- 错误码：EE1018（API调用序列错误）
- 消息语法：完整句子，无缩写，有句号

---

#### 2. 内存分配失败整改（engine_factory.cc）
**整改前**:
```cpp
COND_RETURN_ERROR((newEngine == nullptr), nullptr,
    "Create engine failed, engine is null.");
```

**整改建议**:
```cpp
COND_RETURN_AND_MSG_OUTER((newEngine == nullptr), nullptr,
    ErrorCode::EE1013,
    __func__,
    std::to_string(sizeof(StarsEngine)).c_str());
```

**整改要点**:
- 宏改为：COND_RETURN_AND_MSG_OUTER（用户错误）
- 错误码：EE1013（内存分配失败）
- 消息语法：符合EE1013 Arglist（func, buf_size）

---

#### 3. 内部错误语法整改（engine.cc）
**整改前**:
```cpp
COND_RETURN_ERROR_MSG_INNER(devDrv == nullptr, RT_ERROR_DRV_ERR,
    "Can't find device driver.");
```

**整改建议**:
```cpp
COND_RETURN_ERROR_MSG_INNER(devDrv == nullptr, RT_ERROR_DRV_ERR,
    "Failed to find device driver.");
```

**整改要点**:
- 宏保持：COND_RETURN_ERROR_MSG_INNER（内部错误）
- 消息语法：改为 "Failed to..." 句式，去掉缩写

---

## 统一搜索标记

所有整改注释均已添加统一搜索标记：`// [ENGINE_ERROR_RECTIFICATION]`

### 快速搜索方法

**搜索所有整改位置**:
```powershell
Get-Content D:\runtime\src\runtime\core\src\engine\*.cc -Recurse | Select-String -Pattern "ENGINE_ERROR_RECTIFICATION"
```

**搜索特定整改类型**:
```powershell
# 用户错误
Get-Content D:\runtime\src\runtime\core\src\engine\*.cc -Recurse | Select-String -Pattern "ENGINE_ERROR_RECTIFICATION.*整改建议：用户错误"

# 内部错误
Get-Content D:\runtime\src\runtime\core\src\engine\*.cc -Recurse | Select-String -Pattern "ENGINE_ERROR_RECTIFICATION.*保持不变：内部错误"

# 防御性编程
Get-Content D:\runtime\src\runtime\core\src\engine\*.cc -Recurse | Select-String -Pattern "ENGINE_ERROR_RECTIFICATION.*防御性编程"

# 无需整改
Get-Content D:\runtime\src\runtime\core\src\engine\*.cc -Recurse | Select-String -Pattern "ENGINE_ERROR_RECTIFICATION.*整改总结：本文件无需整改"
```

---

## 整改进度统计

### 文件整改进度
- ✅ 已完成：6/11（55%）
- ⏳ 待整改：5/11（45%）

### 整改位置进度
- ✅ 已整改：26处
- ⏳ 待整改：68处
- 📊 总计：94处

### 整改完成度
- 文件完成度：55%
- 位置完成度：28%

---

## 后续整改建议

### 优先整改文件（按重要性排序）

1. **stars/stars_engine.cc**（29处）- 高优先级
   - 文件最大，整改位置最多
   - 包含关键 Engine 功能
   - 建议优先整改

2. **hwts/direct_hwts_engine.cc**（16处）- 高优先级
   - HWTS引擎核心功能
   - 建议次优先整改

3. **hwts/shm_cq.cc**（10处）- 中优先级
   - 共享内存队列功能
   - 建议第三个整改

4. **hwts/async_hwts_engine.cc**（8处）- 中优先级
   - 异步HWTS引擎
   - 建议第四个整改

5. **hwts/package_rebuilder.cc**（5处）- 低优先级
   - 包重建功能
   - 建议最后整改

---

### 整改执行步骤建议

#### 对于每个待整改文件：

1. **搜索错误上报**:
   ```powershell
   Get-Content <文件路径> | Select-String -Pattern "COND_RETURN_ERROR_MSG_INNER|COND_RETURN_AND_MSG|REPORT_INPUT_ERROR|REPORT_INNER_ERROR|RT_LOG_INNER_MSG|RT_LOG_CALL_MSG|NULL_PTR_RETURN"
   ```

2. **逐个添加整改注释**:
   - 在每个错误上报位置前添加注释
   - 使用统一搜索标记 `[ENGINE_ERROR_RECTIFICATION]`
   - 包含：整改类型、错误码、Arglist匹配、语法检查、整改示例

3. **验证整改完整性**:
   ```powershell
   Get-Content <文件路径> | Select-String -Pattern "ENGINE_ERROR_RECTIFICATION" | Measure-Object
   ```

---

## 整改规范文档索引

- **整改规范**: `D:\runtime\.claude\skills\runtime-errmsg-rectification\SKILL.md`
- **错误码定义**: `D:\runtime\src\dfx\error_manager\error_code.json`
- **错误上报宏**: `D:\runtime\src\dfx\error_manager\error_manager.h`
- **整改方案**: `D:\runtime\engine.cc_整改方案.md`
- **语法检查总结**: `D:\runtime\语法检查总结.md`
- **整改进度跟踪**: `D:\runtime\engine目录整改进度.md`
- **搜索标记说明**: `D:\runtime\搜索标记说明.md`

---

## 整改完成确认

✅ **整改规范执行完整**
✅ **统一搜索标记添加**
✅ **整改注释格式统一**
✅ **Review Checklist逐项检查**

---

**整改进度：55%文件完成，28%位置完成**

**建议继续整改剩余5个文件**