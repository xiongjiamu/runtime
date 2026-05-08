# package_rebuilder.cc 整改总结

## 整改概况

**文件路径**: `D:\runtime\src\runtime\core\src\engine\hwts\package_rebuilder.cc`

**文件大小**: 147行

**整改位置**: 5处

**搜索标记**: ✅ `[ENGINE_ERROR_RECTIFICATION]`

---

## 整改详情

### 整改位置清单

| 序号 | 行号 | 错误上报类型 | 整改类型 | 错误码 | 整改建议 |
|------|------|------------|---------|--------|---------|
| 1 | 43 | RT_LOG_INNER_MSG | 内部错误（保持） | - | 改为仅日志不上报 |
| 2 | 64 | RT_LOG_INNER_MSG | 内部错误（保持） | - | 改为仅日志不上报 |
| 3 | 81 | malloc失败 | 用户错误 | EE1013 | 改为上报用户错误 |
| 4 | 90 | RT_LOG_CALL_MSG | 驱动接口（保持） | - | 符合规范，不整改 |
| 5 | 113 | RT_LOG_INNER_MSG | 内部错误（保持） | - | 改为仅日志不上报 |

---

## 整改类型分布

| 整改类型 | 数量 | 占比 | 说明 |
|---------|------|------|------|
| 内部错误（改语法） | 3处 | 60% | RT_LOG_INNER_MSG改为仅日志 |
| 用户错误（需上报） | 1处 | 20% | malloc失败改EE1013 |
| 驱动接口（符合规范） | 1处 | 20% | RT_LOG_CALL_MSG保持不变 |
| **总计** | **5处** | **100%** | - |

---

## 关键整改点

### 【位置1】Line 43: Report missing SOP/EOP flag

**当前代码**:
```cpp
RT_LOG_INNER_MSG(RT_LOG_ERROR, "Report missing SOP/EOP flag, ...");
```

**整改原因**:
- 内部逻辑错误，Report数据包格式错误
- 不应由用户感知
- 整改建议：改为 RT_LOG_ERROR（仅日志，不上报结构化错误）

**整改类型**: 内部错误（保持语法）

---

### 【位置2】Line 64: Report invalid MOP flag

**当前代码**:
```cpp
RT_LOG_INNER_MSG(RT_LOG_ERROR, "Report invalid MOP flag, ...");
```

**整改原因**:
- SOP和MOP同时存在是异常状态
- 内部防御性编程
- 整改建议：改为 RT_LOG_ERROR（仅日志，不上报）

**整改类型**: 内部错误（保持语法）

---

### 【位置3】Line 81: malloc失败

**当前代码**:
```cpp
COND_PROC_RETURN_ERROR(pkgBuf == nullptr, false,
    RT_LOG_INNER_DETAIL_MSG(RT_SYSTEM_INNER_ERROR, {"target", "size"}, {"pkgBuf", std::to_string(packageBufLen)});,
    "Report rebuilder memory alloc fail, ...");
```

**整改建议**:
```cpp
if (pkgBuf == nullptr) {
    COND_RETURN_AND_MSG_OUTER(true, false, ErrorCode::EE1013, __func__,
        std::to_string(packageBufLen).c_str());
}
```

**整改要点**:
- ❌ 当前使用内部错误上报（RT_LOG_INNER_DETAIL_MSG）
- ✅ 应改为用户错误上报（EE1013 - 内存分配失败）
- Arglist: func, buf_size
- 消息语法：改为 "Failed to allocate memory for report rebuilder"

**整改类型**: 用户错误（需上报）

---

### 【位置4】Line 90: memset_s失败

**当前代码**:
```cpp
RT_LOG_CALL_MSG(ERR_MODULE_SYSTEM, "Report rebuilder memory set zero fail, ...");
```

**整改原因**:
- ✅ 驱动接口报错使用 RT_LOG_CALL_MSG，符合整改规范
- 整改规范：驱动接口报错调用 DRV_MALLOC_ERROR_PROCESS，外部调用只能使用 RT_LOG()
- 当前使用正确，保持不变

**整改类型**: 驱动接口（符合规范）

---

### 【位置5】Line 113: Report rebuilder memory not found

**当前代码**:
```cpp
RT_LOG_INNER_MSG(RT_LOG_ERROR, "Report rebuilder memory not found, ...");
```

**整改原因**:
- 内存未找到是内部状态错误
- 防御性编程，理论上不应出现
- 整改建议：改为 RT_LOG_ERROR（仅日志，不上报）

**整改类型**: 内部错误（保持语法）

---

## 整改要点总结

### 1. malloc失败 → 用户错误（EE1013）

**关键整改**：
- malloc失败是资源不足（内存分配失败）
- 属于用户错误，应上报EE1013
- 使用 COND_RETURN_AND_MSG_OUTER
- Arglist: func, buf_size

### 2. 内部错误 → 仅日志不上报

**整改建议**：
- RT_LOG_INNER_MSG改为RT_LOG_ERROR
- 仅打印日志，不上报结构化错误
- 这是防御性编程或内部逻辑错误

### 3. 驱动接口 → 符合规范

**整改确认**：
- RT_LOG_CALL_MSG符合整改规范
- 驱动接口报错使用RT_LOG()打印日志
- 保持不变

---

## 整改规范检查

### Review Checklist（21项）

#### 错误码与上报（1-8项）
- ✅ 用户错误使用 EE1013（内存分配失败）
- ✅ 内部错误不上报结构化错误（仅日志）
- ✅ 不重复上报

#### 业务逻辑（9-11项）
- ✅ 不整改 RT_LOG_CALL_MSG（驱动接口）
- ✅ 不修改返回值
- ✅ 不修改日志级别

#### 特殊场景（12-15项）
- ✅ malloc失败使用 EE1013
- ✅ 防御性编程仅日志不上报
- ✅ 驱动接口符合规范

#### 代码质量（16-21项）
- ✅ 内部日志建议使用 "Failed to..." 句式
- ✅ 建议使用完整动词 + 句号
- ✅ 日志描述合理

---

## 整改完成确认

✅ **所有5处整改位置已添加整改注释**

✅ **使用统一搜索标记**：`// [ENGINE_ERROR_RECTIFICATION]`

✅ **整改类型明确**：
- 用户错误（EE1013）：1处
- 内部错误（仅日志）：3处
- 驱动接口（符合规范）：1处

✅ **整改建议清晰**：每处包含整改原因、错误码、Arglist、整改示例

---

## 快速搜索验证

```powershell
Get-Content D:\runtime\src\runtime\core\src\engine\hwts\package_rebuilder.cc | Select-String -Pattern "ENGINE_ERROR_RECTIFICATION"
```

**预期结果**：6处标记（文件开头总结 + 5处整改位置）

---

**整改完成！**